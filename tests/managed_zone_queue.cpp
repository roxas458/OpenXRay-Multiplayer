#include "managed_zone_damage.hpp"
#include "managed_zone_hooks.hpp"
#include "managed_material_radiation.hpp"
#include "remote_zone_condition.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <limits>
using namespace oxrmp::managed_zone_damage;
int main(){
    // The real actor material clock advances even without damage. It uses
    // the already scaled dose > EPS, unlike the distinct field plan.
    namespace mm=oxrmp::managed_material_radiation;
    const auto material_none=mm::plan(0.f,.26f,0.f,.00001f);
    const auto material_low=mm::plan(0.f,.26f,.00005f,.00001f);
    const auto material_hit=mm::plan(0.f,.26f,.5f,.00001f);
    assert(material_none&&material_low&&material_hit&&material_none->count==0&&material_low->count==0&&material_hit->count==2);
    assert(material_none->affected==material_hit->affected&&material_low->affected==material_hit->affected&&material_hit->dose==.05f);
    const auto material_enter=mm::plan(material_none->affected,.31f,.7f,.00001f);
    const auto material_other=mm::plan(.25f,.31f,.7f,.00001f);
    assert(material_enter&&material_other&&material_enter->count==1&&material_other->count==0);
    const auto material_boundary=mm::plan(0.f,.1f,.5f,.00001f);assert(material_boundary&&material_boundary->count==0);
    const auto material_cap=mm::plan(0.f,1.f,.5f,.00001f);assert(material_cap&&material_cap->count>=1&&material_cap->count<=3);
    assert(!mm::plan(1.f,.5f,.5f,.00001f)&&!mm::plan(0.f,.2f,-1.f,.00001f));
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
    third.type=static_cast<Kind>(8);assert(!valid(third));third.type=Kind::light_burn;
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
    // Two actual contacts on one stock field can enter at different times
    // and receive independent doses; neither borrows the other's age.
    const auto owner_a=field_plan(0.f,.26f,.5f,.00001f);
    const auto owner_b=field_plan(.2f,.26f,.7f,.00001f);
    assert(owner_a&&owner_a->count==2&&owner_b&&owner_b->count==0&&owner_b->affected==.2f);
    const auto owner_a_next=field_plan(owner_a->affected,.31f,.5f,.00001f);
    const auto owner_b_next=field_plan(owner_b->affected,.31f,.7f,.00001f);
    assert(owner_a_next&&owner_b_next&&owner_a_next->count==1&&owner_b_next->count==1&&owner_a_next->dose!=owner_b_next->dose);

    const auto capped=field_plan(0.f,1.f,.5f,.00001f);assert(capped&&capped->count>=1&&capped->count<=3&&capped->affected>=.7f);
    const auto below=field_plan(.1f,.25f,0.f,.00001f);assert(below&&below->count==0&&below->affected==.25f);
    assert(!field_plan(2.f,1.f,.5f,.00001f)&&!field_plan(0.f,.2f,std::numeric_limits<float>::quiet_NaN(),.00001f));
    auto field=third;field.serial=6;field.step=43;field.order=6;field.field=true;field.secondary=false;
    field.bone=UINT16_MAX;field.direction={0,0,0};field.count=2;assert(valid(field)&&q.push(field,43)&&!q.push(field,43));
    field.count=4;assert(!valid(field));field.count=2;field.bone=0;assert(!valid(field));field.bone=UINT16_MAX;
    field.type=Kind::burn;assert(!valid(field));field.type=Kind::radiation;field.direction={0,1,0};assert(!valid(field));
    const auto group=q.take(43,44);assert(group&&group->count==1&&group->hits[0].field&&group->hits[0].count==2);

    // Telepathic is an actual distinct no-wound stock condition lane.
    // The true primary/secondary hit and a distinct stock psychic-field
    // dose both have local-only receipt shapes. Native class, source,
    // section and private profile admission are separately proven.
    auto psyche=one;psyche.serial=7;psyche.step=44;psyche.order=7;psyche.type=Kind::telepatic;
    assert(valid(psyche)&&q.push(psyche,44)&&!q.push(psyche,44));
    auto psychic_field=field;psychic_field.type=Kind::telepatic;psychic_field.direction={0,0,0};assert(valid(psychic_field));
    psychic_field.power=.0005f;assert(valid(psychic_field));psychic_field.secondary=true;assert(!valid(psychic_field));psychic_field.secondary=false;
    psychic_field.count=3;assert(valid(psychic_field));psychic_field.type=Kind::chemical_burn;assert(valid(psychic_field));
    psychic_field.type=Kind::light_burn;assert(valid(psychic_field));psychic_field.type=Kind::shock;assert(!valid(psychic_field));
    auto psychic_batch=q.take(44,45);assert(psychic_batch&&psychic_batch->count==1&&psychic_batch->hits[0].type==Kind::telepatic);
    psyche.power=.0005f;assert(!valid(psyche));psyche.secondary=true;assert(valid(psyche));
    // Actual supported weak-gravity CMosquitoBald Strike uses the same
    // ordered native no-wound receipt (not a radiation field or a melee).
    auto gravity=one;gravity.type=Kind::strike;gravity.serial=8;gravity.order=8;gravity.step=45;
    assert(valid(gravity)&&q.push(gravity,45)&&!q.push(gravity,45));
    const auto gravity_batch=q.take(45,46);assert(gravity_batch&&gravity_batch->count==1&&gravity_batch->hits[0].type==Kind::strike);
    gravity.field=true;gravity.bone=UINT16_MAX;gravity.direction={0,0,0};assert(!valid(gravity));
    assert(stops_ground_motion(Kind::strike)&&stops_ground_motion(Kind::burn)&&stops_ground_motion(Kind::shock));
    assert(!stops_ground_motion(Kind::light_burn)&&!stops_ground_motion(Kind::radiation)&&!stops_ground_motion(Kind::telepatic)&&!stops_ground_motion(Kind::chemical_burn));
    // Value-only ordered shape witness; the actual native stock geometry
    // decides contact. No portable guessed collision or damage calculation.
    namespace geo=oxrmp::managed_zone_geometry;
    const geo::Matrix identity{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    const geo::Matrix oblong{2,0,0,0,0,3,0,0,0,0,4,0,1,2,3,1};
    const auto sphere=geo::sphere({1.f,2.f,3.f,2.f});const auto box=geo::box(oblong);
    assert(sphere&&box&&!geo::sphere({0,0,0,0}));
    auto reflection=identity;reflection[0]=-1.f;assert(!geo::box(reflection));
    auto singular=identity;singular[10]=0.f;assert(!geo::box(singular));
    auto bad=identity;bad[3]=.1f;assert(!geo::box(bad));
    bad=identity;bad[12]=std::numeric_limits<float>::quiet_NaN();assert(!geo::box(bad));
    geo::Geometry compound;compound.world=identity;compound.bounds={2,2,3,6};compound.radius=6;
    compound.count=2;compound.parts[0]=*sphere;compound.parts[1]=*box;
    assert(geo::valid(compound)&&geo::radio_radius(compound)==2.f); // original FIRST sphere
    auto single=compound;single.count=1;single.parts[1]={};single.parts[0]=*box;
    assert(geo::valid(single)&&geo::radio_radius(single)==single.radius); // stock one-shape bound
    auto reversed=compound;reversed.parts[0]=*box;reversed.parts[1]=*sphere;
    assert(geo::valid(reversed)&&!geo::radio_radius(reversed)); // multi first box unsupported
    auto moved=compound;moved.parts[1].values[12]+=1;assert(geo::valid(moved)&&!(moved==compound));
    auto invalid=compound;invalid.count=17;assert(!geo::valid(invalid));
    invalid=compound;invalid.radius=5;assert(!geo::valid(invalid));
    invalid=compound;invalid.count=1;assert(!geo::valid(invalid)); // stale unused part
    oxrmp::managed_zone_native::StockSource original{7,11,12,3,4,{},compound};
    auto changed=original;changed.shape=moved;assert(!changed.same_lifetime(original));
    changed=original;changed.entity=13;assert(!changed.same_lifetime(original));
    changed=original;changed.revision=4;assert(changed.same_lifetime(original)&&!changed.same(original));
    changed=original;changed.phase.current=1;assert(changed.same_lifetime(original)&&!changed.same(original));
    // The independently proved native remote owner compares the complete
    // private Handoff. Only approved native condition words may differ.
    namespace rz=oxrmp::remote_zone_condition;namespace personal=oxrmp::personal;namespace mw=oxrmp::managed_wound;
    personal::State initial;initial.health=900;initial.wounds=mw::Snapshot{};
    initial.metabolism=oxrmp::managed_metabolism::capture(.8f,0.f,.7f,1.f);
    initial.psy_health_bits=oxrmp::managed_metabolism::capture_psy(.9f);
    initial.survival=oxrmp::managed_survival::Snapshot{};initial.money=100;
    initial.items.push_back({1,personal::Kind::medkit,1,1000,0});
    assert(rz::durable(initial)&&rz::settled(initial,initial,Kind::burn));
    auto radiation_bag=initial;radiation_bag.metabolism->radiation_bits=mw::bits(.1f);
    assert(rz::settled(initial,radiation_bag,Kind::radiation)&&!rz::settled(radiation_bag,initial,Kind::radiation));
    assert(!rz::settled(initial,radiation_bag,Kind::telepatic));
    auto echo=initial;echo.items.push_back({2,personal::Kind::echo,1,1000,0});echo.detector=2;
    auto echo_dose=echo;echo_dose.metabolism->radiation_bits=mw::bits(.1f);
    assert(rz::durable(echo)&&rz::settled(echo,echo_dose,Kind::radiation));
    echo_dose.detector=0;assert(!rz::settled(echo,echo_dose,Kind::radiation));
    auto psi=initial;psi.health=800;psi.metabolism->power_bits=mw::bits(.5f);psi.psy_health_bits=mw::bits(.6f);
    assert(rz::settled(initial,psi,Kind::telepatic)&&!rz::settled(initial,psi,Kind::shock));
    assert(!rz::settled(psi,initial,Kind::telepatic));
    auto heal=initial;heal.health=950;assert(!rz::settled(initial,heal,Kind::burn));
    auto bad_bag=radiation_bag;bad_bag.items.clear();assert(!rz::settled(initial,bad_bag,Kind::radiation));
    bad_bag=radiation_bag;bad_bag.money=101;assert(!rz::settled(initial,bad_bag,Kind::radiation));
    bad_bag=radiation_bag;bad_bag.survival->marked=900;assert(!rz::settled(initial,bad_bag,Kind::radiation));
    bad_bag=radiation_bag;bad_bag.metabolism->satiety_bits=mw::bits(.6f);assert(!rz::settled(initial,bad_bag,Kind::radiation));
    auto unknown=initial;unknown.psy_health_bits.reset();assert(!rz::durable(unknown)&&!rz::settled(initial,unknown,Kind::telepatic));
    auto unsupported=initial;unsupported.survival->anabiotic=100;assert(!rz::durable(unsupported));
}
