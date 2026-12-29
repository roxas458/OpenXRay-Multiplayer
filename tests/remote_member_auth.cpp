#include "oxrmp/remote_member_auth.hpp"
#include <iostream>
using namespace oxrmp;
namespace auth=remote_member_auth;
#define CHECK(x) do{if(!(x)){std::cerr<<"remote member auth line "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"auth-fixture"),wire_version};
    const personal::Guid campaign{348731,813273};
    const auto level=campaign_level_id(profile.adapter);
    bootstrap::Offer offer{{1,2,3,4},profile,{2,level,9876,4096,1},0,0,9876,campaign,bootstrap::Basis::checkpoint_bound};
    auth::Scope scope{offer,{}};scope.content[0]=42;CHECK(auth::valid(scope));
    CHECK(!auth::enroll_host(profile,campaign,false));
    CHECK(!auth::load(auth::Role::host,profile,campaign,{1,2},false));
    auth::Frame test{auth::Op::hello,offer.token,{1,2}};test.guest_nonce[1]=1;
    auto packed=auth::wire::encode(test);CHECK(packed.size()==auth::wire::frame_bytes&&auth::wire::decode(packed.data(),packed.size()));
    packed.push_back(1);CHECK(!auth::wire::decode(packed.data(),packed.size()));packed.pop_back();
    auto invalid=test;invalid.host_nonce[1]=1;CHECK(auth::wire::encode(invalid).empty());
#ifndef _WIN32
    // No weak portable fallback. Non-Windows cannot provision or complete.
    CHECK(!auth::enroll_host(profile,campaign,true));
    return 0;
#else
    // Only a developer's explicitly run Windows fixture touches the current
    // user's vault. A fresh cryptographically random member and scoped
    // record cleanup ensure no existing user credential is overwritten.
    auto invite=auth::enroll_host(profile,campaign,true);CHECK(invite);
    struct Cleanup{
        const Profile& profile;personal::Guid campaign,member;
        ~Cleanup(){(void)auth::revoke(auth::Role::host,profile,campaign,member,true);(void)auth::revoke(auth::Role::guest,profile,campaign,member,true);}
    } cleanup{profile,campaign,invite->member};
    auto host=auth::load(auth::Role::host,profile,campaign,invite->member,true);CHECK(host&&host->durable());
    const auto recognized_members=auth::members(auth::Role::host,profile,campaign,true);
    CHECK(recognized_members&&std::find(recognized_members->begin(),recognized_members->end(),invite->member)!=recognized_members->end());
    CHECK(!auth::members(auth::Role::host,profile,campaign,false));
    const personal::Guid other_campaign{campaign[0]+1,campaign[1]};
    CHECK(!auth::recover_host_invitation(profile,other_campaign,invite->member,true));
    const auto returning_invite=auth::recover_host_invitation(profile,campaign,invite->member,true);
    CHECK(returning_invite&&returning_invite->member==invite->member);
    CHECK(!auth::recover_host_invitation(profile,campaign,invite->member,false));

    CHECK(!auth::export_invitation(*invite,false));auto code=auth::export_invitation(*invite,true);CHECK(code&&code->size()==96);
    auto guest=auth::import_invitation(profile,campaign,*code,true);
    for(auto& c:*code)c=0;code.reset();
    CHECK(guest&&!guest->durable()&&!auth::load(auth::Role::guest,profile,campaign,invite->member,true));
    lifetime::Owner host_link,guest_link,wrong_link;
    auth::Host sender(host,scope,host_link.mark(),true,100);
    auth::Guest receiver(guest,scope,guest_link.mark(),true,100);
    auto hello=receiver.hello(101);CHECK(hello&&!receiver.hello(102));
    auto challenge=sender.challenge(*hello,102);CHECK(challenge&&!sender.challenge(*hello,103));
    auto response=receiver.answer(*challenge,103);CHECK(response);
    auto confirmed=sender.confirm(*response,104);CHECK(confirmed);
    CHECK(!sender.confirm(*response,105)); // replayed challenge response is consumed
    CHECK(!receiver.grant(scope,guest_link.mark())&&receiver.finish(*confirmed,105)&&!receiver.finish(*confirmed,106));
    const auto* sending=sender.grant(scope,host_link.mark());const auto* receiving=receiver.grant(scope,guest_link.mark());
    CHECK(sending&&receiving&&sending->binding().player()==invite->member&&receiving->binding().player()==invite->member);
    auto wrong_digest=scope;wrong_digest.content[0]^=1;CHECK(!sender.grant(wrong_digest,host_link.mark()));
    CHECK(!sender.grant(scope,wrong_link.mark()));
    const Bytes data{1,2,3,4};
    const auto tag=sending->sign(auth::Direction::host_to_guest,1,data.data(),data.size());
    CHECK(tag&&receiving->verify(auth::Direction::host_to_guest,1,data.data(),data.size(),*tag));
    CHECK(!receiving->verify(auth::Direction::host_to_guest,2,data.data(),data.size(),*tag));
    CHECK(!receiving->verify(auth::Direction::guest_to_host,1,data.data(),data.size(),*tag));
    CHECK(!receiving->sign(auth::Direction::host_to_guest,1,data.data(),data.size()));
    auto tampered=data;tampered[0]^=1;
    CHECK(!receiving->verify(auth::Direction::host_to_guest,1,tampered.data(),tampered.size(),*tag));
    const auto replayed=*response;
    lifetime::Owner replacement;
    auth::Host newer(host,scope,replacement.mark(),true,200);auto new_challenge=newer.challenge(*hello,201);CHECK(new_challenge);
    CHECK(!newer.confirm(replayed,202)&&!newer.grant(scope,replacement.mark()));
    CHECK(!auth::guest_persisted_current(guest,*receiving));
    CHECK(!auth::persist_guest(guest,*receiving,false)&&auth::persist_guest(guest,*receiving,true));
    CHECK(auth::guest_persisted_current(guest,*receiving));
    const auto saved_guest=auth::load(auth::Role::guest,profile,campaign,invite->member,true);
    CHECK(saved_guest&&!auth::guest_persisted_current(saved_guest,*receiving)&&!auth::guest_persisted_current(host,*receiving));
    // The local readback is not a permanent approval bit. Removing the
    // exact key before the first real native ACK closes this check.
    CHECK(auth::revoke(auth::Role::guest,profile,campaign,invite->member,true));
    CHECK(!auth::guest_persisted_current(guest,*receiving));
    host_link.retire();CHECK(!sender.grant(scope,host_link.mark()));
    guest_link.retire();CHECK(!receiver.grant(scope,guest_link.mark()));
    CHECK(!auth::guest_persisted_current(guest,*receiving));
    CHECK(!receiving->verify(auth::Direction::host_to_guest,1,data.data(),data.size(),*tag));
#endif
}
