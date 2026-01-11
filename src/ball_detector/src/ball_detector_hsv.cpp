#include <iostream>
#include <queue>
#include <optional>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_srvs/srv/trigger.hpp>
#include <rclcpp_components/register_node_macro.hpp>

#include <opencv2/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/calib3d/calib3d.hpp>
#include <opencv2/objdetect/aruco_detector.hpp>

#include <image_transport/image_transport.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <sensor_msgs/image_encodings.hpp>
#include <geometry_msgs/msg/point.hpp>

#include <algorithm>

#include "definitions.hpp"
#include "ball.hpp"
#include "kicker_interfaces/srv/calibrate_roi.hpp"
#include "kicker_interfaces/srv/home_axis.hpp"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

namespace ball_detector
{
    using std::chrono::duration;
    using std::chrono::duration_cast;
    using std::chrono::high_resolution_clock;
    using std::chrono::milliseconds;

    class BallDetectorHSVNode : public rclcpp::Node
    {
    public:
        explicit BallDetectorHSVNode(const rclcpp::NodeOptions &options)
            : rclcpp::Node("ball_detector", options)
        {
            auto subscription_options = rclcpp::SubscriptionOptions();
            subscription_options.event_callbacks.message_lost_callback =
                [this](rclcpp::QOSMessageLostInfo &info)
            {
                std::cout << info.total_count_change << " missing imgs detected!!!" << std::endl;
                imgs_missing += info.total_count_change;
            };

            param_subscriber_ = std::make_shared<rclcpp::ParameterEventHandler>(this);

            // Declare Parameters and callbacks related to the HSV filtering
            {
                declare_parameter("ball_h_min", 99);
                declare_parameter("ball_h_max", 126);
                declare_parameter("ball_s_min", 133);
                declare_parameter("ball_s_max", 225);
                declare_parameter("ball_v_min", 117);
                declare_parameter("ball_v_max", 218);
                declare_parameter("erosion_kernel_size", 2);

                auto callback = [this](const rclcpp::Parameter &p)
                {
                    (void)p;
                    this->HSVFilterChanged_Callback();
                };
                ballHMinChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("ball_h_min", callback);
                ballHMaxChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("ball_h_max", callback);
                ballSMinChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("ball_s_min", callback);
                ballSMaxChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("ball_s_max", callback);
                ballVMinChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("ball_v_min", callback);
                ballVMaxChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("ball_v_max", callback);
                erosionKernelSizeChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("erosion_kernel_size", callback);

                HSVFilterChanged_Callback();
            }

            // Declare Parameters and callbacks related to the HSV filtering
            {
                declare_parameter("figure_yellow_h_min", 10);
                declare_parameter("figure_yellow_h_max", 30);
                declare_parameter("figure_yellow_s_min", 110);
                declare_parameter("figure_yellow_s_max", 190);
                declare_parameter("figure_yellow_v_min", 165);
                declare_parameter("figure_yellow_v_max", 255);

                auto callback = [this](const rclcpp::Parameter &p)
                {
                    (void)p;
                    this->FigureHSVFilterChanged_Callback();
                };
                figureYellowHMinChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("figure_yellow_h_min", callback);
                figureYellowHMaxChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("figure_yellow_h_max", callback);
                figureYellowSMinChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("figure_yellow_s_min", callback);
                figureYellowSMaxChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("figure_yellow_s_max", callback);
                figureYellowVMinChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("figure_yellow_v_min", callback);
                figureYellowVMaxChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("figure_yellow_v_max", callback);

                FigureHSVFilterChanged_Callback();
            }

            // Declare Parameters and callbacks related to the ROI
            {
                declare_parameter("roi_bottom_left_x", 95);
                declare_parameter("roi_bottom_left_y", 85);
                declare_parameter("roi_width", 583);
                declare_parameter("roi_height", 341);

                auto callback = [this](const rclcpp::Parameter &p)
                {
                    /*  Parameter unused, because we are always rebuild the entire range, independent of which parameter
                        actually changed. */
                    (void)p;

                    this->ROIChanged_Callback();
                };

                roiBottomLeftXChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("roi_bottom_left_x", callback);
                roiBottomLeftYChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("roi_bottom_left_y", callback);
                roiWidthChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("roi_width", callback);
                roiHeightChangedCallbackHandle_ = param_subscriber_->add_parameter_callback("roi_height", callback);

                ROIChanged_Callback();
            }

            auto qos_profile = rmw_qos_profile_sensor_data;
            qos_profile.depth = 1;

            ball_detection_publisher_ = image_transport::create_publisher(this, "ball_detection_img", rmw_qos_profile_default);
            goal_image_publisher_ = image_transport::create_publisher(this, "goal_image", rmw_qos_profile_default);
            mask_publisher_ = image_transport::create_publisher(this, "mask", rmw_qos_profile_default);

            subscription = image_transport::create_subscription(
                this, "/image",
                [this](sensor_msgs::msg::Image::ConstSharedPtr imgmsg)
                {
                    this->CameraImageCallback(imgmsg);
                },
                "raw", qos_profile, subscription_options);

            enableAxisService_ = create_service<std_srvs::srv::Trigger>("enable_axis",
                [this](std::shared_ptr<std_srvs::srv::Trigger::Request> request,
                    std::shared_ptr<std_srvs::srv::Trigger::Response> response)
                    {
                        this->EnableAxisService_Callback(request, response);
                    }
            );
            resetAxisService_ = create_service<std_srvs::srv::Trigger>("reset_axis",
                [this](std::shared_ptr<std_srvs::srv::Trigger::Request> request,
                    std::shared_ptr<std_srvs::srv::Trigger::Response> response)
                    {
                        this->ResetAxisService_Callback(request, response);
                    }
            );

            homeAxisService_ = create_service<kicker_interfaces::srv::HomeAxis>("home_axis",
                                                                      [this](std::shared_ptr<kicker_interfaces::srv::HomeAxis::Request> request,
                                                                             std::shared_ptr<kicker_interfaces::srv::HomeAxis::Response> response)
                                                                      {
                                                                          this->HomeAxisService_Callback(request, response);
                                                                      });

            calibrateROIService_ = create_service<kicker_interfaces::srv::CalibrateROI>("calibrate_roi",
                                                                                        [this](std::shared_ptr<kicker_interfaces::srv::CalibrateROI::Request> request,
                                                                                               std::shared_ptr<kicker_interfaces::srv::CalibrateROI::Response> response)
                                                                                        {
                                                                                            this->CalibrateROIService_Callback(request, response);
                                                                                        });

            ball_position_publisher = create_publisher<geometry_msgs::msg::Point>("ball_position", 10);

            keeperLateralPositionPublisher_ = create_publisher<std_msgs::msg::Float32>("keeper_target_position", rclcpp::QoS(rclcpp::KeepLast(1), qos_profile));
            defenseLateralPositionPublisher_ = create_publisher<std_msgs::msg::Float32>("defense_target_position", rclcpp::QoS(rclcpp::KeepLast(1), qos_profile));

            serverAddress.sin_family = AF_INET;
            serverAddress.sin_port = htons(10000);
            serverAddress.sin_addr.s_addr = inet_addr("192.168.32.50");
            sockfd = socket(AF_INET, SOCK_DGRAM, 0);

            /*  TODO: Change how the camera_calibration matrix is handled*/
            cv::Mat camera_coef = (cv::Mat_<double>(3, 3) << 737.44160061, 0.0, 272.43857512, 0.0, 767.36009048,
                                   361.01795674, 0.0, 0.0, 1.0);
            cv::Mat dist_coef = (cv::Mat_<double>(1, 5) << -0.21467349, -0.42336765, -0.03527003, 0.05446525,
                                 0.23626147);
            cv::initUndistortRectifyMap(camera_coef, dist_coef, cv::Mat(), camera_coef, {838, 544}, CV_32FC1, undistortMap1, undistortMap2);

            cv::Mat figureMask_ = cv::Mat::zeros(cv::Size(get_parameter("roi_width").as_int(), get_parameter("roi_height").as_int()), CV_32FC1);
            cv::Mat mask_ = cv::Mat::zeros(cv::Size(get_parameter("roi_width").as_int(), get_parameter("roi_height").as_int()), CV_32FC1);
        }

