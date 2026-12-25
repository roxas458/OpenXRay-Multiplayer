#include "managed_projectile.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <limits>
using namespace oxrmp::managed_projectile;
int main(){
    // Strict raw field width (space included) before actual stock extraction.
    assert(damage_columns_fit("1,-1,1",32)&&damage_columns_fit(" 1, -1, 1, 0.5",32));
    assert(!damage_columns_fit("",32)&&!damage_columns_fit("1,,1",32)&&!damage_columns_fit("1,-1,1,",32));
    assert(damage_columns_fit("1,-1,1",3)&&!damage_columns_fit("1,-1,1",2));
    assert(!damage_columns_fit("1,-1,1",0));
    namespace w=oxrmp::managed_wound;
    w::Snapshot clear,first;w::Row arm;arm.bone=3;arm.size_bits[7]=w::bits(.4f);first.rows.push_back(arm);
    assert(wound_follows(clear,first,3,7,true)&&!wound_follows(clear,first,3,7,false));
    assert(!wound_follows(clear,first,4,7,true)&&!wound_follows(clear,first,3,6,true));
    auto more=first;more.rows[0].size_bits[7]=w::bits(.6f);
    assert(wound_follows(first,more,3,7,true)&&!wound_follows(more,first,3,7,true));
    more.rows[0].size_bits[8]=w::bits(.1f);assert(!wound_follows(first,more,3,7,true));
    more=first;w::Row head;head.bone=2;head.size_bits[7]=w::bits(.2f);more.rows.push_back(head);
    assert(wound_follows(first,more,2,7,true));std::swap(more.rows[0],more.rows[1]);assert(!wound_follows(first,more,2,7,true));
    more=first;more.bleeding=true;assert(!wound_follows(first,more,3,7,true));
    auto saturated=first;saturated.rows[0].size_bits[7]=w::bits(10.f);
    assert(wound_follows(saturated,saturated,3,7,true)&&wound_follows(first,first,3,7,false));
    Queue q;Impact one{1,123,1,2,.4f,.1f,{0,0,1}};
    assert(valid(one)&&q.ready()&&!q.pending());
    assert(!q.push(one,122)&&q.push(one,123)&&q.pending());
    assert(!q.push(one,123)&&!q.take(123,123)&&q.pending());
    auto later=one;later.serial=2;later.step=124;
    assert(!q.push(later,124)&&!q.take(122,124));
    const auto batch=q.take(123,124);assert(batch&&batch->count==1&&batch->hits[0].serial==1&&!batch->hits[0].durable_wounds&&!q.pending());
    assert(!q.push(one,123)&&!q.take(123,124));
    later.durable_wounds=true;assert(q.push(later,124));q.clear();assert(!q.pending()&&!q.push(later,124));
    for(std::size_t n=0;n<capacity;++n){later.serial=3+n;assert(q.push(later,124));}
    assert(!q.ready());++later.serial;assert(!q.push(later,124));
    auto all=q.take(124,125);assert(all&&all->count==capacity&&all->hits[0].durable_wounds&&q.ready());
    later.bone=64;assert(!valid(later)&&!q.push(later,124));
    later.bone=1;later.power=std::numeric_limits<float>::quiet_NaN();assert(!valid(later));
    later.power=.4f;later.direction={2,0,0};assert(!valid(later));
}
