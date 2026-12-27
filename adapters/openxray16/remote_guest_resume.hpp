#pragma once
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include <string>

namespace oxrmp::remote_join_menu {
// Value-only continuation of the user's explicit native Join. Neither a
// credential secret, old socket, install mark, role, body, nor old local
// checkpoint path survives an actual native scene teardown in this record.
struct ResumeOrigin final {
    std::string host;
    std::uint16_t port{};
    bootstrap::Offer previous;
    party_profile::World world;
    personal::Binding member;
    std::uint32_t minimum_generation{}; // actual signed supplemental trial retry requires a strictly newer writer
    bool valid()const noexcept{
        return !host.empty()&&host.size()<=15&&host.find('\0')==std::string::npos&&port&&world.valid()&&
            previous.basis==bootstrap::Basis::checkpoint_bound&&bootstrap::wire::codec::offer_ok(previous)&&
            previous.campaign==member.campaign()&&previous.target.manifest==member.manifest();
    }
    bool matches(const bootstrap::Offer& offer,const party_profile::World& actual,const personal::Binding& exact)const noexcept{
        return valid()&&bootstrap::same(previous,offer)&&actual==world&&exact.campaign()==member.campaign()&&
            exact.manifest()==member.manifest()&&exact.player()==member.player();
    }
    // Same exact approved member may reconnect to the current unchanged
    // baseline after ordinary network loss, or a genuinely newer verified
    // baseline after host checkpoint/load/travel. In either case it MUST be
    // a new offered token on a fresh handshake. No rollback to a stale source.
    bool candidate(const bootstrap::Offer& offer,const party_profile::World& actual)const noexcept{
        return valid()&&bootstrap::wire::codec::offer_ok(offer)&&offer.basis==bootstrap::Basis::checkpoint_bound&&
            offer.campaign==previous.campaign&&bootstrap::compatible_world(offer.target,previous.target)&&actual==world&&
            !(offer.token==previous.token)&&(minimum_generation?
                // A just-enrolled late member may still be rejoining while
                // the host performs another real save/level transition. In
                // the same epoch only that actual map is eligible; a newer
                // native scene epoch can name another verified campaign map,
                // but cannot drop the signed monotonically increasing
                // writer-generation floor. The host still independently
                // proves the actual enrolled profile, never a fake starter.
                ((offer.base.epoch>previous.base.epoch||
                  (offer.base.epoch==previous.base.epoch&&offer.base.level==previous.base.level))&&
                 offer.base.generation>=minimum_generation&&bootstrap::newer(offer.base,previous.base)):(offer.base==previous.base||bootstrap::newer(offer.base,previous.base)));
    }
    bool durable()const noexcept{
        try{
            if(!valid())return false;
            const auto saved=remote_member_auth::load(remote_member_auth::Role::guest,previous.target,previous.campaign,member.player(),true);
            return saved&&saved->binding().player()==member.player()&&saved->binding().campaign()==member.campaign()&&saved->binding().manifest()==member.manifest();
        }catch(...){return false;}
    }
};
}
