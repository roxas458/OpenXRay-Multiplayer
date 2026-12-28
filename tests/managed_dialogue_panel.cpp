#include "managed_dialogue_panel.hpp"
#include <iostream>
using namespace oxrmp;namespace nd=native_guest_dialogue;
#define CHECK(x) do{if(!(x)){std::cerr<<"OV7 panel "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const dialogue_input::Frame frame{100,800,600,1000};
    lifetime::Owner scene,actor,game,socket;
    native_guest_role::LocalSource owner{scene.mark(),actor.mark(),game.mark(),socket.mark()};
    const native_guest_role::Frame role{native_guest_role::Op::grant,{{1,2,3,4},5,7,9,10,{11,12,13,{14,15}}},16,{17,18}};
    managed_dialogue_panel::Panel p;nd::Outcome idle{nd::Status::idle,{},{},{},{},{}};
    p.key(0,true,frame);CHECK(!p.take());p.key(0,false,frame);
    p.update(owner,role,idle,{},1);p.key(0,true,frame);auto r=p.take();CHECK(r&&r->verb==nd::Verb::begin&&!r->token);
    CHECK(!p.take());p.key(0,true,frame);CHECK(!p.take());p.key(0,false,frame);
    nd::Outcome offer{nd::Status::offered,{10,11,12,"Guide"},77,{"Yes","No"},{},{}};
    p.update(owner,role,offer,{},2);p.painted(77,1,frame);p.key(2,true,frame);CHECK(!p.take());p.key(2,false,frame);p.painted(77,2,frame);p.key(2,true,frame);r=p.take();CHECK(r&&r->verb==nd::Verb::choose&&r->token==77&&r->row==1);
    p.key(2,false,frame);
    // A compact viewport can expose only two of eight real offered rows.
    // Local scrolling reaches a later original answer without renumbering
    // it, and an old page is revoked until actually painted again.
    {
        managed_dialogue_panel::Panel tiny;
        auto many=offer;many.token=88;many.options={"One","Two","Three","Four","Five","Six","Seven","Eight"};
        tiny.update(owner,role,many,{},2);tiny.painted(88,2,frame);
        tiny.key(3,true,frame);CHECK(!tiny.take());tiny.key(3,false,frame);
        constexpr auto next=managed_dialogue_panel::Panel::next_page_key,prior=managed_dialogue_panel::Panel::previous_page_key;
        tiny.key(next,true,frame);CHECK(tiny.first(2)==1&&!tiny.take());
        tiny.key(2,true,frame);CHECK(!tiny.take());tiny.key(2,false,frame);
        tiny.key(next,true,frame);CHECK(tiny.first(2)==1&&!tiny.take());tiny.key(next,false,frame);
        tiny.painted(88,2,frame,tiny.first(2));
        tiny.key(1,true,frame);CHECK(!tiny.take());tiny.key(1,false,frame);
        tiny.key(3,true,frame);auto choice=tiny.take();CHECK(choice&&choice->row==2&&choice->token==88);tiny.key(3,false,frame);
        for(std::size_t i=2;i<=6;++i){
            tiny.key(next,true,frame);CHECK(tiny.first(2)==i&&!tiny.take());tiny.key(next,false,frame);
            tiny.painted(88,2,frame,tiny.first(2));
        }
        tiny.key(8,true,frame);choice=tiny.take();CHECK(choice&&choice->row==7);tiny.key(8,false,frame);
        tiny.key(prior,true,{101,1024,600,1010});CHECK(tiny.first(2)==6&&!tiny.take());tiny.key(prior,false,frame);
        tiny.key(prior,true,frame);CHECK(tiny.first(2)==5&&!tiny.take());tiny.key(prior,false,frame);
        tiny.painted(88,2,frame,7); // invalid witness past the end
        tiny.key(8,true,frame);CHECK(!tiny.take());tiny.key(8,false,frame);
        CHECK(tiny.first(8)==0);tiny.painted(88,8,frame,tiny.first(8));
        tiny.key(8,true,frame);choice=tiny.take();CHECK(choice&&choice->row==7);tiny.key(8,false,frame);
        ++many.token;tiny.update(owner,role,many,{},3);CHECK(tiny.first(2)==0);
        tiny.key(8,true,frame);CHECK(!tiny.take());tiny.key(8,false,frame);
    }
    // Independent full opening scroll changes the local text window only;
    // a prior painted option cannot be replayed between the new text and
    // the new complete HUD receipt. Both windows retain their own anchor.
    {
        managed_dialogue_panel::Panel intro;
        auto opening=offer;opening.token=90;opening.options={"One","Two","Three","Four"};opening.npc_reply=std::string(382,'x');
        CHECK(nd::valid(opening));intro.update(owner,role,opening,{},2);CHECK(intro.opening());
        intro.painted(90,2,frame,0,0,2,10);
        constexpr auto text_next=managed_dialogue_panel::Panel::next_opening_key;
        constexpr auto text_prev=managed_dialogue_panel::Panel::previous_opening_key;
        constexpr auto reply_next=managed_dialogue_panel::Panel::next_page_key;
        intro.key(text_next,true,frame);CHECK(intro.opening_first(10,2)==1&&intro.first(2)==0&&!intro.take()); // intro text scroll cannot send a reply
        intro.key(1,true,frame);CHECK(!intro.take());intro.key(1,false,frame);intro.key(text_next,false,frame);
        intro.painted(90,2,frame,0,1,2,10);
        intro.key(reply_next,true,frame);CHECK(intro.first(2)==1&&intro.opening_first(10,2)==1&&!intro.take());intro.key(reply_next,false,frame);
        intro.painted(90,2,frame,1,1,2,10);
        intro.key(1,true,frame);CHECK(!intro.take());intro.key(1,false,frame);
        intro.key(3,true,frame);auto choice=intro.take();CHECK(choice&&choice->row==2);intro.key(3,false,frame);
        for(std::size_t i=2;i<=8;++i){
            intro.key(text_next,true,frame);CHECK(intro.opening_first(10,2)==i&&!intro.take());intro.key(text_next,false,frame);
            intro.painted(90,2,frame,1,intro.opening_first(10,2),2,10);
        }
        intro.key(text_prev,true,{101,1024,600,1010});CHECK(intro.opening_first(10,2)==8&&!intro.take());intro.key(text_prev,false,frame);
        intro.key(text_prev,true,frame);CHECK(intro.opening_first(10,2)==7&&!intro.take());intro.key(text_prev,false,frame);
        intro.painted(90,2,frame,1,9,2,10);intro.key(2,true,frame);CHECK(!intro.take());intro.key(2,false,frame);
        ++opening.token;intro.update(owner,role,opening,{},3);CHECK(intro.opening_first(10,2)==0&&intro.first(2)==0);
    }
    p.painted(77,2,frame);p.key(2,true,{101,1024,600,1010});CHECK(!p.take()); // resized frame
    p.key(2,false,frame);p.key(2,true,{102,800,600,1010});CHECK(!p.take()); // skipped frame
    p.key(2,false,frame);p.key(2,true,{101,800,600,1510});CHECK(!p.take()); // time expired
    p.key(2,false,frame);p.key(2,true,frame);CHECK(p.take());
    p.update(owner,role,{}, {},3);p.update(owner,role,offer,{},4);p.painted(77,2,frame);p.key(2,true,frame);CHECK(!p.take()); // retained physical press
    p.key(2,false,frame);p.key(1,true,frame);offer.token=78;p.update(owner,role,offer,{},3);CHECK(!p.take());
    p.key(1,false,frame);p.key(9,true,frame);r=p.take();CHECK(r&&r->verb==nd::Verb::cancel&&r->token==78);
    p.key(9,false,frame);p.update(owner,role,{}, {},4);CHECK(!p.active()&&!p.ready());p.key(0,true,frame);CHECK(!p.take());
    p.key(0,false,frame);
    // Closed and ordinary denied/stale results can start a genuine new
    // dialogue. Uncertain native recovery cannot be treated as ordinary
    // closed; keep its message but never queue another effect.
    for(auto status:{nd::Status::closed,nd::Status::denied,nd::Status::stale,nd::Status::cancelled}){
        auto value=idle;value.status=status;
        if(status==nd::Status::closed){value.contact=offer.contact;value.selected="Yes";}
        p.update(owner,role,value,{},5);p.key(0,true,frame);r=p.take();CHECK(r&&r->verb==nd::Verb::begin);p.key(0,false,frame);
    }
    auto recovery=idle;recovery.status=nd::Status::recovery;
    p.update(owner,role,recovery,{},6);p.key(0,true,frame);CHECK(p.ready()&&!p.active()&&!p.take());p.key(0,false,frame);
    p.key(0,true,frame);CHECK(!p.take());p.key(0,false,frame);
    p.update(owner,role,idle,{},7);p.key(0,true,frame);CHECK(p.take());
    p.key(0,false,frame);
    auto ack=role;ack.op=native_guest_role::Op::acknowledge;
    nd::Event event{ack,7,ack.scope.token.peer,offer.contact,"Yes","Thank you",true};
    CHECK(nd::valid(event));
    p.update(owner,role,{}, {event},10);
    CHECK(!p.ready()&&p.has_speech()&&p.lines().size()==1);
    p.key(0,true,frame);CHECK(!p.take());p.key(0,false,frame);
    p.update(owner,role,{}, {event},20);CHECK(p.lines().size()==1);  // replay did not refresh speech
    p.update(owner,role,idle,{},9510);CHECK(p.ready()&&!p.has_speech());
    event.sequence=8;p.update(owner,role,{}, {event},9511);CHECK(p.has_speech());
    lifetime::Owner next_actor;
    native_guest_role::LocalSource replacement{scene.mark(),next_actor.mark(),game.mark(),socket.mark()};
    auto next_role=role;++next_role.scope.identity.birth;++next_role.solved.role;
    p.update(replacement,next_role,{}, {event},9512);CHECK(!p.has_speech()&&!p.ready());
    event.ack=next_role;event.ack.op=native_guest_role::Op::acknowledge;
    p.update(replacement,next_role,{}, {event},9513);CHECK(p.has_speech());
    next_actor.retire();CHECK(!p.has_speech()&&!p.ready()); // no stale owner draw
    std::cout<<"OV7 panel gate: exact visible token, explicit key edge, no pending fallthrough\n";
}
