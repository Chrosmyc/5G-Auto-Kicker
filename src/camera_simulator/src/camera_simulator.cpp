#include <chrono>
#include <functional>
#include <cstdio>

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_components/register_node_macro.hpp>
#include <image_transport/image_transport.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <sensor_msgs/image_encodings.hpp>
#include <ament_index_cpp/get_package_share_directory.hpp>

#include <opencv2/core/core.hpp>
#include <opencv2/videoio.hpp>

namespace camera_simulator
{
  using namespace std::chrono_literals;

  class CameraSimulatorNode : public rclcpp::Node
  {
      public:
      explicit CameraSimulatorNode(const rclcpp::NodeOptions& options) 
          : rclcpp::Node("ball_detector", options),
          capture_(ament_index_cpp::get_package_share_directory("camera_simulator")+"/resources/kicker_test_movie.mp4")
      {
        auto qos = rmw_qos_profile_default;
        qos.depth = 10;

        image_publisher_ = image_transport::create_publisher(this, "image", qos);
        timer_ = create_wall_timer(4ms, std::bind(&CameraSimulatorNode::timer_callback, this));

      }

      private:
      void timer_callback()
      {
        cv::Mat frame;
        if (capture_.read(frame))
        {
          std_msgs::msg::Header hdr;
          sensor_msgs::msg::Image::SharedPtr msg = cv_bridge::CvImage(hdr, "bgr8", frame).toImageMsg();
          image_publisher_.publish(msg);
        } else {
          capture_.set(cv::CAP_PROP_POS_FRAMES, 0);
        }        
      }

      rclcpp::TimerBase::SharedPtr timer_;
      image_transport::Publisher image_publisher_;
      cv::VideoCapture capture_;
  };

}

RCLCPP_COMPONENTS_REGISTER_NODE(camera_simulator::CameraSimulatorNode);
