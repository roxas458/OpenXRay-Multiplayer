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
    Queue q;Impact one{1,123,1,2,.4f,.1f,{0,0,1}};
    assert(valid(one)&&q.ready()&&!q.pending());
    assert(!q.push(one,122)&&q.push(one,123)&&q.pending());
    assert(!q.push(one,123)&&!q.take(123,123)&&q.pending());
    auto later=one;later.serial=2;later.step=124;
    assert(!q.push(later,124)&&!q.take(122,124));
    const auto batch=q.take(123,124);assert(batch&&batch->count==1&&batch->hits[0].serial==1&&!q.pending());
    assert(!q.push(one,123)&&!q.take(123,124));
    assert(q.push(later,124));q.clear();assert(!q.pending()&&!q.push(later,124));
    for(std::size_t n=0;n<capacity;++n){later.serial=3+n;assert(q.push(later,124));}
    assert(!q.ready());++later.serial;assert(!q.push(later,124));
    auto all=q.take(124,125);assert(all&&all->count==capacity&&q.ready());
    later.bone=64;assert(!valid(later)&&!q.push(later,124));
    later.bone=1;later.power=std::numeric_limits<float>::quiet_NaN();assert(!valid(later));
    later.power=.4f;later.direction={2,0,0};assert(!valid(later));
}
