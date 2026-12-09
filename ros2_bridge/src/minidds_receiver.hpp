#pragma once

#include <functional>
#include "message.pb.h"

namespace bridge{

    void receive_imu(const std::function<bool()> & tick,
                    const std::function<void(const minidds::Message &)> & on_message);
}
