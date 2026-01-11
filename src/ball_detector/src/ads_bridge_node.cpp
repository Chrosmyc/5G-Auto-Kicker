#include <iostream>
#include <queue>
#include <optional>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float32.hpp>
#include <rclcpp_components/register_node_macro.hpp>

#include <AdsLib.h>
#include <AdsNotificationOOI.h>
#include <AdsVariable.h>

#include <algorithm>

namespace ads_bridge
{   

class ADSBridgeNode : public rclcpp::Node
{
    public:
    explicit ADSBridgeNode(const rclcpp::NodeOptions& options) 
        : rclcpp::Node("ads_bridge", options)
    {
        AdsRoute_.emplace(remoteIP_, remoteNetId_, 851);
        EnableKeeperLateralAxis();
        EnableDefenseLateralAxis();

        auto qos_profile = rmw_qos_profile_sensor_data;
        qos_profile.depth = 1;

        keeperLateralPositionSubscriber_ = create_subscription<std_msgs::msg::Float32>(
            "keeper_target_position",
            rclcpp::QoS(rclcpp::KeepLast(1), qos_profile),
            [this](const std_msgs::msg::Float32::SharedPtr msg) {this->KeeperTargetUpdateCallback(msg);});
        defenseLateralPositionSubscriber_ = create_subscription<std_msgs::msg::Float32>(
            "defese_target_position",
            rclcpp::QoS(rclcpp::KeepLast(1), qos_profile),
           [this](const std_msgs::msg::Float32::SharedPtr msg) {this->DefenseTargetUpdateCallback(msg);});
    }

    ~ADSBridgeNode()
    {
    }

    private:
        const char* remoteIP_ {"192.168.0.50"};
        AmsNetId remoteNetId_{5,155,150,145,1,1};
        std::optional<AdsDevice> AdsRoute_;

        // Keeper lateral ADS Variables
        std::optional<AdsVariable<bool>> enableAxis_KL_;
        std::optional<AdsVariable<double>> position_KL_;
        std::optional<AdsVariable<double>> velocity_KL_;
        std::optional<AdsVariable<bool>> executeMove1_KL_;
        std::optional<AdsVariable<bool>> executeMove2_KL_;
        bool doubleBuffer_KL_ = true;
        void EnableKeeperLateralAxis()
        {
            if(AdsRoute_)
            {
                enableAxis_KL_.emplace(AdsRoute_.value(), "enableAxis_KL");
                enableAxis_KL_.value() = true;

                if(enableAxis_KL_)
                {
                    position_KL_.emplace(AdsRoute_.value(), "position_KL");
                    velocity_KL_.emplace(AdsRoute_.value(), "velocity_KL");
                    executeMove1_KL_.emplace(AdsRoute_.value(), "executeMoveAbsolute1_KL");
                    executeMove2_KL_.emplace(AdsRoute_.value(), "executeMoveAbsolute2_KL");
                }
            }   
        }
        rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr keeperLateralPositionSubscriber_;
        void KeeperTargetUpdateCallback(const std_msgs::msg::Float32::SharedPtr msg)
        {
            position_KL_.value() = msg->data;
            if(doubleBuffer_KL_)
            {
                executeMove1_KL_.value() = true;
                executeMove2_KL_.value() = false;
                doubleBuffer_KL_ = false;
            } else 
            {
                executeMove1_KL_.value() = false;
                executeMove2_KL_.value() = true;
                doubleBuffer_KL_ = true;
            }
        }

        // Defense lateral ADS Variables
        std::optional<AdsVariable<bool>> enableAxis_DL_;
        std::optional<AdsVariable<double>> position_DL_;
        std::optional<AdsVariable<double>> velocity_DL_;
        std::optional<AdsVariable<bool>> executeMove1_DL_;
        std::optional<AdsVariable<bool>> executeMove2_DL_;
        bool doubleBuffer_DL_ = true;
        void EnableDefenseLateralAxis()
        {
            if(AdsRoute_)
            {
                enableAxis_DL_.emplace(AdsRoute_.value(), "enableAxis_DL");
                enableAxis_DL_.value() = true;

                if(enableAxis_DL_)
                {
                    position_DL_.emplace(AdsRoute_.value(), "position_DL");
                    velocity_DL_.emplace(AdsRoute_.value(), "velocity_DL");
                    executeMove1_DL_.emplace(AdsRoute_.value(), "executeMoveAbsolute1_DL");
                    executeMove2_DL_.emplace(AdsRoute_.value(), "executeMoveAbsolute2_DL");
                }
            }      
        }
        rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr defenseLateralPositionSubscriber_;
        void DefenseTargetUpdateCallback(const std_msgs::msg::Float32::SharedPtr msg)
        {
            position_DL_.value() = msg->data;
            if(doubleBuffer_DL_)
            {
                executeMove1_DL_.value() = true;
                executeMove2_DL_.value() = false;
                doubleBuffer_DL_ = false;
            } else 
            {
                executeMove1_DL_.value() = false;
                executeMove2_DL_.value() = true;
                doubleBuffer_DL_ = true;
            }
        }
};

}

RCLCPP_COMPONENTS_REGISTER_NODE(ads_bridge::ADSBridgeNode)
