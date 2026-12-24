#include "native_guest_transport_gate.hpp"
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace gt=native_guest_transport;
#define CHECK(x) do{if(!(x)){std::cerr<<"transport gate line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
namespace {
struct Fixture {
    gt::Fence fence;int endpoint{},foreign{};constexpr static std::uint64_t epoch=77;
    lifetime::Owner owner;std::optional<gt::Fence::Ticket> ticket;
    bool engine_registry=true,closed=false,partial=false,refuse=false,correct=true;unsigned calls{};
    static bool retire(void* p,const void* endpoint,std::uint64_t epoch){
        auto& f=*static_cast<Fixture*>(p);++f.calls;
        f.correct&=endpoint==&f.endpoint&&epoch==Fixture::epoch&&f.engine_registry&&f.owner.mark().alive()&&
            !f.fence.before_reset(endpoint,epoch)&&!f.fence.current(*f.ticket,f.owner.mark(),endpoint,epoch)&&
            !f.fence.attach(endpoint,epoch,f.owner.mark(),&f,&retire);
        if(f.refuse)return false;
        if(f.partial)return true;
        f.engine_registry=false; // actual native owner/rows would be retired before release
        f.closed=f.fence.release(*f.ticket,f.owner.mark(),endpoint,epoch);return f.correct&&f.closed;
    }
    bool open(){ticket=fence.attach(&endpoint,epoch,owner.mark(),this,&retire);return bool(ticket);}
};
}
int main(){
    gt::Fence idle;int endpoint{};CHECK(idle.idle()&&idle.before_reset(nullptr,0)&&idle.before_reset(&endpoint,1));
    Fixture f;CHECK(f.open()&&!f.fence.idle()&&f.fence.current(*f.ticket,f.owner.mark(),&f.endpoint,f.epoch));
    CHECK(!f.fence.current(*f.ticket,f.owner.mark(),&f.foreign,f.epoch)&&!f.fence.current(*f.ticket,f.owner.mark(),&f.endpoint,f.epoch+1));
    CHECK(!f.fence.attach(&f.endpoint,f.epoch,f.owner.mark(),&f,&Fixture::retire));
    CHECK(!f.fence.before_reset(&f.foreign,f.epoch)&&!f.fence.before_reset(&f.endpoint,f.epoch+1)&&f.calls==0&&f.engine_registry);
    bool worker_allowed=true;std::thread thread([&]{worker_allowed=f.fence.before_reset(&f.endpoint,f.epoch);});thread.join();
    CHECK(!worker_allowed&&f.calls==0&&f.engine_registry);
    CHECK(f.fence.before_reset(&f.endpoint,f.epoch)&&f.calls==1&&f.correct&&f.closed&&!f.engine_registry&&f.fence.idle());
    CHECK(f.fence.before_reset(&f.endpoint,f.epoch)&&f.calls==1&&!f.fence.current(*f.ticket,f.owner.mark(),&f.endpoint,f.epoch));
    Fixture partial;CHECK(partial.open());partial.partial=true;
    CHECK(!partial.fence.before_reset(&partial.endpoint,partial.epoch)&&partial.calls==1&&partial.engine_registry);
    CHECK(!partial.fence.before_reset(&partial.endpoint,partial.epoch)&&partial.calls==1&&!partial.fence.idle());
    partial.engine_registry=false;CHECK(partial.fence.release(*partial.ticket,partial.owner.mark(),&partial.endpoint,partial.epoch)&&partial.fence.idle());
    CHECK(partial.fence.before_reset(&partial.endpoint,partial.epoch)); // explicit exact cleanup, not automatic retry
    Fixture expired;CHECK(expired.open());expired.owner.retire();
    CHECK(!expired.fence.before_reset(&expired.endpoint,expired.epoch)&&expired.calls==0&&expired.engine_registry);
    Fixture refused;CHECK(refused.open());refused.refuse=true;
    CHECK(!refused.fence.before_reset(&refused.endpoint,refused.epoch)&&refused.calls==1&&refused.engine_registry);
    CHECK(!refused.fence.before_reset(&refused.endpoint,refused.epoch)&&refused.calls==1);
    Fixture one,two;CHECK(one.open()&&two.open());
    CHECK(!two.fence.release(*one.ticket,two.owner.mark(),&two.endpoint,two.epoch));
    CHECK(one.fence.before_reset(&one.endpoint,one.epoch)&&two.fence.before_reset(&two.endpoint,two.epoch));
    Fixture direct;CHECK(direct.open());auto old=*direct.ticket;direct.engine_registry=false;
    CHECK(direct.fence.release(old,direct.owner.mark(),&direct.endpoint,direct.epoch)&&direct.fence.idle());
    CHECK(direct.fence.before_reset(&direct.endpoint,direct.epoch)&&direct.calls==0);
    // Same physical address + epoch after a new local borrow cannot consume old ticket.
    direct.engine_registry=true;CHECK(direct.open());
    CHECK(!direct.fence.release(old,direct.owner.mark(),&direct.endpoint,direct.epoch));
    CHECK(direct.fence.before_reset(&direct.endpoint,direct.epoch)&&direct.calls==1);
    std::cout<<"NATIVE_GUEST_TRANSPORT_GATE_OK exact endpoint/epoch/owner, synchronous retirement and explicit release before reset\n";
}