        ~BallDetectorHSVNode()
        {
            std::cout << "Missed " << imgs_missing << "/" << img_complete << " imgs" << std::endl;
        }

    private:
        std::shared_ptr<rclcpp::ParameterEventHandler> param_subscriber_;
        cv::Scalar hsvMin_;
        cv::Scalar hsvMax_;
        cv::Mat structuringElement_;
        cv::Mat undistortMap1;
        cv::Mat undistortMap2;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> ballHMinChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> ballHMaxChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> ballSMinChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> ballSMaxChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> ballVMinChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> ballVMaxChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> erosionKernelSizeChangedCallbackHandle_;
        void HSVFilterChanged_Callback()
        {
            hsvMin_ = cv::Scalar(
                this->get_parameter("ball_h_min").as_int(),
                this->get_parameter("ball_s_min").as_int(),
                this->get_parameter("ball_v_min").as_int());
            hsvMax_ = cv::Scalar(
                this->get_parameter("ball_h_max").as_int(),
                this->get_parameter("ball_s_max").as_int(),
                this->get_parameter("ball_v_max").as_int());

            int erosion_size = this->get_parameter("erosion_kernel_size").as_int();
            structuringElement_ = cv::getStructuringElement(cv::MORPH_RECT,
                                                            cv::Size(2 * erosion_size + 1, 2 * erosion_size + 1),
                                                            cv::Point(erosion_size, erosion_size));
        }

