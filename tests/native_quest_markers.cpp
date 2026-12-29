#include "oxrmp/native_quest_markers.hpp"
#include "oxrmp/remote_native_markers.hpp"
#include "oxrmp/remote_member_auth.hpp"
#include <iostream>
using namespace oxrmp;
namespace qm=native_quest_markers;namespace nr=native_guest_role;
#define CHECK(x) do{if(!(x)){std::cerr<<"quest marker line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};
    nr::Frame ack{nr::Op::acknowledge,{token,16,5,11,7,{17,91,3,{5,17}}},20,{8,12}};
    CHECK(nr::valid(ack));
    JournalKey first{2,4,0},repeat{2,4,1},completed{3,5,0};
    JournalBook canonical{7,0,{{first,0,QuestPhase::active,true,"Task","Target"},
        {first,1,QuestPhase::active,true,"Goal",""},
        {repeat,0,QuestPhase::active,false,"Task",""},
        {completed,0,QuestPhase::completed,false,"Done",""}},5};
    const auto book=std::make_shared<const JournalBook>(canonical);
    qm::Source source{{{first,1,-1276,9123},{repeat,0,1,-200}},0};
    CHECK(qm::matches(canonical,source));
    auto bad=source;bad.rows.push_back({completed,0,0,0});CHECK(!qm::matches(canonical,bad));
    bad=source;bad.rows[1].key=first;bad.rows[1].objective=1;CHECK(!qm::valid(bad));
    bad=source;bad.rows[0].x_cm=100000001;CHECK(!qm::valid(bad));
    qm::Frame request{ack,qm::Op::subscribe,0,0,29,0,false,{}};
    CHECK(qm::valid(request));
    request.source=source;CHECK(!qm::valid(request));
    qm::Frame frame{ack,qm::Op::snapshot,1,canonical.revision,29,40,true,source};
    auto bytes=qm::wire::encode(frame);auto decoded=qm::wire::decode(bytes.data(),bytes.size());
    CHECK(decoded&&decoded->source==source&&decoded->revision==7&&decoded->age==40);
    CHECK(!qm::wire::decode(bytes.data(),bytes.size()-1));
    namespace rm=remote_native_markers;
    rm::Frame packet{bootstrap::Token{44,71,2,6},token,9,1,frame};packet.tag[0]=1;
    const auto signed_bytes=rm::wire::encode(packet);const auto signed_frame=rm::wire::decode(signed_bytes.data(),signed_bytes.size());
    CHECK(signed_frame&&signed_frame->marker.source==source&&signed_frame->checkpoint==packet.checkpoint&&signed_frame->request==9);
    CHECK(!rm::wire::decode(signed_bytes.data(),signed_bytes.size()-1));
    // The feature-lane prefix runs BEFORE member authentication on the
    // checkpoint socket. No real handshake op may be diverted as a marker.
    std::array<std::uint8_t,remote_member_auth::wire::frame_bytes> handshake{{'O','M',1,0}};
    for(const auto op:{remote_member_auth::Op::hello,remote_member_auth::Op::challenge,
                       remote_member_auth::Op::response,remote_member_auth::Op::finish}){
        handshake[3]=std::uint8_t(op);
        CHECK(!rm::wire::prefix(handshake.data(),handshake.size()));
    }
    CHECK(rm::wire::prefix(signed_bytes.data(),signed_bytes.size())&&signed_bytes[0]=='Q'&&signed_bytes[1]=='M');
    auto wrong_outer=packet;wrong_outer.native=wrong_outer.checkpoint;CHECK(!rm::valid(wrong_outer));
    wrong_outer=packet;++wrong_outer.serial;CHECK(!rm::valid(wrong_outer));
    wrong_outer=packet;wrong_outer.marker.op=qm::Op::subscribe;CHECK(!rm::valid(wrong_outer));
    wrong_outer=packet;wrong_outer.marker={ack,qm::Op::subscribe,0,0,29,0,false,{}};
    CHECK(rm::valid(wrong_outer)&&!rm::host_to_guest(wrong_outer));
    wrong_outer.serial=2;
    const auto retry_bytes=rm::wire::encode(wrong_outer);
    const auto retried=rm::wire::decode(retry_bytes.data(),retry_bytes.size());CHECK(retried&&retried->serial==2);
    // Each of the three guest streams has an independent base proof and
    // counter; another guest's canonical edition alone is insufficient.
    std::array<qm::Mirror,3> viewers;
    for(unsigned i=0;i<viewers.size();++i){
        auto owner=ack;owner.scope.identity.member[1]+=i;auto display=frame;display.ack=owner;
        CHECK(viewers[i].apply(owner,owner,display,book,1500));
        CHECK(viewers[i].fresh(owner,book,29,1501));
        auto foreign=owner;++foreign.scope.identity.member[0];
        CHECK(!viewers[i].fresh(foreign,book,29,1501));
        CHECK(!viewers[i].apply(owner,owner,display,book,1501));
    }
    CHECK(rm::host_to_guest(packet));

    qm::Mirror mirror;
    CHECK(mirror.apply(ack,ack,frame,book,1000));
    const auto view=mirror.fresh(ack,book,29,1100);
    CHECK(view&&qm::selected(view,book,canonical.rows[1])->x_cm==-1276);
    CHECK(qm::selected(view,book,canonical.rows[2])->x_cm==1);
    CHECK(!qm::selected(view,book,canonical.rows[0])); // do not invent root from another objective
    CHECK(!qm::selected(view,book,canonical.rows[3]));
    CHECK(!mirror.fresh(ack,book,30,1100)&&!mirror.fresh(ack,book,29,2560));
    auto next=canonical;++next.revision;const auto newer=std::make_shared<const JournalBook>(next);
    CHECK(!mirror.fresh(ack,newer,29,1100)&&!mirror.fresh(ack,{},29,1100));
    const auto republished=std::make_shared<const JournalBook>(canonical);
    CHECK(!mirror.fresh(ack,republished,29,1100)); // equal revision after withdrawal is not the same complete image
    auto wrong=ack;++wrong.solved.role;CHECK(!mirror.fresh(wrong,book,29,1100));
    CHECK(!mirror.apply(ack,ack,frame,book,1200)); // no replay freshness
    // Channel-zero grant can precede a historical read-only snapshot from
    // the previous actual ACK. Store it during the gap, never expose it
    // using the unacknowledged grant itself. Original receipt age persists.
    auto later_grant=ack;later_grant.op=nr::Op::grant;++later_grant.scope.actor_sequence;++later_grant.sequence;++later_grant.solved.step;
    ++frame.sequence;frame.age=100;CHECK(mirror.apply(ack,later_grant,frame,book,1200));
    CHECK(!mirror.fresh(later_grant,book,29,1201));
    auto later_ack=later_grant;later_ack.op=nr::Op::acknowledge;
    CHECK(mirror.fresh(later_ack,book,29,2699)&&!mirror.fresh(later_ack,book,29,2700));
    ++frame.sequence;CHECK(!mirror.apply(ack,later_grant,frame,book,1199));
    // An actual host withdrawal on that same historical ACK must survive
    // the gap as well; the subsequent actual ACK must not revive the map.
    frame.available=false;frame.revision=0;frame.age=0;frame.source={};
    CHECK(mirror.apply(ack,later_grant,frame,book,1300)&&!mirror.fresh(later_ack,book,29,1301));
    std::cout<<"NATIVE_QUEST_MARKERS_OK exact signed host coordinates, active objectives, duplicate/replay/role and edition/expiry fences\n";
}
