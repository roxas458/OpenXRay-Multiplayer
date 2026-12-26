#include "prepared_guest_scene_rows.hpp"
#include <cstdio>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"scene rows line %d: %s\n",__LINE__,#x);return 1;}}while(false)
using namespace oxrmp::guest_actor::scene_rows;
int main(){
    int a{},b{},c{},d{},e{};
    Inventory<const int*> actual;
    CHECK(actual.add({Kind::host,0,9,&a}));
    CHECK(actual.add({Kind::living,17,8,&b}));
    CHECK(actual.add({Kind::companion,17,8,&c})); // separate grant domain, not NPC identity
    Inventory<const int*> domains;CHECK(domains.add({Kind::living,17,8,&a})&&domains.add({Kind::ground,17,9,&b}));
    CHECK(!domains.add({Kind::ground,17,9,&c}));
    CHECK(domains.add({Kind::particle,17,10,&c})); // separate verified local particle birth domain
    CHECK(!domains.add({Kind::particle,17,10,&d}));
    CHECK(!domains.add({Kind::particle,18,10,&c}));
    CHECK(!actual.add({Kind::dying,17,8,&d})); // cannot double-render a life transition
    CHECK(!actual.add({Kind::corpse,18,8,&b})); // one native instance, one owned identity
    CHECK(!actual.add({Kind::host,2,9,&d}));
    CHECK(!actual.add({Kind::living,18,0,&d}));
    CHECK(!actual.add({Kind::living,0,9,&d}));
    CHECK(!actual.add({Kind::corpse,18,8,nullptr}));
    CHECK(actual.add({Kind::corpse,18,8,&d}));
    auto ordered=actual.pointers();CHECK(ordered.size()==4);
    // Exact set, no iteration-order requirement: lights can move octree nodes
    // when the owned visual set changes. No dereference of absent pointers.
    Membership<const int*> missing(ordered);
    CHECK(missing.see(&d)&&missing.see(&a)&&missing.see(&b));CHECK(!missing.complete());
    Membership<const int*> duplicate(ordered);
    CHECK(duplicate.see(&a)&&!duplicate.see(&a)&&!duplicate.complete());
    Membership<const int*> foreign(ordered);
    CHECK(foreign.see(&a)&&!foreign.see(&e)&&!foreign.complete());
    Membership<const int*> exact(ordered);
    CHECK(exact.see(&d)&&exact.see(&b)&&exact.see(&c)&&exact.see(&a)&&exact.complete());
    auto bad=ordered;bad.push_back(ordered.front());CHECK(!normalize(bad));
    bad=ordered;bad.push_back(nullptr);CHECK(!normalize(bad));
    Inventory<const int*> full;int slots[max_rows+1]{};
    for(std::size_t n=0;n<max_rows;++n)CHECK(full.add({Kind::living,n+1,1,&slots[n]}));
    CHECK(!full.add({Kind::living,max_rows+1,1,&slots[max_rows]}));
}
