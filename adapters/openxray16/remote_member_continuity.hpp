#pragma once
#include "oxrmp/endpoint.hpp"
#if defined(OXRMP_CHECKPOINT_NATIVE_HANDOFF_PRESENT)
#include "party_rollback_hooks.hpp"
#include "remote_host_campaign.hpp"
#include "guest_story_scope.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include "oxrmp/personal_profile_store.hpp"
#include <set>

// The remote checkpoint lane does not have an observer/native actor lease.
// A future actual same-Link native provider may pass this gate ONLY after
// independent role/custody admission. This is a read-only continuity check;
// no starter inventory, body/lease creation, Lua, or profile update.
namespace oxrmp::remote_member_continuity {
namespace ct=checkpoint_transfer;
inline bool same_profile(const Profile& a,const Profile& b)noexcept{
    return a.game==b.game&&a.adapter==b.adapter&&a.manifest==b.manifest&&a.protocol==b.protocol;
}
inline bool matched_offer(const bootstrap::Offer& selected,const bootstrap::Offer& installed,
                          const dropin_local::Manifest& package,const personal::Binding& member){
    return checkpoint_transfer::offer_ok(selected)&&bootstrap::wire::codec::offer_ok(installed)&&
        installed.basis==bootstrap::Basis::live_after_save&&selected.base==installed.base&&selected.base==package.base&&
        selected.campaign==installed.campaign&&selected.campaign==package.campaign&&member.campaign()==package.campaign&&
        member.manifest()==package.target.manifest&&member.player()!=personal::Guid{}&&member.player()!=member.campaign()&&
        same_profile(selected.target,package.target)&&same_profile(installed.target,package.target);
}
inline bool actual_host_checkpoint(const ct::NativeRequest& request,const observer_control::Lease& lease,
    const guest_story::Scope& role,const ct::Digest& installed_content,bool explicit_consent)noexcept{
    try{
        if(!explicit_consent||!request.live()||!lease.alive()||!request.link_lifetime().same(lease.control_lifetime())||
           role.role!=guest_story::Role::managed_host_participant||!guest_story::valid(role)||
           !observer_action::same(role.member,request.member())||role.session!=lease.session()||role.peer!=lease.peer()||
           role.generation!=lease.world()||!role.lease_life.same(lease.body_lifetime())||
           !checkpoint_digest::valid(installed_content)||request.content_digest()!=installed_content)return false;
        const auto package=party_rollback::host_local_package();
        const auto proof=party_rollback::host_world_proof();
        const auto directory=party_rollback::host_package_directory();
        if(!package||!proof||!proof->data||directory.empty()||!matched_offer(request.offer(),lease.offer(),*package,request.member())||
           !(package->world==role.world)||!same_profile(package->target,role.profile)||
           !(proof->base==package->base)||proof->campaign!=package->campaign||
           !(proof->data->party.world==package->world)||proof->data->party.epoch!=package->base.epoch||
           proof->data->party.level!=package->base.level||!proof->data->party.valid()||
           !remote_checkpoint::cache_detail::private_directory(directory,true)||
           !remote_checkpoint::cache_detail::private_directory(directory.parent_path(),true))return false;
        // Exact durable owner-local credential, not an arbitrary claimed ID.
        const auto credential=remote_member_auth::load(remote_member_auth::Role::host,package->target,
            package->campaign,request.member().player(),explicit_consent);
        if(!credential||!credential->durable()||!observer_action::same(credential->binding(),request.member()))return false;
        const auto bytes=dropin_local::detail::load_image(directory,*package);
        if(!bytes||!checkpoint_transfer::verify_image(request.offer(),bytes->bytes,request.digest()))return false;
        // The real admitted native row must already belong to the immutable
        // common-save private member group. First gear admission remains the
        // separate actual native inventory owner; missing is never a fallback
        // to an empty or fresh member on this remote handoff path.
        const auto group=personal::Store(directory.parent_path()).load_checkpoint(package->target,package->campaign,
            {package->base.level,package->base.receipt,package->base.byte_count});
        if(group.status!=personal::Status::restored||group.members.empty()||
           group.members.size()>bootstrap::max_managed_guests)return false;
        std::set<personal::Guid> seen;unsigned count=0;
        for(const auto& row:group.members){
            if(row.key.campaign()!=package->campaign||row.key.manifest()!=package->target.manifest||
               row.key.player()==personal::Guid{}||row.key.player()==package->campaign||!seen.insert(row.key.player()).second)return false;
            if(observer_action::same(row.key,request.member()))++count;
        }
        const auto fresh=party_rollback::host_local_package();
        const auto fresh_proof=party_rollback::host_world_proof();
        return count==1&&request.live()&&lease.alive()&&guest_story::live(role)&&
            request.link_lifetime().same(lease.control_lifetime())&&fresh&&dropin_local::same(*fresh,*package)&&
            fresh_proof&&fresh_proof->data==proof->data&&party_rollback::host_package_directory()==directory;
    }catch(...){return false;}
}
}
#endif
