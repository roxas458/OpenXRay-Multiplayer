#include "managed_scripted_emission.hpp"
#include "managed_scripted_first_wave.hpp"
#include "managed_scripted_final_wave.hpp"
#include "original_surge_task_adapter.hpp"
#include "original_surge_shelter_roster.hpp"
using namespace oxrmp::managed_scripted_emission;
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
    Pulse p{{9,16,3,11,2},1,17,"local_reviewed_wfx",.5f};Ledger book;
    CHECK(valid(p)&&!book.faulted_history(0)&&!book.replay(p)&&book.begin(p)&&!book.begin(p));
    CHECK(book.sheltered(p)&&book.replay(p)==Result::sheltered&&!book.begin(p));
    auto altered=p;altered.loss=.6f;CHECK(book.replay(altered)==Result::unavailable&&!book.begin(altered));
    auto next=p;++next.serial;CHECK(book.begin(next)&&book.busy());
    Condition c{.8f,10.f,0.f,.1f,.05f,2.f,true,false};auto ordinary=expected(c,.5f);
    CHECK(ordinary&&std::abs(ordinary->after-.3f)<.00001f&&book.applied(next,*ordinary));
    CHECK(book.replay(next)==Result::applied&&book.readback(next)&&!book.begin(next));
    // Network generation rotation and socket recreation are not native
    // world reconstruction. The same actual pulse remains spent.
    auto reopened=next;reopened.world.generation+=2;CHECK(book.replay(reopened)==Result::applied&&!book.begin(reopened));
    ++reopened.world.epoch;reopened.world.generation=1;CHECK(book.replay(reopened)==Result::applied&&book.readback(reopened)&&!book.begin(reopened));
    auto changed_receipt=reopened;changed_receipt.loss=.6f;CHECK(book.replay(changed_receipt)==Result::unavailable&&!book.begin(changed_receipt));

    CHECK(book.replay(p)==Result::unavailable&&!book.begin(p));
    auto last=next;++last.serial;CHECK(book.begin(last));auto chance=expected(c,1.f);
    CHECK(chance&&chance->after==.05f&&chance->invulnerable==12.f&&book.applied(last,*chance));
    auto death=last;++death.serial;CHECK(book.begin(death));c.hp=.05f;auto terminal=expected(c,1.f);
    CHECK(terminal&&terminal->after==-.01f&&book.applied(death,*terminal));
    auto fault=death;++fault.serial;CHECK(book.begin(fault));book.fault(fault);CHECK(book.replay(fault)==Result::recovery&&!book.busy());
    auto blocked=fault;++blocked.serial;CHECK(!book.begin(blocked));
    auto fence=fault;++fence.world.generation;fence.serial=1;CHECK(book.replay(fence)==Result::recovery&&!book.begin(fence));
    CHECK(book.faulted_history(0)&&book.faulted_history(fault.world.load)&&!book.faulted_history(fault.world.load+1));
    auto world=fault;++world.world.scene;world.serial=1;
    CHECK(book.replay(world)==Result::recovery&&!book.begin(world)); // new Level birth is not a completed native load
    auto restored=world;++restored.world.load;CHECK(book.begin(restored)&&book.sheltered(restored)); // real stock load
    CHECK(!book.faulted_history(restored.world.load)&&book.replay(fault)==Result::unavailable&&!book.begin(fault));
    CHECK(book.replay(world)==Result::unavailable&&!book.begin(world));
    CHECK(native_load_serial()==0);native_load_completed();CHECK(native_load_serial()==1);native_load_completed();CHECK(native_load_serial()==2);
    c.hp=.5f;c.invulnerable=12.f;auto shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    c.invulnerable=0.f;c.god=true;shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    c.god=false;c.harmable=false;shield=expected(c,1.f);CHECK(shield&&shield->after==c.hp);
    CHECK(!expected(c,2.f));
    namespace sr=oxrmp::original_surge_shelter;
    const auto roster=sr::parse("17:1,23:0,65534:1");
    CHECK(roster&&roster->count==3&&roster->contains(17)&&roster->contains(23)&&!roster->contains(24));
    CHECK(roster->rows[0].unconditional&&!roster->rows[1].unconditional);
    CHECK(!sr::parse("")&&!sr::parse("0:1")&&!sr::parse("65535:1")&&!sr::parse("017:1"));
    CHECK(!sr::parse("17:1,17:0")&&!sr::parse("23:1,17:1")&&!sr::parse("17:2")&&!sr::parse("17:1,")&&!sr::parse("17:1, 23:0"));
    CHECK(sr::classify(false,false)==sr::Guest::outside&&sr::classify(true,false)==sr::Guest::unconditional);
    CHECK(sr::classify(false,true)==sr::Guest::conditional_unknown&&sr::classify(true,true)==sr::Guest::unconditional);
    namespace adapter=oxrmp::original_surge_task;
    CHECK(!adapter::adapt("surge_manager",adapter::source_sha1));
    const std::string unknown(adapter::source_bytes,'x');
    CHECK(!adapter::adapt(unknown,adapter::source_sha1)); // same length/digest argument is not enough
    // The original repeated psychic effect has a separate local ledger
    // and exact monotonically observed game clock. Transport changes never
    // replay a previous pulse or admit a later serial for the same tick.
    Pulse psychic{{9,16,3,11,2},1,0,"fx_blowout_day",.015f,Kind::original_telepatic,7,5000};Ledger psyche;
    CHECK(valid(psychic)&&psyche.begin(psychic)&&psyche.sheltered(psychic));
    auto duplicate=psychic;++duplicate.serial;
    CHECK(!psyche.begin(duplicate)&&psyche.replay(duplicate)==Result::unavailable);
    auto new_tick=duplicate;++new_tick.stock_game;
    CHECK(psyche.begin(new_tick)&&psyche.applied(new_tick,*ordinary)&&psyche.replay(new_tick)==Result::applied);
    auto no_roster=new_tick;no_roster.roster=0;CHECK(!valid(no_roster));
    auto wrong_weather=new_tick;wrong_weather.effect="unverified";CHECK(!valid(wrong_weather));
    auto wrong_kind=new_tick;wrong_kind.kind=Kind::direct_health;CHECK(!valid(wrong_kind));
    auto reopened_psi=new_tick;++reopened_psi.world.epoch;CHECK(psyche.replay(reopened_psi)==Result::applied&&!psyche.begin(reopened_psi));
    auto stale=duplicate;++stale.world.epoch;CHECK(!psyche.begin(stale));
    auto restored_psi=psychic;++restored_psi.world.load;CHECK(psyche.begin(restored_psi)&&psyche.sheltered(restored_psi));
    // A settled transport can be replaced while the actual original pulse
    // is still uncertain. No subsequent pulse in this stock history clears it.
    auto failed_psi=restored_psi;++failed_psi.serial;++failed_psi.stock_game;
    CHECK(psyche.begin(failed_psi));psyche.fault(failed_psi);
    CHECK(psyche.faulted_history(failed_psi.world.load));
    auto replacement=failed_psi;++replacement.world.epoch;++replacement.world.scene;replacement.serial=1;
    CHECK(psyche.replay(replacement)==Result::recovery&&!psyche.begin(replacement));
    ++replacement.world.load;
    CHECK(!psyche.faulted_history(replacement.world.load)&&psyche.begin(replacement)&&psyche.sheltered(replacement));
    CHECK(!adapter::adapt_atmosfear(std::string(adapter::atmosfear_bytes,'x'),adapter::atmosfear_sha1));
    CHECK(!adapter::exact_config(std::string(adapter::config_bytes,'x'),adapter::config_sha1));
    // Vanilla stage and effect are not an AtmosFear wave. Its final is
    // either sheltered, verified stock self-death (-1) or unresolved.
    Pulse cop{p.world,20,0,"fx_surge_day_3",.2f,Kind::cop_repeat,5,7000};
    Ledger repeat_cop,final_cop;CHECK(valid(cop)&&repeat_cop.begin(cop));
    CHECK(!repeat_cop.applied(cop,{.7f,-1.f,0.f})&&repeat_cop.applied(cop,{.7f,.5f,0.f}));
    CHECK(repeat_cop.replay(cop)==Result::applied&&!repeat_cop.begin(cop));
    auto invalid_cop=cop;invalid_cop.effect="fx_blowout_day";CHECK(!valid(invalid_cop));
    invalid_cop=cop;invalid_cop.loss=.41f;CHECK(!valid(invalid_cop));
    auto final_cop_event=cop;final_cop_event.kind=Kind::cop_final;CHECK(!valid(final_cop_event));
    final_cop_event.loss=1.f;CHECK(valid(final_cop_event)&&final_cop.begin(final_cop_event));
    CHECK(!final_cop.applied(final_cop_event,{.8f,0.f,0.f})&&final_cop.applied(final_cop_event,{.8f,-1.f,0.f}));
    CHECK(!final_cop.begin(final_cop_event)&&final_cop.replay(final_cop_event)==Result::applied);
    // Marked-only final uses the real signed stock health setter argument;
    // not damage, absolute HP, a fake flag/counter or a death receipt.
    auto marked_expected=cop_marked_expected(.6f,12.f,0.f,false);
    CHECK(marked_expected&&marked_expected->cop_marked&&marked_expected->after==1.f);
    auto marked_low=cop_marked_expected(.2f,12.f,0.f,false);
    CHECK(marked_low&&marked_low->after==.2f+*cop_marked_delta(.2f));
    CHECK(!cop_marked_expected(.04f,12.f,0.f,false));
    auto marked_guard=cop_marked_expected(.6f,12.f,12.f,false);
    CHECK(marked_guard&&marked_guard->after==.6f);
    CHECK(cop_marked_expected(.6f,12.f,0.f,true)->after==.6f);
    Ledger marked_cop;CHECK(marked_cop.begin(final_cop_event));
    CHECK(!marked_cop.applied(final_cop_event,{.6f,.55f,0.f,true}));
    CHECK(marked_cop.applied(final_cop_event,*marked_expected)&&!marked_cop.begin(final_cop_event)&&marked_cop.readback(final_cop_event)->cop_marked);
    Ledger ordinary_no_marked;CHECK(ordinary_no_marked.begin(cop)&&!ordinary_no_marked.applied(cop,*marked_expected));
    // A real first-wave birth cannot be fabricated from a mid-phase
    // load/recreated wave or an arbitrary projected plane. The independent
    // guest stage is only armed by a fresh observed ahead position.
    FirstWaveBook waves;WaveBirth birth{{9,16,3,11,2},1,600,119,120,10000,10.f};
    auto late_birth=birth;late_birth.previous_phase=120;CHECK(!waves.born(late_birth));
    late_birth=birth;late_birth.phase=123;CHECK(!waves.born(late_birth));
    CHECK(waves.born(birth)&&waves.checkpoint_blocked()&&!waves.born(birth));
    WaveOwner alice{{5,17},9,31,20,3,101,17},bob{{5,18},9,32,20,3,102,18};
    WavePlane plane{birth.world,1,600,10000,10.f};
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(alice,0.f,WaveCover::outside));
    // A sheltered crossing is not spent; original stage can still trigger
    // when the guest leaves shelter during the actual playing wave.
    ++plane.tick;++plane.game;plane.z=7.f;++alice.step;
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(alice,8.f,WaveCover::unconditional));
    ++plane.tick;++plane.game;plane.z=4.f;++alice.step;
    CHECK(waves.observe_plane(plane)&&waves.observe_guest(alice,8.f,WaveCover::outside)&&waves.eligible(alice,plane));
    CHECK(waves.settle(alice,plane,Result::applied)&&!waves.eligible(alice,plane)&&waves.checkpoint_blocked());
    // Same durable guest cannot repeat the stage on a fresh endpoint/body.
    ++plane.tick;++plane.game;plane.z=1.f;++plane.world.epoch;plane.world.generation=1;
    alice.epoch=plane.world.epoch;alice.world=plane.world.generation;++alice.birth;++alice.client;++alice.step;
    bob.epoch=plane.world.epoch;bob.world=plane.world.generation;
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(alice,8.f,WaveCover::outside)&&!waves.observe_guest(bob,8.f,WaveCover::outside));
    // New member behind the plane is not retroactively hit. A fresh ahead
    // observation can arm that independently owned stage.
    ++plane.tick;++plane.game;plane.z=-2.f;++bob.step;
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(bob,-8.f,WaveCover::outside));
    ++plane.tick;++plane.game;plane.z=-5.f;++bob.step;
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(bob,-4.f,WaveCover::unknown));
    ++plane.tick;++plane.game;plane.z=-8.f;++bob.step;
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(bob,-4.f,WaveCover::outside));
    ++plane.tick;++plane.game;plane.z=-11.f;++bob.step;
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(bob,-15.f,WaveCover::outside));
    auto forged=plane;++forged.tick;++forged.game;forged.z=-12.f;CHECK(!waves.observe_plane(forged));
    ++plane.tick;++plane.game;plane.z=-14.f;++bob.step;
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(bob,-13.f,WaveCover::outside)); // source gap broke arming
    ++plane.tick;++plane.game;plane.z=-17.f;++bob.step;
    CHECK(waves.observe_plane(plane)&&!waves.observe_guest(bob,-21.f,WaveCover::outside));
    ++plane.tick;++plane.game;plane.z=-20.f;++bob.step;
    CHECK(waves.observe_plane(plane)&&waves.observe_guest(bob,-19.f,WaveCover::outside)&&waves.settle(bob,plane,Result::unavailable));
    ++plane.tick;++plane.game;plane.z=-23.f;++bob.step;
    CHECK(waves.observe_plane(plane)&&waves.observe_guest(bob,-19.f,WaveCover::outside)&&waves.settle(bob,plane,Result::applied));
    CHECK(!waves.end(1,birth.world.scene+1,birth.world.load)&&waves.checkpoint_blocked());
    CHECK(waves.end(1,birth.world.scene,birth.world.load)&&!waves.checkpoint_blocked()&&!waves.born(birth));
    auto next_wave=birth;next_wave.world=plane.world;++next_wave.serial;next_wave.game=20000;
    CHECK(waves.born(next_wave)&&waves.checkpoint_blocked());waves.reset_stock_world();CHECK(!waves.checkpoint_blocked());
    Pulse first{birth.world,1,0,"fx_blowout_day",2.5f,Kind::original_first_wave,7,10000,1,{5,17}};
    CHECK(valid(first));auto wrong_wave=first;wrong_wave.loss=1.f;CHECK(!valid(wrong_wave));
    wrong_wave=first;wrong_wave.guest={};CHECK(!valid(wrong_wave));
    Ledger first_receipts;CHECK(first_receipts.begin(first)&&first_receipts.applied(first,*ordinary)&&first_receipts.replay(first)==Result::applied);
    // Second wave has a separate genuine phase and spends even a
    // sheltered crossing. Never infer a missing personal survival flag.
    FinalWaveBook final_waves;auto final_birth=birth;
    final_birth.serial=2;final_birth.tick=840;final_birth.previous_phase=167;final_birth.phase=168;final_birth.game=30000;
    auto bad_final=final_birth;bad_final.previous_phase=168;
    CHECK(!final_waves.born(bad_final)&&final_waves.born(final_birth)&&!final_waves.checkpoint_blocked());
    using FD=FinalWaveDecision;
    WaveOwner guest{{5,17},9,31,20,3,101,17},late{{5,18},9,32,20,3,102,18};
    WavePlane final_plane{final_birth.world,2,840,30000,10.f};
    CHECK(final_waves.observe_plane(final_plane)&&final_waves.observe_guest(guest,0.f,WaveCover::outside)==FD::none);
    CHECK(final_waves.checkpoint_blocked()&&final_waves.observe_guest(late,12.f,WaveCover::outside)==FD::none);
    ++final_plane.tick;++final_plane.game;final_plane.z=7.f;++guest.step;++late.step;
    CHECK(final_waves.observe_plane(final_plane)&&final_waves.observe_guest(guest,8.f,WaveCover::unconditional)==FinalWaveDecision::sheltered);
    CHECK(final_waves.observe_guest(late,9.f,WaveCover::outside)==FD::none);
    ++final_plane.tick;++final_plane.game;final_plane.z=4.f;++guest.step;++late.step;
    CHECK(final_waves.observe_plane(final_plane)&&final_waves.observe_guest(guest,8.f,WaveCover::outside)==FD::none);
    CHECK(final_waves.observe_guest(late,0.f,WaveCover::outside)==FD::none);
    ++final_plane.tick;++final_plane.game;final_plane.z=1.f;++late.step;
    CHECK(final_waves.observe_plane(final_plane)&&final_waves.observe_guest(late,2.f,WaveCover::unknown)==FinalWaveDecision::unresolved_survival);
    const auto current_load=native_load_serial();
    unresolved_final_survival(current_load);
    CHECK(checkpoint_faulted()&&final_survival_faulted_history(current_load));
    CHECK(!final_waves.end(2,final_birth.world.scene+1,final_birth.world.load)&&final_waves.checkpoint_blocked());
    CHECK(final_waves.end(2,final_birth.world.scene,final_birth.world.load)&&!final_waves.checkpoint_blocked()&&checkpoint_faulted());
    native_load_completed();final_waves.reset_stock_world();CHECK(!checkpoint_faulted());
    auto final_next=final_birth;++final_next.serial;++final_next.world.load;final_next.game=40000;
    CHECK(final_waves.born(final_next));final_plane={final_next.world,3,840,40000,10.f};
    CHECK(final_waves.observe_plane(final_plane)&&final_waves.observe_guest(late,0.f,WaveCover::outside)==FD::none);
    final_plane.tick+=2;final_plane.game+=2;final_plane.z=4.f;++late.step;
    CHECK(final_waves.observe_plane(final_plane)&&final_waves.observe_guest(late,5.f,WaveCover::outside)==FD::none); // missing source tick
    ++final_plane.tick;++final_plane.game;final_plane.z=1.f;++late.step;
    CHECK(final_waves.observe_plane(final_plane)&&final_waves.observe_guest(late,-2.f,WaveCover::outside)==FD::none);
    ++final_plane.tick;++final_plane.game;final_plane.z=-2.f;++late.step;
    CHECK(final_waves.observe_plane(final_plane)&&final_waves.observe_guest(late,-1.f,WaveCover::outside)==FinalWaveDecision::unresolved_survival);
    CHECK(adapter::fingerprint("hello")==UINT64_C(0xa430d84680aabd0b));
    return 0;
}