        cv::Mat figureMask_;
        cv::Scalar figureYellowHSVMin_;
        cv::Scalar figureYellowHSVMax_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> figureYellowHMinChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> figureYellowHMaxChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> figureYellowSMinChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> figureYellowSMaxChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> figureYellowVMinChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> figureYellowVMaxChangedCallbackHandle_;
        void FigureHSVFilterChanged_Callback()
        {
            figureYellowHSVMin_ = cv::Scalar(
                this->get_parameter("figure_yellow_h_min").as_int(),
                this->get_parameter("figure_yellow_s_min").as_int(),
                this->get_parameter("figure_yellow_v_min").as_int());
            figureYellowHSVMax_ = cv::Scalar(
                this->get_parameter("figure_yellow_h_max").as_int(),
                this->get_parameter("figure_yellow_s_max").as_int(),
                this->get_parameter("figure_yellow_v_max").as_int());
        }
        
        rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr enableAxisService_;
        void EnableAxisService_Callback(std::shared_ptr<std_srvs::srv::Trigger::Request> request,
                                        std::shared_ptr<std_srvs::srv::Trigger::Response> response)
        {
            (void) request;
            ENABLE_AXIS_COMMAND cmd;
            sendto(sockfd, &cmd, sizeof(cmd), 0, (const struct sockaddr *) &serverAddress, sizeof(serverAddress));
        }

        rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr resetAxisService_;
        void ResetAxisService_Callback(std::shared_ptr<std_srvs::srv::Trigger::Request> request,
                                        std::shared_ptr<std_srvs::srv::Trigger::Response> response)
        {
            (void) request;
            RESET_AXIS_COMMAND cmd;
            sendto(sockfd, &cmd, sizeof(cmd), 0, (const struct sockaddr *) &serverAddress, sizeof(serverAddress));
        }

        rclcpp::Service<kicker_interfaces::srv::HomeAxis>::SharedPtr homeAxisService_;
        void HomeAxisService_Callback(std::shared_ptr<kicker_interfaces::srv::HomeAxis::Request> request,
                                      std::shared_ptr<kicker_interfaces::srv::HomeAxis::Response> response)
        {
            HOME_COMMAND cmd;
            cmd.currentKeeperPos = request->current_keeper_pos;
            cmd.currentDefensePos = request->current_defense_pos;
            sendto(sockfd, &cmd, sizeof(cmd), 0, (const struct sockaddr *) &serverAddress, sizeof(serverAddress));
        }

        cv::Rect ROI_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> roiBottomLeftXChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> roiBottomLeftYChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> roiWidthChangedCallbackHandle_;
        std::shared_ptr<rclcpp::ParameterCallbackHandle> roiHeightChangedCallbackHandle_;
        float hResMMPerPixel_ = 0.0f;
        float vResMMPerPixel_ = 0.0f;
        void ROIChanged_Callback()
        {
            ROI_ = cv::Rect(get_parameter("roi_bottom_left_x").as_int(),
                            get_parameter("roi_bottom_left_y").as_int(),
                            get_parameter("roi_width").as_int(),
                            get_parameter("roi_height").as_int());
            hResMMPerPixel_ = WIDTH_PLAYING_FIELD_MM / float(get_parameter("roi_width").as_int());
            vResMMPerPixel_ = HEIGHT_PLAYING_FIELD_MM / float(get_parameter("roi_height").as_int());
        }

