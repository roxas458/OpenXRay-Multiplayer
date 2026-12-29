#include "managed_scripted_emission.hpp"
#include "cop_surge_ppe_preflight.hpp"
#include "cop_surge_camera_preflight.hpp"
#include <vector>
#include "managed_scripted_first_wave.hpp"
#include "managed_scripted_final_wave.hpp"
#include "original_surge_task_adapter.hpp"
#include "original_surge_shelter_roster.hpp"
using namespace oxrmp::managed_scripted_emission;
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
    // Synthetic container only; no retail animation bytes or playback.
    std::vector<std::uint8_t> ppe;
    auto put=[&](std::uint32_t x,unsigned n){while(n--){ppe.push_back(static_cast<std::uint8_t>(x));x>>=8;}};
    auto fp=[&](float x){std::uint32_t b;std::memcpy(&b,&x,4);put(b,4);};
    auto empty=[&](){put(1,1);put(1,1);put(0,2);};
    put(1,4);for(int c=0;c<3;++c){fp(.5f);for(int n=0;n<3;++n)empty();}
    put(1,1);put(1,1);put(2,2);fp(.1f);fp(0.f);put(4,1);fp(.2f);fp(1.f);put(4,1);
    for(int n=1;n<7;++n)empty();
    using oxrmp::cop_surge_av::bounded_ppe;
    CHECK(bounded_ppe(ppe.data(),ppe.size())&&!bounded_ppe(ppe.data(),ppe.size()-1));
    ppe[0]=3;CHECK(!bounded_ppe(ppe.data(),ppe.size()));ppe[0]=2;empty();ppe.push_back(0);
    CHECK(bounded_ppe(ppe.data(),ppe.size()));ppe.pop_back();ppe.push_back('.');ppe.push_back(0);
    CHECK(!bounded_ppe(ppe.data(),ppe.size()));
    // Synthetic object-motion container, never a retail camera animation.
    ppe.clear();put(0x1100,4);put(0,4);put(0,1);put(0,4);put(30,4);fp(30.f);put(5,2);
    put(1,1);put(1,1);put(2,2);fp(0.f);fp(0.f);put(4,1);fp(.01f);fp(1.f);put(4,1);
    for(int n=1;n<6;++n)empty();const auto motion_size=std::uint32_t(ppe.size()-8);
    for(unsigned n=0;n<4;++n)ppe[4+n]=std::uint8_t(motion_size>>(8*n));
    using oxrmp::cop_surge_av::bounded_camera_motion;
    CHECK(bounded_camera_motion(ppe.data(),ppe.size())&&!bounded_camera_motion(ppe.data(),ppe.size()-1));
    ppe[0]=1;CHECK(!bounded_camera_motion(ppe.data(),ppe.size()));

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
    // Only the exact vanilla shared-world source may carry an observed
    // allowed/denied result. Generic AtmosFear still rejects both digits.
    CHECK(!sr::parse("17:3")&&!sr::parse("17:4")&&!sr::parse("17:5")&&!sr::parse("17:6")&&!sr::parse("17:7")&&!sr::parse("17:8",true));
    const auto plateau=sr::parse("17:5,23:6,24:7",true);CHECK(plateau&&plateau->count==3);
    for(std::size_t n=0;n<plateau->count;++n){const auto& row=plateau->rows[n];
        CHECK(row.plateau==n+5&&row.unknown()&&!row.sheltered()&&!row.shared);
        CHECK(row.sheltered(true)&&!row.unknown(true)&&!row.sheltered(false)&&!row.unknown(false));
        CHECK(!row.sheltered(std::nullopt)&&row.unknown(std::nullopt));
        CHECK(sr::classify(row.sheltered(true),row.unknown(true))==sr::Guest::unconditional);
        CHECK(sr::classify(row.sheltered(false),row.unknown(false))==sr::Guest::outside);
        CHECK(sr::classify(row.sheltered(std::nullopt),row.unknown(std::nullopt))==sr::Guest::conditional_unknown);
    }
    const auto candidate=sr::parse("17:4",true);
    CHECK(candidate&&candidate->rows[0].world_info_candidate&&candidate->rows[0].unknown()&&!candidate->rows[0].sheltered());
    const auto shared_cover=sr::parse("17:3,23:2,24:0,25:1",true);
    CHECK(shared_cover&&shared_cover->rows[0].sheltered()&&!shared_cover->rows[0].unknown());
    CHECK(shared_cover->rows[1].shared&&!shared_cover->rows[1].sheltered()&&!shared_cover->rows[1].unknown());
    CHECK(shared_cover->rows[2].unknown()&&!shared_cover->rows[2].sheltered()&&shared_cover->rows[3].sheltered());
    CHECK(sr::classify(shared_cover->rows[1].sheltered(),shared_cover->rows[1].unknown())==sr::Guest::outside);
    CHECK(sr::classify(false,false)==sr::Guest::outside&&sr::classify(true,false)==sr::Guest::unconditional);
    CHECK(sr::classify(false,true)==sr::Guest::conditional_unknown&&sr::classify(true,true)==sr::Guest::unconditional);
    sr::PartyCoverage cover_states;cover_states.fill(sr::Guest::unavailable);
    CHECK(sr::party_status(cover_states,0)==sr::Guest::unavailable);
    cover_states[0]=sr::Guest::unconditional;
    CHECK(sr::party_status(cover_states,1)==sr::Guest::unconditional);
    cover_states[1]=sr::Guest::conditional_unknown;cover_states[2]=sr::Guest::outside;
    CHECK(sr::party_status(cover_states,3)==sr::Guest::outside);
    cover_states[2]=sr::Guest::unconditional;
    CHECK(sr::party_status(cover_states,3)==sr::Guest::conditional_unknown);
    cover_states[1]=sr::Guest::unconditional;
    CHECK(sr::party_status(cover_states,3)==sr::Guest::unconditional);
    cover_states[1]=sr::Guest::unavailable;
    CHECK(sr::party_status(cover_states,3)==sr::Guest::unavailable&&sr::party_status(cover_states,1)==sr::Guest::unavailable);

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
    auto already_settled=final_cop_event;already_settled.restored_final=true;
    CHECK(valid(already_settled)&&!already_settled.same_event(final_cop_event)&&
          final_cop.replay(already_settled)==Result::unavailable&&!final_cop.begin(already_settled));
    auto restored_new=already_settled;++restored_new.world.load;
    CHECK(final_cop.begin(restored_new)&&final_cop.sheltered(restored_new));
    auto bad_restore=cop;bad_restore.restored_final=true;CHECK(!valid(bad_restore));
    // Marked-only final uses the real signed stock health setter argument;
    // not damage, absolute HP, a fake flag/counter or a death receipt.
    // Genuine original zero-power repeat while protected, not unavailable
    // and not the original final direct-health or Atmosfear first wave.
    CHECK(cop_repeat_power(.04f,.3f,true)==std::optional<float>(0.f));
    CHECK(cop_protected_zero(.04f,true)&&!cop_protected_zero(.04f,false));
    CHECK(cop_repeat_power(.04f,.3f,false)==std::optional<float>(.3f));
    CHECK(cop_repeat_power(.04f,.03f,true)==std::optional<float>(.03f));
    CHECK(cop_repeat_power(.2f,.3f,true)==std::optional<float>(static_cast<float>(double(.2f)-.05)));
    CHECK(cop_repeat_power(.05f,.3f,true)==std::optional<float>(static_cast<float>(double(.05f)-.05)));
    CHECK(!cop_repeat_power(0.f,.3f,true)&&!cop_repeat_power(.04f,0.f,true)&&!cop_repeat_power(.04f,.41f,true));
    Ledger zero;CHECK(zero.begin(cop));CHECK(zero.applied(cop,Readback{.04f,.04f,0.f}));
    CHECK(zero.replay(cop)==Result::applied&&!zero.begin(cop));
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
    // Actual stock event owns all independently observed members;
    // no duplicate source can acquire a different actor after reconnect.
    CopPlan group_plan{};group_plan[0]={{1,1},true,11,101,21,31};group_plan[1]={{1,2},false,12,101,22,32};group_plan[2]={{2,1},false,13,101,23,33};
    CopPartyLedger party_cop;auto group_event=cop;group_event.guest={};
    CHECK(cop_plan_valid(group_event,group_plan,3)&&party_cop.begin(group_event,group_plan,3)&&party_cop.busy());
    auto* one=party_cop.receipt(group_event,0);auto* two=party_cop.receipt(group_event,1);auto* three=party_cop.receipt(group_event,2);
    CHECK(one&&two&&three&&one!=two&&two!=three);
    const auto first_personal=cop_personal_pulse(group_event,group_plan[0]),second_personal=cop_personal_pulse(group_event,group_plan[1]),third_personal=cop_personal_pulse(group_event,group_plan[2]);
    CHECK(party_cop.owns(first_personal,one,group_plan[0])&&!party_cop.owns(second_personal,one,group_plan[1]));
    auto foreign_plan=group_plan[0];foreign_plan.sheltered=false;CHECK(!party_cop.owns(first_personal,one,foreign_plan));
    CHECK(one->begin(first_personal)&&one->sheltered(first_personal));
    CHECK(two->begin(second_personal)&&two->applied(second_personal,{.7f,.5f,0.f}));
    CHECK(three->begin(third_personal)&&three->applied(third_personal,{.8f,.6f,0.f}));
    CHECK(party_cop.finish(group_event)==Result::applied&&!party_cop.busy());
    auto same_tick_final=group_event;++same_tick_final.serial;same_tick_final.kind=Kind::cop_final;same_tick_final.loss=1.f;
    const auto continuation=party_cop.final_followup(same_tick_final,group_plan[1]);
    CHECK(continuation&&continuation->before==.7f&&continuation->after==.5f);
    CHECK(party_cop.precedes_final(same_tick_final.world,same_tick_final.serial,same_tick_final.stock_game));
    CHECK(!party_cop.final_followup(same_tick_final,group_plan[0]));
    auto restored_final=same_tick_final;restored_final.restored_final=true;
    CHECK(valid(restored_final)&&!party_cop.final_followup(restored_final,group_plan[1]));
    auto stale_final=same_tick_final;++stale_final.stock_game;CHECK(!party_cop.final_followup(stale_final,group_plan[1]));
    stale_final=same_tick_final;++stale_final.world.epoch;CHECK(!party_cop.final_followup(stale_final,group_plan[1]));
    auto replaced_owner=group_plan[1];++replaced_owner.birth;CHECK(!party_cop.final_followup(same_tick_final,replaced_owner));
    replaced_owner=group_plan[1];++replaced_owner.step;CHECK(!party_cop.final_followup(same_tick_final,replaced_owner));
    CHECK(party_cop.replay(group_event,group_plan,3)==Result::applied&&!party_cop.begin(group_event,group_plan,3));
    auto rotated_event=group_event;++rotated_event.world.epoch;
    CHECK(party_cop.replay(rotated_event,group_plan,3)==Result::applied);
    auto changed_plan=group_plan;changed_plan[1].sheltered=true;
    CHECK(party_cop.replay(group_event,changed_plan,3)==Result::unavailable);
    changed_plan=group_plan;std::swap(changed_plan[0],changed_plan[1]);
    CHECK(!cop_plan_valid(group_event,changed_plan,3));
    // Partial actual effects never permit a coherent new common save.
    auto next_group=rotated_event;++next_group.serial;++next_group.stock_game;
    CHECK(party_cop.begin(next_group,group_plan,3));
    two=party_cop.receipt(next_group,1);const auto next_personal=cop_personal_pulse(next_group,group_plan[1]);
    CHECK(two&&two->begin(next_personal)&&two->applied(next_personal,{.7f,.5f,0.f}));
    CHECK(party_cop.omit_repeat(next_group)==Result::recovery&&party_cop.faulted_history(next_group.world.load));
    auto newer_group=next_group;++newer_group.world.scene;
    CHECK(party_cop.replay(newer_group,group_plan,3)==Result::recovery);
    ++newer_group.world.load;CHECK(!party_cop.faulted_history(newer_group.world.load)&&party_cop.begin(newer_group,group_plan,3));
    CHECK(party_cop.omit_repeat(newer_group)==Result::unavailable);
    CopPartyLedger final_group;auto group_final=group_event;group_final.kind=Kind::cop_final;group_final.loss=1.f;
    CHECK(final_group.begin(group_final,group_plan,3));two=final_group.receipt(group_final,1);
    const auto terminal_personal=cop_personal_pulse(group_final,group_plan[1]);
    CHECK(two&&two->begin(terminal_personal)&&two->applied(terminal_personal,{.6f,-1.f,0.f}));
    CHECK(final_group.terminal(group_final,1)==Result::recovery&&!final_group.busy()&&!final_group.faulted_history(group_final.world.load));
    CopPartyLedger uncertain;CHECK(uncertain.begin(group_event,group_plan,3));
    two=uncertain.receipt(group_event,1);CHECK(two&&two->begin(second_personal));
    CHECK(uncertain.fault(group_event)==Result::recovery&&!two->busy());
    auto recovered_group=group_event;++recovered_group.world.load;
    CHECK(uncertain.begin(recovered_group,group_plan,3));
    two=uncertain.receipt(recovered_group,1);CHECK(two&&two->begin(cop_personal_pulse(recovered_group,group_plan[1])));
    uncertain.fault(recovered_group);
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
