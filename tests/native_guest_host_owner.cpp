#include "native_guest_host_owner.hpp"
#include "native_guest_transport_gate.hpp"
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace ng=native_guest_host_owner;
namespace gt=native_guest_transport;
#define CHECK(x) do{if(!(x)){std::cerr<<"native host owner line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
namespace {
struct State {bool native_rows=true,detached=false,destroyed=false,released=false,release_ok=true;unsigned detach_calls{};};
struct Registry {
    State& s;
    bool has_prepared_native_state()const noexcept{return s.native_rows;}
    bool detach_lifecycle(){++s.detach_calls;s.native_rows=false;s.detached=true;return true;}
    ~Registry(){if(s.native_rows||!s.detached)std::abort();s.destroyed=true;}
};
struct Borrow {const void* endpoint;std::uint64_t epoch;gt::Fence::Ticket ticket;};
struct Fixture {
    State state;int endpoint{};gt::Fence transport;ng::Slot<Registry,Borrow> owner;bool anchor=true;unsigned callbacks{};
    bool release(const Borrow& borrow,const lifetime::Mark& mark){
        if(!state.detached||!state.destroyed||state.native_rows||!mark.alive()||!state.release_ok)return false;
        state.released=transport.release(borrow.ticket,mark,borrow.endpoint,borrow.epoch);return state.released;
    }
    bool close(){return owner.close(anchor,[&](const Borrow& b,const lifetime::Mark& mark){return release(b,mark);});}
    static bool reset(void* p,const void*,std::uint64_t){auto& f=*static_cast<Fixture*>(p);++f.callbacks;return f.close();}

};
}
int main(){
    ng::Freshness fresh;CHECK(!fresh.defer(100)&&!fresh.remember(101,100));
    CHECK(fresh.remember(100,100)&&fresh.same_sample(100)&&!fresh.same_sample(101)&&fresh.defer(149)&&fresh.defer(249)&&!fresh.defer(250));
    CHECK(fresh.remember(100,249)&&!fresh.defer(250)&&!fresh.remember(99,101));
    CHECK(fresh.remember(251,251)&&fresh.defer(251)&&!fresh.defer(250));fresh.clear();CHECK(!fresh.defer(251));
    // Registry is directly constructed in fixture below (no native refs in a
    // temporary). The same owner slot is used by actual optional host runtime.
    auto bind=[](Fixture& f){
        const auto mark=f.owner.begin();if(!mark.alive())return false;
        auto ticket=f.transport.attach(&f.endpoint,71,mark,&f,Fixture::reset);if(!ticket)return false;
        if(!f.owner.adopt(Borrow{&f.endpoint,71,*ticket}))return false;
        std::unique_ptr<Registry> registry(new Registry{f.state});return f.owner.install(registry);
    };
    Fixture normal;CHECK(normal.owner.idle()&&!normal.owner.needs_anchor()&&bind(normal)&&!normal.owner.idle()&&normal.owner.needs_anchor());
    const auto mark=normal.owner.mark();CHECK(mark.alive());
    CHECK(normal.owner.frame([&](Registry& r,const Borrow&){return r.has_prepared_native_state()&&!normal.close();})); // no delete during active frame
    bool foreign=false;std::thread t([&]{foreign=normal.close();});t.join();CHECK(!foreign&&normal.state.native_rows);
    CHECK(normal.transport.before_reset(&normal.endpoint,71)&&normal.callbacks==1&&normal.state.detached&&normal.state.destroyed&&normal.state.released);
    CHECK(normal.owner.idle()&&!mark.alive()&&normal.close());
    Fixture stale;CHECK(bind(stale));stale.anchor=false;
    CHECK(!stale.close()&&stale.state.native_rows&&stale.state.detach_calls==0); // do not touch stale native refs
    // An actual stock lifecycle gate already detached all native rows before
    // the stock ALife/server was destroyed. Empty Registry may be destroyed.
    stale.state.native_rows=false;CHECK(!stale.owner.needs_anchor());
    CHECK(stale.close()&&stale.state.detached&&stale.state.destroyed&&stale.state.released&&stale.owner.idle());
    Fixture failed;CHECK(bind(failed));failed.state.release_ok=false;
    CHECK(!failed.close()&&failed.state.detached&&failed.state.destroyed&&!failed.state.released&&failed.owner.mark().alive());
    failed.state.release_ok=true;CHECK(failed.close()&&failed.state.released&&failed.owner.idle());
    ng::Slot<Registry,Borrow> empty;auto empty_mark=empty.begin();CHECK(empty_mark.alive());
    CHECK(empty.close(false,[](const Borrow&,const lifetime::Mark&){return false;})&&empty.idle()&&!empty_mark.alive());
    std::cout<<"NATIVE_GUEST_HOST_OWNER_OK frame/teardown ordering, exact mark released after Registry, no stale refs or active-frame destruction\n";
}