        image_transport::Subscriber subscription;
        cv::Mat lastImage_;
        cv::Mat lastFieldImage_;
        cv::Mat mask_;
        Ball ball_;
        void CameraImageCallback(sensor_msgs::msg::Image::ConstSharedPtr &imgmsg)
        {
            auto t1 = high_resolution_clock::now();

            cv_bridge::CvImagePtr cv_ptr;
            try
            {
                cv_ptr = cv_bridge::toCvCopy(imgmsg, sensor_msgs::image_encodings::BGR8);
            }
            catch (cv_bridge::Exception &e)
            {
                RCLCPP_ERROR(this->get_logger(), "cv_bridge exception: %s", e.what());
                return;
            }
            cv::Mat img = cv_ptr->image;

            cv::remap(img.clone(), img, undistortMap1, undistortMap2, cv::INTER_CUBIC);
            img.copyTo(lastImage_);
            img = img(ROI_);
            img.copyTo(lastFieldImage_);

            cv::cvtColor(img, img, cv::COLOR_BGR2HSV);

            cv::inRange(img, hsvMin_, hsvMax_, mask_);
            cv::erode(mask_, mask_, structuringElement_);

            std_msgs::msg::Header hdr;
            sensor_msgs::msg::Image::SharedPtr msg = cv_bridge::CvImage(hdr, "mono8", mask_).toImageMsg();
            mask_publisher_.publish(msg);

            std::vector<std::vector<cv::Point>> contours;
            cv::findContours(mask_, contours, cv::RETR_LIST, cv::CHAIN_APPROX_NONE);

            if (contours.size() > 0)
            {
                std::sort(contours.begin(), contours.end(),
                          [](const std::vector<cv::Point> c1, std::vector<cv::Point> c2)
                          {
                              return cv::contourArea(c1, false) < cv::contourArea(c2, false);
                          });

                std::vector<cv::Point> poly;
                cv::Point2f center;
                float radius;
                cv::approxPolyDP(contours[contours.size() - 1], poly, 3, true);
                cv::minEnclosingCircle(poly, center, radius);

                cv::cvtColor(img, img, cv::COLOR_HSV2RGB);
                cv::circle(img, center, (int)radius, cv::Scalar(255, 255, 255), 2);
                geometry_msgs::msg::Point p;
                p.x = center.x;
                p.y = center.y;
                p.z = 0;
                ball_position_publisher->publish(p);

                center.x = center.x / ROI_.width * WIDTH_PLAYING_FIELD_M;
                center.y = center.y / ROI_.height * HEIGHT_PLAYING_FIELD_M;
                ball_.Update(center, img, ROI_.width / WIDTH_PLAYING_FIELD_M, ROI_.height / HEIGHT_PLAYING_FIELD_M);

                std_msgs::msg::Header hdr;
                sensor_msgs::msg::Image::SharedPtr msg = cv_bridge::CvImage(hdr, "rgb8", img).toImageMsg();
                ball_detection_publisher_.publish(msg);

                if (/*ball_.FastOrSlowMove()*/true){
                    MOVE_COMMAND cmd;
                    cmd.keeperTarget = std::clamp(int(ball_.GetKeeperTargetPosition() * 1000), 235, 455);
                    cv::circle(img, cv::Point2f(540.0, cmd.keeperTarget * ROI_.height / HEIGHT_PLAYING_FIELD_MM), 5, cv::Scalar(0, 255, 0), 3);

                    if (ball_.GetDefenseTargetPosition() >= 0.205 && ball_.GetDefenseTargetPosition() <= 0.455)
                    {
                        cmd.defenseTarget = int(ball_.GetDefenseTargetPosition() * 1000);
                        cv::circle(img, cv::Point2f(520.0, cmd.defenseTarget / ROI_.height / HEIGHT_PLAYING_FIELD_MM), 5, cv::Scalar(0, 255, 0), 3);
                    }
                    sendto(sockfd, &cmd, sizeof(cmd), 0, (const struct sockaddr *)&serverAddress, sizeof(serverAddress));
                    }
                } else 
                {
                    /*SLOW_MOVE_COMMAND cmd;
                    cmd.keeperTarget = std::clamp(int(ball_.GetKeeperTargetPosition() * 1000), 235, 455);*/
                    // Die 3 Zeilen machen, dass der ball_detection_img stream immer angezeigt wird
                    cv::cvtColor(img, img, cv::COLOR_HSV2RGB);
                    sensor_msgs::msg::Image::SharedPtr msg = cv_bridge::CvImage(hdr, "rgb8", img).toImageMsg();
                    ball_detection_publisher_.publish(msg);
                    
                }

            auto t2 = high_resolution_clock::now();
            duration<double, std::milli> ms_double = t2 - t1;
            std::cout << "Function runtime: " << ms_double.count() << "ms" << std::endl;
        }

