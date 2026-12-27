#include "managed_medkit.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <limits>
using namespace oxrmp::managed_medkit;
int main(){
    const Recipe instant{.6f,0.f,0.f};
    const Recipe timed{0.f,.02f,5.f};
    assert(valid(instant)&&valid(timed));
    assert(!valid(Recipe{})&&!valid(Recipe{.6f,0.f,4.f})&&!valid(Recipe{0.f,.1f,0.f}));
    assert(!valid(Recipe{std::numeric_limits<float>::quiet_NaN(),0,0}));
    assert(!valid(Recipe{1.1f,0,0})&&!valid(Recipe{0,.1f,301.f}));
    assert(can_use(instant,.4f,1.f)&&!can_use(instant,1.f,1.f)&&!can_use(instant,0.f,1.f));
    assert(!can_use(instant,-.4f,1.f)&&!can_use(instant,.4f,.3f));
    const Recipe bleeding{0.f,0.f,0.f,.2f,.07f,.5f};
    assert(valid(bleeding)&&can_use(bleeding,1.f,1.f,true)&&!can_use(bleeding,.4f,1.f));
    auto invalid=bleeding;invalid.bleeding_seconds=0.f;assert(!valid(invalid));
    WoundRestore band;assert(band.begin(bleeding)&&band.active()&&!band.begin(bleeding));
    auto boost=band.advance(1.f,10.f,true);assert(boost&&boost->bleeding==bleeding.bleeding_rate&&boost->hp==0.f&&band.active());
    auto frozen=band.advance(5.f,1.f,false);assert(frozen&&frozen->bleeding==bleeding.bleeding_rate&&band.active());
    assert(!band.advance(6.f,1.f,true)&&band.active());
    auto expired=band.advance(4.1f,10.f,true);assert(expired&&expired->bleeding==0.f&&!band.active());
    assert(band.begin(instant)&&!band.active());
    auto combined=bleeding;combined.rate=.03f;combined.seconds=1.f;
    assert(band.begin(combined));auto both=band.advance(2.f,10.f,true);assert(both&&both->hp==combined.rate&&both->bleeding==combined.bleeding_rate);
    auto onlyhp=band.advance(4.f,10.f,true);assert(onlyhp&&onlyhp->hp==combined.rate&&!onlyhp->bleeding&&band.active());
    auto none=band.advance(5.f,10.f,true);assert(none&&!none->hp&&!none->bleeding&&!band.active());
    // The CoP antirad removes accumulated dose over ten seconds; it does not
    // grant an immediate cure. God-mode freeze and final tick follow stock.
    Recipe antirad{};antirad.radiation_rate=.01f;antirad.radiation_seconds=10.f;
    WoundRestore radiation_paid;assert(!radiation_paid.radiation_active()&&radiation_paid.apply_stock(antirad)&&radiation_paid.radiation_active());
    const auto rad_tick=radiation_paid.advance(1.f,1.f,true);assert(rad_tick&&rad_tick->radiation==antirad.radiation_rate&&radiation_paid.radiation_active());
    for(unsigned n=0;n<9;++n)assert(radiation_paid.advance(1.f,1.f,true));
    assert(!radiation_paid.radiation_active());

    assert(valid(antirad)&&band.begin(antirad)&&band.active()&&!band.begin(antirad));
    auto tick=band.advance(5.f,1.f,true);assert(tick&&tick->radiation==.01f&&!tick->hp&&!tick->bleeding);
    auto pause=band.advance(5.f,1.f,false);assert(pause&&pause->radiation==.01f&&band.active());
    auto end=band.advance(5.f,1.f,true);assert(end&&!end->radiation&&!band.active());
    antirad.radiation_seconds=0.f;assert(!valid(antirad)&&!band.begin(antirad));
    // Independent stock positive types: a new HP boost replaces the old
    // one, not its unrelated wound/radiation durations. The instant-only
    // recipe and an invalid recipe do not alter any recorded paid type.
    WoundRestore overlap;
    Recipe health_and_wounds{0.f,.02f,4.f,0.f,.08f,8.f};
    Recipe radiation{0.f,0.f,0.f,0.f,0.f,0.f,.03f,6.f};
    Recipe replace_hp{0.f,.04f,2.f};
    assert(overlap.apply_stock(health_and_wounds));
    auto initial=overlap.advance(1.f,1.f,true);
    assert(initial&&initial->hp==.02f&&initial->bleeding==.08f&&!initial->radiation);
    assert(overlap.apply_stock(radiation)&&overlap.apply_stock(replace_hp));
    assert(overlap.apply_stock(instant)&&!overlap.apply_stock(invalid));
    auto all=overlap.advance(1.f,1.f,true);
    assert(all&&all->hp==.04f&&all->bleeding==.08f&&all->radiation==.03f);
    auto stopped_hp=overlap.advance(1.f,1.f,true);
    assert(stopped_hp&&!stopped_hp->hp&&stopped_hp->bleeding==.08f&&stopped_hp->radiation==.03f);
    auto still=overlap.advance(4.f,1.f,false);
    assert(still&&!still->hp&&still->bleeding==.08f&&still->radiation==.03f);
    auto stopped_rad=overlap.advance(4.f,1.f,true);
    assert(stopped_rad&&!stopped_rad->hp&&stopped_rad->bleeding==.08f&&!stopped_rad->radiation);
    auto all_expired=overlap.advance(1.f,1.f,true);
    assert(all_expired&&!all_expired->hp&&!all_expired->bleeding&&!all_expired->radiation&&!overlap.active());
    Restore effect;
    assert(effect.begin(timed,10000)&&effect.active()&&!effect.begin(timed,10000));
    // Stock boost timer uses game_delta / game_factor. Actual HP restoration
    // is rate * game_delta, not arbitrary peer elapsed or wall clock.
    auto t=effect.advance(11000,10.f);assert(t&&std::abs(*t-.02f)<.00001f&&effect.active());
    auto same=effect.advance(11000,10.f);assert(same&&*same==0.f&&effect.active());
    // Last tick caps to remaining real duration, never adds extra restoration.
    auto next=effect.advance(59000,10.f);assert(next&&std::abs(*next-.96f)<.00001f&&effect.active());
    auto last=effect.advance(61000,10.f);assert(last&&std::abs(*last-.02f)<.00001f&&!effect.active());
    assert(!effect.advance(62000,10.f));
    assert(effect.begin(timed,1000));assert(!effect.advance(999,10.f)&&!effect.active());
    assert(effect.begin(timed,1000));assert(!effect.advance(1050,0.f)&&!effect.active());
    assert(effect.begin(timed,1000));assert(!effect.advance(5000000,1.f)&&!effect.active());
    assert(effect.begin(instant,1000)&&!effect.active());
}
