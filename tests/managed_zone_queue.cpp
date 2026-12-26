#include "managed_zone_damage.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <limits>
using namespace oxrmp::managed_zone_damage;
int main(){
    Queue q;Impact one{1,40,1,Kind::chemical_burn,0,.4f,{0,1,0}};
    assert(valid(one)&&q.ready()&&!q.pending());
    assert(!q.push(one,39)&&q.push(one,40)&&!q.push(one,40)&&!q.take(40,40));
    auto second=one;second.serial=2;second.order=2;second.type=Kind::shock;
    assert(q.push(second,40)&&!q.push(second,40));
    auto third=second;third.serial=3;third.order=1;assert(!q.push(third,40));
    third.order=3;third.step=41;assert(!q.push(third,41));
    const auto batch=q.take(40,41);assert(batch&&batch->count==2&&batch->hits[0].order==1&&batch->hits[1].order==2);
    assert(!q.pending()&&!q.push(one,40)&&q.push(third,41));
    q.clear();assert(!q.pending()&&!q.push(third,41));
    third.bone=1;assert(!valid(third));third.bone=0;third.order=0;assert(!valid(third));third.order=4;
    third.type=static_cast<Kind>(6);assert(!valid(third));third.type=Kind::light_burn;
    third.power=.01f;assert(!valid(third));third.secondary=true;assert(valid(third));
    third.power=.0005f;assert(valid(third));third.power=0.f;assert(!valid(third));
    third.power=-.001f;assert(!valid(third));third.power=std::numeric_limits<float>::quiet_NaN();assert(!valid(third));
    third.power=.0005f;third.serial=4;assert(q.push(third,41)&&!q.push(third,41));
    third.secondary=false;assert(!valid(third));const auto secondary_batch=q.take(41,42);
    assert(secondary_batch&&secondary_batch->count==1&&secondary_batch->hits[0].secondary&&secondary_batch->hits[0].power==.0005f);
    // Real radiation receipts are distinct, preserving the original
    // primary/secondary threshold and ordered lifetime rules.
    third.type=Kind::radiation;third.serial=5;third.step=42;third.order=5;
    assert(!valid(third));third.secondary=true;assert(valid(third)&&q.push(third,42));
    const auto dose=q.take(42,43);assert(dose&&dose->count==1&&dose->hits[0].type==Kind::radiation);
    // Stock field only: bounded original contact-time clamp and strict
    // threshold. No additional event when exactly at .1s, or before it.
    const auto too_soon=field_plan(0.f,.099f,.5f,.00001f);assert(too_soon&&too_soon->count==0);
    const auto same=field_plan(0.f,.1f,.5f,.00001f);assert(same&&same->count==0);
    const auto first=field_plan(0.f,.11f,.5f,.00001f);assert(first&&first->count==1&&first->dose==.05f&&first->affected==.1f);
    const auto capped=field_plan(0.f,1.f,.5f,.00001f);assert(capped&&capped->count>=1&&capped->count<=3&&capped->affected>=.7f);
    const auto below=field_plan(.1f,.25f,0.f,.00001f);assert(below&&below->count==0&&below->affected==.25f);
    assert(!field_plan(2.f,1.f,.5f,.00001f)&&!field_plan(0.f,.2f,std::numeric_limits<float>::quiet_NaN(),.00001f));
    auto field=third;field.serial=6;field.step=43;field.order=6;field.field=true;field.secondary=false;
    field.bone=UINT16_MAX;field.direction={0,0,0};field.count=2;assert(valid(field)&&q.push(field,43)&&!q.push(field,43));
    field.count=4;assert(!valid(field));field.count=2;field.bone=0;assert(!valid(field));field.bone=UINT16_MAX;
    field.type=Kind::burn;assert(!valid(field));field.type=Kind::radiation;field.direction={0,1,0};assert(!valid(field));
    const auto group=q.take(43,44);assert(group&&group->count==1&&group->hits[0].field&&group->hits[0].count==2);
}
