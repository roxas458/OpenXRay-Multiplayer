#include "../net/src/agent_dirty_queue.hpp"
#include <cstdlib>
#include <iostream>
#include <new>
namespace {
std::size_t allocations=0;
}
void* operator new(std::size_t n) {
    ++allocations;
    if(auto p=std::malloc(n?n:1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p,std::size_t) noexcept { std::free(p); }
using namespace oxrmp;
#define CHECK(x) do { if(!(x)) { std::cerr<<"agent dirty queue line "<<__LINE__<<": " #x "\n"; return 1; } } while(false)
int main() {
    // All slots moving every host scan and several duplicate captures before
    // service: no per-frame heap allocation or insertion-order inversion.
    AgentDirtyQueue q;
    const auto before=allocations;
    constexpr auto capacity=max_campaign_agents;
    for(unsigned batch=0;batch<1000;++batch) {
        for(std::size_t i=1;i<=capacity;++i){q.note(i);q.note(i);}
        CHECK(q.size()==capacity);
        for(std::size_t i=0;i<capacity;++i)CHECK(q[i]==i+1);
        q.pop(capacity);CHECK(q.empty());
    }
    const auto allocations_in_loop=allocations-before;
    std::cout<<"1000 full NPC queue frames: capture/pop allocations="<<allocations_in_loop<<"\n";
    CHECK(allocations_in_loop==0);
    // Head wrap, mid-FIFO erasure, complete ID reuse on an occupied slot;
    // a stale old lifetime cannot erase or displace its newer incarnation.
    for(std::size_t i=1;i<=capacity;++i)q.note(i);
    q.pop(37);
    for(std::size_t i=1;i<=37;++i)q.note(i);
    CHECK(q.size()==capacity&&q[0]==38&&q[capacity-1]==37);
    const auto newer=capacity+42;
    q.note(newer);q.erase(42);q.note(42);q.note(newer);
    CHECK(q.size()==capacity&&q[0]==38&&q[4]==43&&q[capacity-1]==newer);
    q.erase(newer);q.erase(newer);q.erase(0);q.note(0);
    CHECK(q.size()==capacity-1&&q[capacity-2]==37);
    q.pop(capacity-1);CHECK(q.empty());
    std::cout<<"bounded NPC FIFO preserves full incarnation and order across wrap/reuse\n";
}
