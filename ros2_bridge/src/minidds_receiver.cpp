#include "minidds_receiver.hpp"
#include "minidds/Codec.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <system_error>
#include <unistd.h>

namespace bridge{
namespace{
    constexpr int kPort=8000;
    constexpr char kTopic[]="imu";

    [[noreturn]] void system_failure(const char * operation){
        const int error=errno;
        throw std::system_error(error,std::generic_category(),operation);
    }

class Socket{
public:
    explicit Socket(int fd):fd_(fd){}
    ~Socket(){::close(fd_);}
    Socket(const Socket &)=delete;
    Socket & operator=(const Socket &)=delete;
    int get() const {return fd_;}
private:
    int fd_;
};

void send_all(int fd,const std::string & frame){
    std::size_t offset=0;
    while(offset<frame.size()){
        const auto n=::send(fd,frame.data()+offset,frame.size()-offset,MSG_NOSIGNAL);

        if(n>0){
            offset+=static_cast<std::size_t>(n);
        }else if(n<0&&errno==EINTR){
            continue;
        }else if(n<0){
            system_failure("send SUB");
        }else{
            throw std::runtime_error("send SUB returned 0");
        }
    }
}

}//namespace

void receive_imu(const std::function<bool()> & tick,const std::function<void(const minidds::Message & )> & on_message){
    const int fd=::socket(AF_INET,SOCK_STREAM|SOCK_CLOEXEC,0);
    if(fd<0) system_failure("socket");
    const Socket socket(fd);

    sockaddr_in address{};
    address.sin_family=AF_INET;
    address.sin_port=htons(kPort);
    address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(::connect(socket.get(),reinterpret_cast<const sockaddr *>(&address),sizeof(address))<0){
        system_failure("connect 127.0.0.1:8000");
    }

    minidds::Envelope request;
    auto * subscription = request.mutable_control();
    subscription->set_type(minidds::Control::SUB);
    subscription->set_topic(kTopic);
    std::string bytes;
    if(!request.SerializeToString(&bytes)){
        throw std::runtime_error("cannot serialize SUB");
    }
    send_all(socket.get(),minidds::Codec::encode(bytes));

    const int epoll_fd=::epoll_create1(EPOLL_CLOEXEC);
    if(epoll_fd<0)  system_failure("epoll_create1");
    const Socket epoll(epoll_fd);

    epoll_event interest{};
    interest.events =EPOLLIN;
    if(::epoll_ctl(epoll.get(),EPOLL_CTL_ADD,socket.get(),&interest)<0){
        system_failure("epoll_ctl ADD");
    }

    std::string buffer;
    char chunk[4096];
    epoll_event ready{};

    while(tick()){
        const int result=::epoll_wait(epoll.get(),&ready,1,100);
        if(result==0||(result<0 && errno==EINTR))    continue;
        if(result<0)system_failure("epoll_wait");

        const auto n=::recv(socket.get(),chunk,sizeof(chunk),MSG_DONTWAIT);
        if(n==0)    return;
        if(n<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))   continue;
        if(n<0) system_failure("recv");
        buffer.append(chunk,static_cast<std::size_t>(n));

        for(const auto & frame:minidds::Codec::decode(buffer)){
            minidds::Envelope envelope;
            if(envelope.ParseFromString(frame)&&envelope.has_message()&&
                    envelope.message().topic()==kTopic){
                on_message(envelope.message());
            }
        }
    }
}

}
