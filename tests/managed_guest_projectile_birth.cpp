#include "managed_projectile_stamp.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed guest projectile source "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    lifetime::Owner role,child,reused;
    managed_projectile::GuestBirth x{7,191,54,23,31,37,8,9,10,11,12,role.mark(),child.mark()};
    CHECK(x.valid()&&x.same(x));auto y=x;
    y.step++;CHECK(!x.same(y));y=x;y.epoch++;CHECK(!x.same(y));y=x;y.native_client++;CHECK(!x.same(y));
    y=x;y.actor_birth++;CHECK(!x.same(y));y=x;y.actor_id++;CHECK(!x.same(y));y=x;y.weapon_id++;CHECK(!x.same(y));
    y=x;y.scene++;CHECK(!x.same(y));y=x;y.weapon_entity++;CHECK(!x.same(y));y=x;y.actor++;CHECK(!x.same(y));
    y=x;y.child=reused.mark();CHECK(y.valid()&&!x.same(y));
    auto invalid=x;invalid.weapon_id=invalid.actor_id;CHECK(!invalid.valid());invalid=x;invalid.role=invalid.child;CHECK(!invalid.valid());
    managed_projectile::GuestTargetProbe t{x,99,5,7,10,71,0,2,2,100,101,.7f,3.f,.01f,12.f,{1,2,3},{0,0,1}};
    CHECK(t.valid()&&t.same(t));auto changed=t;changed.destroy_revision++;CHECK(!t.same(changed));
    changed=t;changed.incarnation++;CHECK(!t.same(changed));changed=t;changed.bone++;CHECK(!t.same(changed));
    changed=t;changed.direction={0,0,0};CHECK(!changed.valid());changed=t;changed.target_entity++;CHECK(!t.same(changed));
    child.retire();CHECK(!x.valid()&&!x.same(x)&&!x.same(y)&&y.valid()&&!t.valid());role.retire();CHECK(!y.valid());
    std::cout<<"MANAGED_GUEST_PROJECTILE_BIRTH_OK exact scope/native object IDs/lifetime, no replay of a reused child\n";
}
