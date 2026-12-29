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
    namespace ip=auth::pairing;
    auth::Digest image{};image[0]=17;
    lifetime::Owner codec_link;
    ip::Frame request_fixture{};request_fixture.op=ip::Op::request;request_fixture.token=offer.token;
    request_fixture.guest_nonce[1]=7;request_fixture.guest_key[0]=20;
    auto oe=ip::wire::encode(request_fixture);
    CHECK(oe.size()==ip::wire::frame_bytes&&ip::wire::decode(oe.data(),oe.size()));
    oe[2]=1;CHECK(!ip::wire::decode(oe.data(),oe.size())); // existing entity-probe wire is not pairing
    oe[2]=2;oe.push_back(1);CHECK(!ip::wire::decode(oe.data(),oe.size()));
    request_fixture.member={7,8};CHECK(ip::wire::encode(request_fixture).empty());
#ifndef _WIN32
    // No weak portable fallback. Non-Windows cannot provision or complete.
    CHECK(!auth::enroll_host(profile,campaign,true));
    ip::Exchange unavailable(auth::Role::guest,scope,image,codec_link.mark(),100);
    CHECK(!unavailable.request(101)); // never use a weak/noncryptographic fallback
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
    // Real CNG ECDH + comparison + one-use encrypted key delivery,
    // independently of the earlier invitation method. No new grant or
    // persistent guest credential exists until the ordinary OM proof.
    const auto fresh_invite=auth::enroll_host(profile,campaign,true);CHECK(fresh_invite);
    Cleanup pairing_cleanup{profile,campaign,fresh_invite->member};
    const auto fresh_host=auth::load(auth::Role::host,profile,campaign,fresh_invite->member,true);CHECK(fresh_host);
    lifetime::Owner pair_host_link,pair_guest_link;
    ip::Exchange pair_host(auth::Role::host,scope,image,pair_host_link.mark(),1000);
    ip::Exchange pair_guest(auth::Role::guest,scope,image,pair_guest_link.mark(),1000);
    const auto requested=pair_guest.request(1001);CHECK(requested&&!pair_guest.request(1002));
    const auto challenged=pair_host.challenge(*requested,1003);CHECK(challenged&&!pair_host.challenge(*requested,1004));
    const auto ready=pair_guest.ready(*challenged,1004);CHECK(ready&&!pair_guest.ready(*challenged,1005));
    CHECK(pair_host.accept_ready(*ready,1005)&&!pair_host.accept_ready(*ready,1006));
    const auto fingerprint=pair_host.comparison(1006);
    CHECK(fingerprint.size()==16&&fingerprint==pair_guest.comparison(1006));
    CHECK(!pair_host.approve(fresh_host,false,1007)); // explicit approval is required
    const auto issued=pair_host.approve(fresh_host,true,1008);CHECK(issued&&!pair_host.approve(fresh_host,true,1009));
    const auto issued_bytes=ip::wire::encode(*issued);
    const auto wire_issue=ip::wire::decode(issued_bytes.data(),issued_bytes.size());CHECK(wire_issue);
    const auto paired_guest=pair_guest.accepted(*wire_issue,1010);
    CHECK(paired_guest&&!paired_guest->durable()&&paired_guest->binding().player()==fresh_invite->member);
    CHECK(!pair_guest.accepted(*wire_issue,1011)&&!auth::load(auth::Role::guest,profile,campaign,fresh_invite->member,true));
    CHECK(pair_host.comparison(1011).empty()&&pair_guest.comparison(1011).empty());
    auth::Host paired_sender(fresh_host,scope,pair_host_link.mark(),true,1020);
    auth::Guest paired_receiver(paired_guest,scope,pair_guest_link.mark(),true,1020);
    const auto ph=paired_receiver.hello(1021);CHECK(ph);
    const auto pc=paired_sender.challenge(*ph,1022);CHECK(pc);
    const auto pr=paired_receiver.answer(*pc,1023);CHECK(pr);
    const auto pf=paired_sender.confirm(*pr,1024);CHECK(pf&&paired_receiver.finish(*pf,1025));
    const auto* pg=paired_receiver.grant(scope,pair_guest_link.mark());CHECK(pg&&!auth::guest_persisted_current(paired_guest,*pg));
    CHECK(auth::persist_guest(paired_guest,*pg,true)&&auth::guest_persisted_current(paired_guest,*pg));
    // A changed checkpoint image cannot validate an otherwise valid ready
    // message. Another transcript cannot replay an old issuance either.
    auto changed_image=image;changed_image[0]^=1;lifetime::Owner h2,g2;
    ip::Exchange wrong_host(auth::Role::host,scope,changed_image,h2.mark(),2000);
    ip::Exchange wrong_guest(auth::Role::guest,scope,image,g2.mark(),2000);
    const auto xr=wrong_guest.request(2001);CHECK(xr);
    const auto xc=wrong_host.challenge(*xr,2002);CHECK(xc);
    const auto xd=wrong_guest.ready(*xc,2003);CHECK(xd);
    CHECK(!wrong_host.accept_ready(*xd,2004)&&!wrong_host.approve(fresh_host,true,2005));
    CHECK(!wrong_guest.accepted(*wire_issue,2005));
    // Authentication tag corruption cannot install a credential; wrong
    // transcript and expired/retired link are denied before key release.
    lifetime::Owner h3,g3;
    ip::Exchange badtag_host(auth::Role::host,scope,image,h3.mark(),3000);
    ip::Exchange badtag_guest(auth::Role::guest,scope,image,g3.mark(),3000);
    const auto tr=badtag_guest.request(3001);CHECK(tr);
    const auto tc=badtag_host.challenge(*tr,3002);CHECK(tc);
    const auto td=badtag_guest.ready(*tc,3003);CHECK(td&&badtag_host.accept_ready(*td,3004));
    auto damaged=badtag_host.approve(fresh_host,true,3005);CHECK(damaged);
    damaged->tag[0]^=1;CHECK(!badtag_guest.accepted(*damaged,3006));
    lifetime::Owner h4,g4;
    ip::Exchange expired(auth::Role::guest,scope,image,g4.mark(),4000);
    CHECK(!expired.request(4000+ip::window_ms));
    ip::Exchange retired(auth::Role::host,scope,image,h4.mark(),4000);h4.retire();
    CHECK(!retired.challenge(*requested,4001));
#endif
}
