#include "oxrmp/retry.hpp"
#include <chrono>
using namespace oxrmp;
int main() {
    Retry retry;
    auto now=Retry::Clock::time_point{};
    using namespace std::chrono;
    if(!retry.due(now)) return 1;
    for(unsigned expected : {1u,2u,4u,8u,8u}) {
        if(retry.failed(now)!=expected) return 2;
        if(retry.due(now+seconds(expected)-milliseconds(1))) return 3;
        now+=seconds(expected);
        if(!retry.due(now)) return 4;
    }
    retry.connected();
    if(retry.failed(now)!=1) return 5;
    retry.reject();
    if(retry.due(now+hours(1))) return 6;
    retry.reset();
    if(!retry.due(now) || retry.failed(now)!=1) return 7;
    return 0;
}