        rclcpp::Service<kicker_interfaces::srv::CalibrateROI>::SharedPtr calibrateROIService_;
        void CalibrateROIService_Callback(std::shared_ptr<kicker_interfaces::srv::CalibrateROI::Request> request,
                                          std::shared_ptr<kicker_interfaces::srv::CalibrateROI::Response> response)
        {
            (void)request; // Parameter unused, because service request is empty

            cv::aruco::Dictionary dictionary = cv::aruco::getPredefinedDictionary(cv::aruco::DICT_4X4_100);
            std::vector<std::vector<cv::Point2f>> markerCorners, rejectedCandidates;
            cv::aruco::DetectorParameters detectorParams = cv::aruco::DetectorParameters();
            std::vector<int> markerIds;
            //Hier image anpassen
            cv::imwrite("/home/nvidia/5G-Auto-Kicker/last_image.jpg", lastImage_);
            cv::aruco::ArucoDetector detector(dictionary, detectorParams);
            detector.detectMarkers(lastImage_, markerCorners, markerIds, rejectedCandidates);

            // Generate Picture with colored detected markers
            cv::Mat outputImage = lastImage_.clone();
            cv::aruco::drawDetectedMarkers(outputImage, markerCorners, markerIds);
            cv::imwrite("/home/nvidia/5G-Auto-Kicker/outputImage.jpg", outputImage);

            cv::Point2f bottomLeftCorner = {99999, 99999};
            cv::Point2f topRightCorner = {0, 0};

            
            for (auto it = markerCorners.begin(); it != end(markerCorners); ++it)
            {
                for (auto inner_it = it->begin(); inner_it != end(*it); ++inner_it)
                {
                    bottomLeftCorner.x = std::min(inner_it->x, bottomLeftCorner.x);
                    bottomLeftCorner.y = std::min(inner_it->y, bottomLeftCorner.y);

                    topRightCorner.x = std::max(inner_it->x, topRightCorner.x);
                    topRightCorner.y = std::max(inner_it->y, topRightCorner.y);
                }
            }

            response->aruco_bottom_left_x = bottomLeftCorner.x;
            response->aruco_bottom_left_y = bottomLeftCorner.y;
            response->aruco_top_right_x = topRightCorner.x;
            response->aruco_top_right_y = topRightCorner.y;
            response->aruco_width = topRightCorner.x - bottomLeftCorner.x;
            response->aruco_height = topRightCorner.y - bottomLeftCorner.y;

            response->field_width = response->aruco_width / (float)WIDTH_ARUCO_TOTAL_MM * WIDTH_PLAYING_FIELD_MM;
            response->field_height = response->aruco_height / (float)HEIGHT_ARUCO_TOTAL_MM * HEIGHT_PLAYING_FIELD_MM;
            response->field_bottom_left_x =
                response->aruco_bottom_left_x + (response->aruco_width - response->field_width) / 2;
            response->field_bottom_left_y =
                response->aruco_bottom_left_y + (response->aruco_height - response->field_height) / 2;
                
            response->detected_marker_ids = markerIds;

            if(markerIds.size() >0) {
                set_parameter(rclcpp::Parameter("roi_width", response->field_width));
                set_parameter(rclcpp::Parameter("roi_height", response->field_height));
                set_parameter(rclcpp::Parameter("roi_bottom_left_x", response->field_bottom_left_x));
                set_parameter(rclcpp::Parameter("roi_bottom_left_y", response->field_bottom_left_y));
                response->success = true;
            }
            else {
                response->success = false;
            }
            
        }

        rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr ball_position_publisher;
        image_transport::Publisher ball_detection_publisher_;
        image_transport::Publisher goal_image_publisher_;
        bool goal_img = true;
        image_transport::Publisher mask_publisher_;

        int64_t last_img_id{-1};
        int64_t imgs_missing{0};
        int64_t img_complete{0};

        rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr keeperLateralPositionPublisher_;
        rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr defenseLateralPositionPublisher_;

        int sockfd;
        struct sockaddr_in serverAddress;
    };
}

RCLCPP_COMPONENTS_REGISTER_NODE(ball_detector::BallDetectorHSVNode)
