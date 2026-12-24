#include "prepared_guest_game_seed.hpp"
#include "prepared_guest_task_role.hpp"
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace gt=guest_task;
using Scope=gt::detail::Scope;
#define CHECK(x) do{if(!(x)){std::cerr<<"prepared task role "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const guest_game::ClockSample clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.f,12.f,821,-1,1,1,3,false};
    const guest_game::Seed guest{17,800,clock};CHECK(guest_game::valid(guest));
    CHECK(Scope::consume()==gt::Decision::stock);
    {
        Scope one(guest,true);CHECK(one.ready()&&!one.consumed());
        gt::Decision other=gt::Decision::stock;
        std::thread t([&]{other=Scope::consume();});t.join();
        CHECK(other==gt::Decision::refused&&one.ready()); // no cross-thread fallback while constructing guest
        CHECK(Scope::consume()==gt::Decision::prepared_frontend&&one.consumed()&&!one.ready());
        CHECK(Scope::consume()==gt::Decision::refused); // one Level only, never fall back to actor0
    }
    CHECK(Scope::consume()==gt::Decision::stock);
    {
        auto host=guest;host.actor=0;Scope wrong(host,true);
        CHECK(!wrong.ready()&&Scope::consume()==gt::Decision::refused);
    }
    {
        Scope not_prepared(guest,false);CHECK(!not_prepared.ready()&&Scope::consume()==gt::Decision::refused);
    }
    {
        auto invalid=guest;invalid.client=0;Scope wrong(invalid,true);
        CHECK(!wrong.ready()&&Scope::consume()==gt::Decision::refused);
    }
    {
        Scope outer(guest,true);{Scope nested(guest,true);CHECK(!nested.ready()&&!outer.ready()&&Scope::consume()==gt::Decision::refused);}
        CHECK(!outer.ready()&&Scope::consume()==gt::Decision::refused);
    }
    CHECK(Scope::consume()==gt::Decision::stock);
    {
        Scope active(guest,true);std::thread t([&]{Scope foreign(guest,true); // cannot acquire another scope
            if(foreign.ready()||Scope::consume()!=gt::Decision::refused)std::terminate();
        });t.join();CHECK(active.ready()&&Scope::consume()==gt::Decision::prepared_frontend);
    }
    CHECK(Scope::consume()==gt::Decision::stock);
    std::atomic<int> stage{0};std::thread worker;
    {
        Scope active(guest,true);
        worker=std::thread([&]{Scope refused(guest,true);if(refused.ready())std::terminate();
            stage.store(1,std::memory_order_release);
            while(stage.load(std::memory_order_acquire)!=2)std::this_thread::yield();
            // Reservation retired on the other thread, but this failed local
            // guest scope is still NOT allowed to fall back to stock.
            if(Scope::consume()!=gt::Decision::refused)std::terminate();
        });
        while(stage.load(std::memory_order_acquire)!=1)std::this_thread::yield();
        CHECK(active.ready());
    }
    stage.store(2,std::memory_order_release);worker.join();
    CHECK(Scope::consume()==gt::Decision::stock);
    std::cout<<"PREPARED_GUEST_TASK_ROLE_OK optional owner-thread one-shot role, no ordinary fallback within scope\n";
    return 0;
}
