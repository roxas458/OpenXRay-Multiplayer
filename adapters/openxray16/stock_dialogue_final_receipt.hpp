#pragma once
#include "oxrmp/native_guest_dialogue.hpp"
#include <optional>

namespace oxrmp::stock_dialogue {
// This is an exception-retention check only, never native permission to
// resume item delivery or manufacture/reapply an already committed quest.
// The sole native caller supplies the immutable final value AFTER the stock
// task, personal custody and ordinary NPC receipt were actually settled
// (or irreversibly failed into recovery). The exact transport reservation
// must still own the original acknowledged choice, even during an ACK gap.
template<class Retained>
bool retry_final_receipt(const observer_control::Lease& original,const observer_control::Lease& current,
    const native_guest_dialogue::Request& request,const std::optional<native_guest_dialogue::Outcome>& final,
    Retained&& retained)noexcept{
    namespace nd=native_guest_dialogue;
    try{
        return final&&original.same_lifetime(current)&&nd::valid(request)&&request.verb==nd::Verb::choose&&
            request.ack.scope.token==original.offer().token&&request.ack.scope.world==original.world()&&
            (final->status==nd::Status::committed||final->status==nd::Status::recovery)&&nd::valid(*final)&&
            retained(current,request);
    }catch(...){return false;}
}
}
