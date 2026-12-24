#include "prepared_guest_game_seed.hpp"
#include <stdexcept>
#define CHECK(x) do{if(!(x))throw std::runtime_error("prepared Game seed check: " #x);}while(false)
#include <limits>
#include <iostream>
using namespace oxrmp::guest_game;
int main(){
    // Calendar-scale milliseconds, not just daytime. Sample has the host's
    // actual campaign phase/start/round and snapshot clock; no local extrapolation.
    const ClockSample clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const Seed seed{17,0x60000001u,clock};
    CHECK(valid(seed));
    auto bad=seed;bad.actor=UINT16_MAX;CHECK(!valid(bad));
    bad=seed;bad.client=0;CHECK(!valid(bad));
    bad=seed;bad.clock.phase=0;CHECK(!valid(bad));
    bad=seed;bad.clock.phase=2;CHECK(!valid(bad));
    bad=seed;bad.clock.round=0;CHECK(!valid(bad));
    bad=seed;bad.clock.game_type=2;CHECK(!valid(bad));
    bad=seed;bad.clock.difficulty=4;CHECK(!valid(bad));
    bad=seed;bad.clock.phase_elapsed_ms=UINT32_MAX;CHECK(!valid(bad));
    bad=seed;bad.clock.campaign_start_ms=0;CHECK(!valid(bad));
    bad=seed;bad.clock.game_ms=bad.clock.campaign_start_ms-1;CHECK(!valid(bad));
    bad=seed;bad.clock.environment_ms=0;CHECK(!valid(bad));
    bad=seed;bad.clock.game_ms=UINT64_MAX;CHECK(!valid(bad));
    bad=seed;bad.clock.game_factor=std::numeric_limits<float>::quiet_NaN();CHECK(!valid(bad));
    bad=seed;bad.clock.environment_factor=std::numeric_limits<float>::infinity();CHECK(!valid(bad));
    bad=seed;bad.clock.game_factor=-1.0f;CHECK(!valid(bad));
    bad=seed;bad.clock.environment_factor=1000.01f;CHECK(!valid(bad));
    bad=seed;bad.clock.game_factor=0;bad.clock.environment_factor=0;CHECK(!valid(bad));
    // Host can change factors or start a new phase, but a new phase is a
    // future typed owner transition, not accepted as a dormant player state.
    std::cout<<"native guest Game seed: full clock, exact owner IDs, only actual running campaign phase (not wire evidence)\n";
}
