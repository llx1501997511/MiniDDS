#include <exception>
#include <iostream>
#include "minidds_receiver.hpp"

int main(){
    try{
        int received=0;
        bridge::receive_imu([&]{return received==0;},
            [&](const minidds::Message & msg){
                received++;
                std::cout<<msg.topic()<<' '<<msg.seq()<<' '<<
                    msg.payload()<<std::endl;
            });
        return received>0?0:1;
    }catch(const std::exception & error){
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
