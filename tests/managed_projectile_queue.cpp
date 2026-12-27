#include "managed_projectile.hpp"
#include "oxrmp/managed_melee.hpp"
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
    namespace melee=oxrmp::managed_ai_attention_native;
    melee::MeleeKey key{1,2,3,4,5,6,7};melee::MeleeIntent intent;assert(intent.arm(key)&&intent.active());
    const auto old=intent;assert(intent.arm(key)&&intent.same(old));
    melee::MeleePlayback play{intent,123,4,0,true};assert(play.consume(0)&&!play.consume(0)&&play.consume(1)&&!play.consume(64));
    intent.clear();assert(!intent.active()&&!intent.same(old)&&intent.arm(key)&&!intent.same(old));
    auto different=key;different.role++;assert(intent.arm(different)&&!intent.same(play.intent));
    different.npc=different.guest;assert(!intent.arm(different)&&!intent.active());
    auto dog=key;dog.species=melee::MeleeSpecies::blind_dog;auto zombie=key;zombie.species=melee::MeleeSpecies::zombie;
    assert(intent.arm(dog)&&!intent.same(old));const auto dog_intent=intent;assert(intent.arm(zombie)&&!intent.same(dog_intent));
    for(auto species:{melee::MeleeSpecies::snork,melee::MeleeSpecies::pseudodog,melee::MeleeSpecies::fracture,melee::MeleeSpecies::flesh,melee::MeleeSpecies::tushkano,melee::MeleeSpecies::gigant}){
        const auto previous=intent;auto next=key;next.species=species;
        assert(intent.arm(next)&&intent.active()&&!intent.same(previous)&&!intent.same(dog_intent));
        assert(intent.arm(next)&&intent.key.same(next));
    }
    auto invalid_species=key;invalid_species.species=static_cast<melee::MeleeSpecies>(255);assert(!intent.arm(invalid_species));
    // Stock melee selection is hysteretic: exact new target must be inside
    // minimum, while the same already armed target may continue to maximum.
    // This alone is not a native marker hit or damage authorization.
    assert(melee::range_valid(1.f,1.5f)&&melee::strike_reach(.9f,1.f,1.5f,false));
    assert(!melee::strike_reach(1.f,1.f,1.5f,false)&&!melee::strike_reach(1.2f,1.f,1.5f,false));
    assert(melee::strike_reach(1.2f,1.f,1.5f,true)&&melee::strike_reach(1.5f,1.f,1.5f,true));
    assert(!melee::strike_reach(1.51f,1.f,1.5f,true)&&!melee::strike_reach(0.f,1.f,1.5f,true));
    assert(!melee::range_valid(1.f,.9f)&&!melee::range_valid(1.f,17.f));
    assert(!melee::strike_reach(std::numeric_limits<float>::quiet_NaN(),1.f,1.5f,true));
    auto fresh_focus=key;fresh_focus.birth++;assert(!fresh_focus.same(key));
    fresh_focus=key;++fresh_focus.role;assert(!fresh_focus.same(key));
    Queue q;Impact one{1,123,1,2,.4f,.1f,{0,0,1}};
    auto claw=one;claw.melee=true;assert(!valid(claw));claw.durable_wounds=true;assert(!valid(claw));
    claw.ap=0.f;claw.material=UINT16_MAX;assert(valid(claw));
    claw.impulse=1800.f;assert(valid(claw));
    auto wrong_impulse=one;wrong_impulse.impulse=1.f;assert(!valid(wrong_impulse));
    wrong_impulse=claw;wrong_impulse.impulse=-1.f;assert(!valid(wrong_impulse));
    wrong_impulse.impulse=2001.f;assert(!valid(wrong_impulse));
    wrong_impulse.impulse=std::numeric_limits<float>::quiet_NaN();assert(!valid(wrong_impulse));
    Queue claw_queue;assert(claw_queue.push(claw,123)&&!claw_queue.push(claw,123));
    const auto claw_batch=claw_queue.take(123,124);assert(claw_batch&&claw_batch->hits[0].melee&&claw_batch->hits[0].impulse==1800.f);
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
