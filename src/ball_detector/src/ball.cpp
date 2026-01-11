#include "ball.hpp"

Ball::Ball()
{
    kalman_.init(STATE_SIZE, MEASUREMENT_SIZE, 0, CV_32F);
    
    cv::Mat A;
    cv::Mat H;
    cv::Mat P;
    cv::Mat Q;
    cv::Mat R;
    unsigned int uiType = CV_32F;
    int stateSize;
    int measurementSize;
    stateSize = 4;
    measurementSize = 2;

    // Initiate Matrices with default values, tuned to kalman filter use case
    A = cv::Mat::zeros(cv::Size(stateSize, stateSize), uiType);
    cv::setIdentity(A);
    A.at<float>(0) = 1.0f;
    A.at<float>(1) = 1.0f;
    A.at<float>(5) = 1.0f;
    A.at<float>(10) = 1.0f;
    A.at<float>(11) = 1.0f;
    A.at<float>(15) = 1.0f;

    H = cv::Mat::zeros(cv::Size(stateSize, measurementSize), uiType);
    H.at<float>(0) = 1.0f;
    H.at<float>(6) = 1.0f;

    P = cv::Mat::zeros(cv::Size(stateSize, stateSize), uiType);
    P.at<float>(0) = 10e5f;
    P.at<float>(5) = 10e5f;
    P.at<float>(10) = 10e5f;
    P.at<float>(15) = 10e5f;

    Q = cv::Mat::zeros(cv::Size(stateSize, stateSize), uiType);
    cv::setIdentity(Q);
    Q.at<float>(0) = 25.0f;
    Q.at<float>(5) = 10.0f;
    Q.at<float>(10) = 25.0f;
    Q.at<float>(15) = 10.0f;

    R = cv::Mat::zeros(cv::Size(measurementSize, measurementSize), uiType);
    cv::setIdentity(R);
    R.at<float>(0) = 25.0f;
    R.at<float>(3) = 25.0f;

    // Apply initiated matrices to filter
    // State Transition Matrix
    A.copyTo(kalman_.transitionMatrix);
    // Measurement Matrix
    H.copyTo(kalman_.measurementMatrix);
    // Uncertainty
    P.copyTo(kalman_.errorCovPre);
    // State Noise Covariance Matrix
    Q.copyTo(kalman_.processNoiseCov);
    // Measures Noise Covariance Matrix
    R.copyTo(kalman_.measurementNoiseCov);

    worldDef_ = b2DefaultWorldDef();
    worldDef_.gravity = {0.0f, 0.0f};
    worldDef_.hitEventThreshold = 0.0f;
    worldDef_.restitutionThreshold = 0.0f;
    worldId_ = b2CreateWorld(&worldDef_);

    ballBodyDef_ = b2DefaultBodyDef();
    ballBodyDef_.angularDamping = 0;
    ballBodyDef_.fixedRotation = true;
    ballBodyDef_.linearDamping = 0;
    ballBodyDef_.enableSleep = false;
    ballBodyDef_.type = b2_dynamicBody;
    ballBodyDef_.position = {0.5f, 0.5f};
    ballBodyId_ = b2CreateBody(worldId_, &ballBodyDef_);
    ballCircle_.center = {0.0f, 0.0f};
    ballCircle_.radius = 0.032;
    ballShapeDef_ = b2DefaultShapeDef();
    ballShapeDef_.friction = 0.0f;
    ballShapeDef_.restitution = 1.0f;
    ballShapeId_ = b2CreateCircleShape(ballBodyId_, &ballShapeDef_, &ballCircle_);

    fieldBodyDef_ = b2DefaultBodyDef();
    fieldBodyDef_.angularDamping = 0;
    fieldBodyDef_.fixedRotation = true;
    fieldBodyDef_.linearDamping = 0;
    fieldBodyDef_.type = b2_staticBody;
    fieldBodyDef_.position = {0.0f, 0.0f};
    fieldBodyId_ = b2CreateBody(worldId_, &fieldBodyDef_);
    b2Vec2 vs[4] = {
        {0.0, 0.0},
        {0.0, HEIGHT_PLAYING_FIELD_M},
        {WIDTH_PLAYING_FIELD_M, HEIGHT_PLAYING_FIELD_M}, 
        {WIDTH_PLAYING_FIELD_M, 0.0}
    };
    fieldChainDef_ = b2DefaultChainDef();
    fieldChainDef_.count = 4;
    fieldChainDef_.points = vs;
    fieldChainDef_.isLoop = true;
    fieldChainDef_.friction = 0.0f;
    fieldChainDef_.restitution = 1.0f;
    fieldChainId_ = b2CreateChain(fieldBodyId_, &fieldChainDef_);

    goalBodyDef_ = b2DefaultBodyDef();
    goalBodyDef_.type = b2_staticBody;
    goalBodyDef_.position = {WIDTH_PLAYING_FIELD_M-0.07f, HEIGHT_PLAYING_FIELD_M/2};
    goalBodyId_ = b2CreateBody(worldId_, &goalBodyDef_);
    goalPolygon_ = b2MakeBox(0.01f, 0.15f);
    goalShapeDef_ = b2DefaultShapeDef();
    goalShapeDef_.isSensor = true;
    goalShapeId_ = b2CreatePolygonShape(goalBodyId_, &goalShapeDef_, &goalPolygon_);

    defenseUpBodyDef_ = b2DefaultBodyDef();
    defenseUpBodyDef_.type = b2_staticBody;
    defenseUpBodyDef_.position = {WIDTH_PLAYING_FIELD_M-0.23f, HEIGHT_PLAYING_FIELD_M*(1/4)};
    defenseUpBodyId_ = b2CreateBody(worldId_, &defenseUpBodyDef_);
    defenseUpPolygon_ = b2MakeBox(0.10f, HEIGHT_PLAYING_FIELD_M/2+0.005f);
    defenseUpShapeDef_ = b2DefaultShapeDef();
    defenseUpShapeDef_.isSensor = true;
    defenseUpShapeId_ = b2CreatePolygonShape(defenseUpBodyId_, &defenseUpShapeDef_, &defenseUpPolygon_);

    defenseDownBodyDef_ = b2DefaultBodyDef();
    defenseDownBodyDef_.type = b2_staticBody;
    defenseDownBodyDef_.position = {WIDTH_PLAYING_FIELD_M-0.23f, HEIGHT_PLAYING_FIELD_M*(3/4)};
    defenseDownBodyId_ = b2CreateBody(worldId_, &defenseDownBodyDef_);
    defenseDownPolygon_ = b2MakeBox(0.10f, HEIGHT_PLAYING_FIELD_M/2-0.005f);
    defenseDownShapeDef_ = b2DefaultShapeDef();
    defenseDownShapeDef_.isSensor = true;
    defenseDownShapeId_ = b2CreatePolygonShape(defenseDownBodyId_, &defenseDownShapeDef_, &defenseDownPolygon_);
}

