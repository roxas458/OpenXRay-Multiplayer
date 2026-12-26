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
    third.type=static_cast<Kind>(5);assert(!valid(third));third.type=Kind::light_burn;
    third.power=.01f;assert(!valid(third));third.secondary=true;assert(valid(third));
    third.power=.0005f;assert(valid(third));third.power=0.f;assert(!valid(third));
    third.power=-.001f;assert(!valid(third));third.power=std::numeric_limits<float>::quiet_NaN();assert(!valid(third));
    third.power=.0005f;third.serial=4;assert(q.push(third,41)&&!q.push(third,41));
    third.secondary=false;assert(!valid(third));const auto secondary_batch=q.take(41,42);
    assert(secondary_batch&&secondary_batch->count==1&&secondary_batch->hits[0].secondary&&secondary_batch->hits[0].power==.0005f);
}
