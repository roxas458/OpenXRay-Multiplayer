#pragma once
#include <cstddef>

namespace oxrmp::checkpoint_read_schedule {
// All three read-only publications share the same ordered ENet channel.
// Remember a blocked stream's turn until its REAL packet can fit. Rotating
// on every host frame (or letting smaller packets jump a blocked stream)
// starves a larger page whenever the receiver drains at a fixed RTT cadence.
// Idle and serviced streams advance; a blocked publication owns no data,
// does not consume an ordinal, and holds only this optional read turn.
enum class Stream:std::size_t {journal,markers,watch,end};
enum class Step {idle,queued,blocked,error};
class Rotation {
    std::size_t next_{};
public:
    template<class Visit> bool run(Visit&& visit){
        constexpr auto count=static_cast<std::size_t>(Stream::end);
        for(std::size_t n=0;n<count;++n){
            const auto result=visit(static_cast<Stream>(next_));
            if(result==Step::error)return false;
            if(result==Step::blocked)return true;
            next_=(next_+1)%count;
        }
        return true;
    }
};
}