void Ball::Update(cv::Point2f newPos)
{
    cv::Mat measurement = (cv::Mat_<float>(MEASUREMENT_SIZE, 1) << newPos.x, newPos.y);
    kalman_.correct(measurement);
    state_ = kalman_.predict();
}

void Ball::Update(cv::Point2f newPos, cv::Mat& img, float horizontal_res, float vertical_res)
{
    Update(newPos);

    b2DestroyBody(ballBodyId_);
    ballBodyDef_.position = {state_.at<float>(0), state_.at<float>(2)};
    ballBodyDef_.linearVelocity = {state_.at<float>(1)/0.0074f, state_.at<float>(3)/0.0074f};
    ballBodyId_ = b2CreateBody(worldId_, &ballBodyDef_);
    ballShapeId_ = b2CreateCircleShape(ballBodyId_, &ballShapeDef_, &ballCircle_);

    float timeStep = 1.0f / 1000.0f;
    int subStepCount = 1;
    for (int i = 0; i < 120; ++i)
    {   
        b2World_Step(worldId_, timeStep, subStepCount);
        b2Vec2 pos = b2Body_GetPosition(ballBodyId_);
        cv::Point2f ball_pos {pos.x*horizontal_res, pos.y*vertical_res};
        cv::circle(img, ball_pos, 5, cv::Scalar(0, 255, 0));

        b2SensorEvents sensorEvents = b2World_GetSensorEvents(worldId_);
        
        int keeperTiming = 9999;
        int defenseTiming = 9999;

        /*if (b2LengthSquared(b2Body_GetLinearVelocity(ballBodyId_)) < 1)
        {
            b2Vec2 pos = b2Body_GetPosition(ballBodyId_);
            keeperTargetPosition_ = pos.y;
            //std::cout << "Slow Ball" << std::endl;
            fastOrSlowMove_ = false;
        } else */
        {
            fastOrSlowMove_ = true;
            for (int j = 0; j < sensorEvents.beginCount; j++)
            {
                if (sensorEvents.beginEvents[j].sensorShapeId.index1 == goalShapeId_.index1)
                {
                    if (j < keeperTiming && state_.at<float>(1) > 0)
                    {
                        b2Vec2 pos = b2Body_GetPosition(ballBodyId_);
                        cv::Point2f ball_pos {pos.x*horizontal_res, pos.y*vertical_res};
                        cv::circle(img, ball_pos, 5, cv::Scalar(255, 0, 0), 3);
                    
                        keeperTargetPosition_ = pos.y;
                        keeperTiming = j;
                    }
                } 
                
                if (sensorEvents.beginEvents[j].sensorShapeId.index1 == defenseUpShapeId_.index1)
                {
                    if (j < defenseTiming && state_.at<float>(1) > 0) 
                    {
                        b2Vec2 pos = b2Body_GetPosition(ballBodyId_);
                        cv::Point2f ball_pos {pos.x*horizontal_res, pos.y*vertical_res};
                        cv::circle(img, ball_pos, 5, cv::Scalar(255, 255, 0), 3);

                        defenseTargetPosition_ = pos.y+0.125f;
                        defenseTiming = j; 
                    }
                } else if (sensorEvents.beginEvents[j].sensorShapeId.index1 == defenseDownShapeId_.index1)
                {
                    if (j < defenseTiming && state_.at<float>(1) > 0) 
                    {
                        b2Vec2 pos = b2Body_GetPosition(ballBodyId_);
                        cv::Point2f ball_pos {pos.x*horizontal_res, pos.y*vertical_res};
                        cv::circle(img, ball_pos, 5, cv::Scalar(0, 255, 255), 3);

                    
                        defenseTargetPosition_ = pos.y-0.125f;
                        defenseTiming = j; 
                    }
                } 
            }
        }
        
        
    }
}

cv::Point2f Ball::GetPosition()
{
    return cv::Point2f(state_.at<float>(0), state_.at<float>(2));
}

cv::Point2f Ball::GetVelocity()
{
    return cv::Point2f(state_.at<float>(1), state_.at<float>(3));
}

float Ball::GetKeeperTargetPosition() 
{
    return keeperTargetPosition_;
}

float Ball::GetDefenseTargetPosition() 
{
    return defenseTargetPosition_;
}