#pragma once

#include <opencv2/opencv.hpp>

#include <box2d/box2d.h>

#include "definitions.hpp"

constexpr uint32_t STATE_SIZE = 4;
constexpr uint32_t MEASUREMENT_SIZE = 2;

class Ball
{
public:
    Ball();

    void Update(cv::Point2f newPos);
    void Update(cv::Point2f newPos, cv::Mat& img, float horizontal_res, float vertical_res);

    cv::Point2f GetPosition();
    cv::Point2f GetVelocity();

    float GetKeeperTargetPosition();
    float GetDefenseTargetPosition();
    bool FastOrSlowMove();

private:
    cv::KalmanFilter kalman_;
    cv::Mat state_{STATE_SIZE, 1, CV_32F};

    float keeperTargetPosition_ = 0;
    float defenseTargetPosition_ = 0;
    bool fastOrSlowMove_ = true;
    
    b2WorldDef worldDef_;
    b2WorldId worldId_;

    b2BodyDef ballBodyDef_;
    b2BodyId ballBodyId_;
    b2Circle ballCircle_;
    b2ShapeDef ballShapeDef_;
    b2ShapeId ballShapeId_;

    b2BodyDef fieldBodyDef_;
    b2BodyId fieldBodyId_;
    b2ChainDef fieldChainDef_;
    b2ChainId fieldChainId_;

    b2BodyDef goalBodyDef_;
    b2BodyId goalBodyId_;
    b2Polygon goalPolygon_;
    b2ShapeDef goalShapeDef_;
    b2ShapeId goalShapeId_;

    b2BodyDef defenseUpBodyDef_;
    b2BodyId defenseUpBodyId_;
    b2Polygon defenseUpPolygon_;
    b2ShapeDef defenseUpShapeDef_;
    b2ShapeId defenseUpShapeId_;

    b2BodyDef defenseDownBodyDef_;
    b2BodyId defenseDownBodyId_;
    b2Polygon defenseDownPolygon_;
    b2ShapeDef defenseDownShapeDef_;
    b2ShapeId defenseDownShapeId_;
};