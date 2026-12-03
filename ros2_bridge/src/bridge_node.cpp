#include <chrono>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

using namespace std::chrono_literals;

int main(int argc,char ** argv){
    rclcpp::init(argc,argv);
    const auto node=std::make_shared<rclcpp::Node>("minidds_bridge");
    const auto publisher=
        node->create_publisher<std_msgs::msg::String>("/minidds/imu",10);
    const auto timer=node->create_wall_timer(2s,[publisher](){
        std_msgs::msg::String output;
        output.data="imu\t0\tpreview-v2";
        publisher->publish(output);
    });
    RCLCPP_INFO(node->get_logger(), "Publishing preview data on /minidds/imu every 2 s");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;

}
