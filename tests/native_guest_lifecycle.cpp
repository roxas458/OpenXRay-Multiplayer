#include "native_guest_lifecycle.hpp"
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace ng=native_guest_lifecycle;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
// Controlled portable fixture emulates the single engine-module definition.
namespace oxrmp::native_guest_lifecycle {Gate& fixture_engine_gate(){static Gate g;return g;}}
#endif
#define CHECK(x) do{if(!(x)){std::cerr<<"guest lifecycle line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
namespace {
struct OwnerFixture {
    ng::Gate owned;ng::Gate& gate;
    OwnerFixture():gate(owned){}
    explicit OwnerFixture(ng::Gate& external):gate(external){}
    int server{},base{},level{},host{},story{},client{},entity{},other{};
    lifetime::Owner owner,client_life,row_life;
    std::optional<ng::Gate::CandidateTicket> candidate;
    std::optional<ng::Gate::RowTicket> row;
    bool native_client=false,native_row=false,refuse=false,partial=false,order=true;
    unsigned calls=0;
    ng::Boundary received{};
    ng::Scope scope(){return {&server,&base,&level,&host,&story,0};}
    static bool retire_all(void* p,ng::Boundary event){
        auto& self=*static_cast<OwnerFixture*>(p);++self.calls;self.received=event;
        if(self.refuse)return false;
        // Reentrant stock boundary and new admission cannot proceed during a close.
        self.order&=self.gate.attached(self.owner.mark())&&!self.gate.accepting(self.owner.mark())&&
            !self.gate.before(ng::Target::server(&self.server),event)&&
            !self.gate.track_candidate(self.owner.mark(),&self.other,self.client_life.mark());
        if(self.row){
            self.order&=self.native_row&&self.native_client&&self.client_life.mark().alive()&&
                self.gate.exclude_connect(&self.server,7,&self.entity)&&self.gate.staged_client(&self.server,&self.client)&&self.gate.has_staged_clients(&self.server)&&!self.gate.has_staged_clients(&self.other);
            self.row_life.retire(); // revoke exact body evidence first
            self.native_row=false; // actual registry unlink/free ID precedes untrack
            self.order&=self.gate.untrack_row(self.owner.mark(),*self.row);
            self.row.reset();
        }
        if(self.partial)return true; // one forgotten native client must keep the stock boundary fenced
        if(self.candidate){
            self.order&=!self.native_row&&self.native_client&&self.client_life.mark().alive();
            self.native_client=false; // unlink from actual native client container before lifetime expires
            self.order&=self.gate.untrack_candidate(self.owner.mark(),*self.candidate);
            self.client_life.retire();self.candidate.reset();
        }
        return self.order;
    }
    bool install(){return gate.install(scope(),owner.mark(),this,&retire_all);}
    bool stage(bool with_row=true){
        candidate=gate.track_candidate(owner.mark(),&client,client_life.mark());if(!candidate)return false;
        native_client=true; // simulated stock native owner insertion only after tracked
        if(with_row){row=gate.track_row(owner.mark(),*candidate,7,&entity,row_life.mark());if(!row)return false;native_row=true;}
        return true;
    }
};
}
int main(){
    const ng::Boundary events[]={ng::Boundary::quickload,ng::Boundary::level_stop,ng::Boundary::level_remove,
        ng::Boundary::level_destroy,ng::Boundary::server_clear,ng::Boundary::server_disconnect,ng::Boundary::server_destroy,
        ng::Boundary::client_disconnect,ng::Boundary::client_destroy,ng::Boundary::alife_unload,ng::Boundary::alife_restart,
        ng::Boundary::id_reset,ng::Boundary::save,ng::Boundary::travel,ng::Boundary::native_load};
    ng::Gate inactive;int foreign{};
    for(auto event:events)CHECK(inactive.before(ng::Target::server(&foreign),event));
    CHECK(!inactive.exclude_connect(&foreign,7,&foreign)&&!inactive.staged_client(&foreign,&foreign)&&!inactive.has_staged_clients(&foreign));
    for(auto event:events){
        OwnerFixture f;CHECK(f.install()&&f.stage());
        CHECK(f.gate.exclude_connect(&f.server,7,&f.entity)&&!f.gate.exclude_connect(&f.server,0,&f.story)&&
            !f.gate.exclude_connect(&f.server,7,&f.other)&&!f.gate.exclude_connect(&f.other,7,&f.entity)&&
            !f.gate.exclude_connect(&f.server,8,&f.entity));
        CHECK(f.gate.staged_client(&f.server,&f.client)&&!f.gate.staged_client(&f.server,&f.host));
        // A different server does not trigger cleanup; every exact owner boundary does.
        CHECK(f.gate.before(ng::Target::server(&f.other),event)&&f.calls==0&&f.native_row);
        const auto target=event==ng::Boundary::save||event==ng::Boundary::travel||event==ng::Boundary::alife_unload||event==ng::Boundary::native_load?
            ng::Target::server_base(&f.base):event==ng::Boundary::quickload||event==ng::Boundary::level_stop||event==ng::Boundary::level_remove||
            event==ng::Boundary::level_destroy?ng::Target::level(&f.level):ng::Target::server(&f.server);
        CHECK(f.gate.before(target,event)&&f.calls==1&&f.received==event&&f.order&&!f.native_row&&!f.native_client);
        CHECK(!f.gate.staged_client(&f.server,&f.client)&&!f.gate.exclude_connect(&f.server,7,&f.entity));
        CHECK(f.gate.before(target,event)&&f.calls==1); // later stock sweep is now safe and inert
    }
    {
        OwnerFixture f;CHECK(f.install()&&f.stage());
        int item{},other{};lifetime::Owner birth,other_birth;
        auto& gate=f.gate;
        const auto child=gate.track_child(f.owner.mark(),*f.row,19,&item,birth.mark());
        CHECK(child&&gate.exclude_connect(&f.server,19,&item));
        CHECK(!gate.track_child(f.owner.mark(),*f.row,19,&other,other_birth.mark()));
        CHECK(!gate.track_child(f.owner.mark(),*f.row,20,&item,other_birth.mark()));
        CHECK(!gate.track_child(f.owner.mark(),*f.row,20,&other,birth.mark()));
        CHECK(!gate.track_child(f.owner.mark(),*f.row,7,&other,other_birth.mark()));
        CHECK(!gate.track_child(f.owner.mark(),*f.row,20,&other,f.client_life.mark()));
        CHECK(!gate.untrack_row(f.owner.mark(),*f.row)&&!gate.untrack_candidate(f.owner.mark(),*f.candidate));
        birth.retire();CHECK(gate.exclude_connect(&f.server,19,&item));
        CHECK(gate.untrack_child(f.owner.mark(),*child)&&!gate.untrack_child(f.owner.mark(),*child));
        const auto replacement=gate.track_child(f.owner.mark(),*f.row,19,&other,other_birth.mark());
        CHECK(replacement&&!gate.untrack_child(f.owner.mark(),*child)&&gate.untrack_child(f.owner.mark(),*replacement));
        CHECK(!gate.exclude_connect(&f.server,19,&other)&&gate.before(ng::Target::server(&f.server),ng::Boundary::save));
    }
    OwnerFixture empty_attached;CHECK(empty_attached.install()&&empty_attached.gate.attached(empty_attached.owner.mark()));
    CHECK(empty_attached.gate.before(ng::Target::level(&empty_attached.level),ng::Boundary::save)&&empty_attached.calls==0);
    {
        OwnerFixture f;CHECK(f.install()&&f.stage());
        auto& gate=f.gate;int second_client{},second_actor{},item{};lifetime::Owner cl,actor,birth,foreign;
        auto c=gate.track_candidate(f.owner.mark(),&second_client,cl.mark());CHECK(c);
        auto r=gate.track_row(f.owner.mark(),*c,8,&second_actor,actor.mark());CHECK(r);
        auto t=gate.track_child(f.owner.mark(),*f.row,19,&item,birth.mark());CHECK(t);
        const ng::Gate::ChildOwner a{*f.row,7,&f.entity,&f.client},b{*r,8,&second_actor,&second_client};
        auto wrong=b;wrong.client=&f.client;
        CHECK(!gate.move_child(f.owner.mark(),a,wrong,*t,19,&item,birth.mark()));
        CHECK(!gate.move_child(f.owner.mark(),a,b,*t,19,&item,foreign.mark()));
        bool rejected=false;std::thread other([&]{rejected=!gate.move_child(f.owner.mark(),a,b,*t,19,&item,birth.mark());});other.join();CHECK(rejected);
        std::array<int,64> filled{};std::array<lifetime::Owner,64> births;
        std::array<std::optional<ng::Gate::ChildTicket>,64> tickets;
        for(std::size_t n=0;n<filled.size();++n){tickets[n]=gate.track_child(f.owner.mark(),*r,100+n,&filled[n],births[n].mark());CHECK(tickets[n]);}
        CHECK(!gate.move_child(f.owner.mark(),a,b,*t,19,&item,birth.mark()));
        for(const auto& held:tickets)CHECK(gate.untrack_child(f.owner.mark(),*held));
        CHECK(gate.exclude_connect(&f.server,19,&item));
        auto moved=gate.move_child(f.owner.mark(),a,b,*t,19,&item,birth.mark());CHECK(moved&&!moved->same(*t));
        CHECK(gate.exclude_connect(&f.server,19,&item)&&!gate.untrack_child(f.owner.mark(),*t)&&!gate.untrack_row(f.owner.mark(),*r));
        CHECK(!gate.move_child(f.owner.mark(),b,a,*t,19,&item,birth.mark()));
        auto back=gate.move_child(f.owner.mark(),b,a,*moved,19,&item,birth.mark());CHECK(back&&!back->same(*moved)&&!back->same(*t));
        CHECK(!gate.untrack_child(f.owner.mark(),*moved)&&!gate.untrack_row(f.owner.mark(),*f.row));
        CHECK(gate.untrack_child(f.owner.mark(),*back)&&gate.untrack_row(f.owner.mark(),*r)&&gate.untrack_candidate(f.owner.mark(),*c));
        CHECK(gate.before(ng::Target::server(&f.server),ng::Boundary::server_clear)&&f.order);
    }
    CHECK(!empty_attached.gate.attached(empty_attached.owner.mark())&&!empty_attached.gate.track_candidate(empty_attached.owner.mark(),&empty_attached.client,empty_attached.client_life.mark()));
    OwnerFixture candidate_only;CHECK(candidate_only.install()&&candidate_only.stage(false));
    CHECK(candidate_only.gate.staged_client(&candidate_only.server,&candidate_only.client)&&candidate_only.gate.has_staged_clients(&candidate_only.server));
    CHECK(candidate_only.gate.before(ng::Target::server(&candidate_only.server),ng::Boundary::server_clear)&&candidate_only.calls==1&&!candidate_only.native_client&&!candidate_only.gate.has_staged_clients(&candidate_only.server));
    OwnerFixture blocked;CHECK(blocked.install()&&blocked.stage());
    CHECK(!blocked.gate.install(blocked.scope(),blocked.owner.mark(),&blocked,&OwnerFixture::retire_all));
    CHECK(!blocked.gate.track_candidate(blocked.owner.mark(),&blocked.host,blocked.client_life.mark()));
    CHECK(!blocked.gate.track_row(blocked.owner.mark(),*blocked.candidate,0,&blocked.story,blocked.row_life.mark()));
    CHECK(!blocked.gate.untrack_candidate(blocked.owner.mark(),*blocked.candidate)); // CSE still references it
    bool worker_allowed=true;std::thread worker([&]{worker_allowed=blocked.gate.before(ng::Target::server(&blocked.server),ng::Boundary::client_disconnect);});worker.join();
    CHECK(!worker_allowed&&blocked.calls==0&&blocked.native_row&&blocked.native_client);
    CHECK(!blocked.gate.before(ng::Target::server(nullptr),ng::Boundary::server_clear)&&blocked.calls==0);
    blocked.partial=true;
    CHECK(!blocked.gate.before(ng::Target::level(&blocked.level),ng::Boundary::quickload)&&blocked.calls==1&&!blocked.native_row&&blocked.native_client);
    CHECK(blocked.gate.attached(blocked.owner.mark())&&!blocked.gate.accepting(blocked.owner.mark())&&
        !blocked.gate.before(ng::Target::server(&blocked.server),ng::Boundary::server_clear)&&blocked.calls==1&&blocked.native_client);
    // Explicit owner can finish the exact pending client cleanup, then release the gate.
    blocked.native_client=false;CHECK(blocked.gate.untrack_candidate(blocked.owner.mark(),*blocked.candidate));
    blocked.client_life.retire();blocked.candidate.reset();CHECK(blocked.gate.close(blocked.owner.mark()));
    CHECK(blocked.gate.before(ng::Target::server(&blocked.server),ng::Boundary::server_clear));
    OwnerFixture expired;CHECK(expired.install()&&expired.stage());expired.owner.retire();
    CHECK(!expired.gate.before(ng::Target::server(&expired.server),ng::Boundary::server_destroy)&&expired.calls==0);
    CHECK(expired.gate.exclude_connect(&expired.server,7,&expired.entity)); // unresolved stage is never exported
    OwnerFixture expired_client;CHECK(expired_client.install()&&expired_client.stage());expired_client.client_life.retire();
    CHECK(!expired_client.gate.before(ng::Target::server(&expired_client.server),ng::Boundary::client_destroy)&&expired_client.calls==0);
    CHECK(expired_client.gate.exclude_connect(&expired_client.server,7,&expired_client.entity));
    OwnerFixture expired_row;CHECK(expired_row.install()&&expired_row.stage());expired_row.row_life.retire();
    CHECK(expired_row.gate.before(ng::Target::server(&expired_row.server),ng::Boundary::server_clear)&&expired_row.calls==1&&expired_row.order);
    OwnerFixture refused;CHECK(refused.install()&&refused.stage());refused.refuse=true;
    CHECK(!refused.gate.before(ng::Target::server(&refused.server),ng::Boundary::server_disconnect)&&refused.calls==1);
    CHECK(!refused.gate.before(ng::Target::server(&refused.server),ng::Boundary::server_disconnect)&&refused.calls==1);
    CHECK(!refused.gate.close(refused.owner.mark()));
    OwnerFixture one,two;CHECK(one.install()&&one.stage()&&two.install()&&two.stage());
    CHECK(!two.gate.untrack_row(two.owner.mark(),*one.row)&&!two.gate.untrack_candidate(two.owner.mark(),*one.candidate));
    CHECK(one.gate.before(ng::Target::server(&one.server),ng::Boundary::server_destroy));
    CHECK(two.gate.before(ng::Target::server(&two.server),ng::Boundary::server_destroy));
    CHECK(ng::engine_before(ng::Target::server(&foreign),ng::Boundary::server_clear)&&!ng::engine_exclude_connect(&foreign,7,&foreign));
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
    OwnerFixture actual(ng::fixture_engine_gate());CHECK(actual.install()&&actual.stage());
    CHECK(ng::engine_exclude_connect(&actual.server,7,&actual.entity)&&ng::engine_staged_client(&actual.server,&actual.client)&&ng::engine_has_staged_clients(&actual.server));
    ng::engine_require(ng::Target::level(&actual.level),ng::Boundary::level_remove);
    CHECK(!actual.native_row&&!actual.native_client&&actual.calls==1&&
        !ng::engine_exclude_connect(&actual.server,7,&actual.entity)&&!ng::engine_staged_client(&actual.server,&actual.client)&&!ng::engine_has_staged_clients(&actual.server));
    ng::engine_require(ng::Target::server(&actual.server),ng::Boundary::server_clear);
    CHECK(actual.calls==1);
#endif
    std::cout<<"NATIVE_GUEST_LIFECYCLE_OK exact candidate/row ordering, all stock teardown boundaries, export exclusion, no stock activation\n";
}
