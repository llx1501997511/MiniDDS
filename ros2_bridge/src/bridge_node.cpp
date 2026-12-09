#include <algorithm>
#include <exception>
#include <iostream>
#include <memory>
#include <string>

#include "minidds_receiver.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include "rcl_interfaces/msg/parameter_descriptor.hpp"


int main(int argc,char ** argv){
    rclcpp::init(argc,argv);
    const auto node=std::make_shared<rclcpp::Node>("minidds_bridge");

    rcl_interfaces::msg::ParameterDescriptor setting;
    setting.read_only = true;
    setting.description = "ROS 2 output topic, set at node startup";
    //第一个output_topic，是在代码当变量用的，而第一个参数output_topic是给终端输入参数用的
    const auto output_topic =
        node->declare_parameter<std::string>("output_topic", "/minidds/imu", setting);
    const auto publisher =
        node->create_publisher<std_msgs::msg::String>(output_topic, 10);

    rclcpp::executors::SingleThreadedExecutor executor;
    executor.add_node(node);

    int exit_code=0;
    try{
        bridge::receive_imu(
            [&]{
                if(!rclcpp::ok())   return false;
                executor.spin_some();
                return rclcpp::ok();
            },[&](const minidds::Message & msg){
                if(!rclcpp::ok())   return;
                const auto & payload=msg.payload();
                //检查字符
                if(payload.size()>256||
                    !std::all_of(payload.begin(),payload.end(),[](unsigned char ch){
                    return ch>=0x20&&ch<=0x7e;
                })){
                    RCLCPP_WARN(node->get_logger(),"skipped non-demo payload(%zu bytes)",
                        payload.size());
                    return;
                }
                //正常进入
                std_msgs::msg::String output;
                output.data=msg.topic()+"\t"+std::to_string(msg.seq())+
                    "\t"+payload;
                publisher->publish(output);
                RCLCPP_INFO(node->get_logger(),"published MiniDDS seq=%llu",
                                static_cast<unsigned long long>(msg.seq()));

            }
        );//receive
        if(rclcpp::ok()){
            RCLCPP_WARN(node->get_logger(),"MiniDDS disconnected;restart after server");
            exit_code=1;
        }


    }catch(const std::exception & error){
        if(rclcpp::ok()){
            std::cerr<<"bridge:"<<error.what()<<'\n';
            exit_code=1;
        }
    }
    if(rclcpp::ok())rclcpp::shutdown();
    return exit_code;

}
