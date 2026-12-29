#include "private_route_run.hpp"
#include "managed_supply_checkpoint.hpp"
#include "managed_world_drop.hpp"
#include <chrono>
#include <iostream>
using namespace oxrmp;
namespace rr=private_route_run;namespace pr=personal_route_carry;namespace p=personal;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"route run line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const auto root=fs::temp_directory_path()/("oxrmp-route-run-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(dropin_local::io::make_private_leaf(root));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{root};
    const auto profiles=root/"private",saves=root/"stock";CHECK(dropin_local::io::make_private_leaf(profiles)&&dropin_local::io::make_private_leaf(saves));
    const party_profile::World world{{11,12},{13,14}};const p::Guid campaign{15,16};
    const Profile from{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"route-run"),wire_version};
    auto to=from;to.adapter="openxray16:jupiter";
    const auto a=p::bind_guest(from,campaign,{21,22}),b=p::bind_guest(from,campaign,{23,24});CHECK(a&&b);
    p::Store store(profiles);CHECK(store.join(*a,p::Arrival::first).status==p::Status::created&&store.join(*b,p::Arrival::first).status==p::Status::created);
    p::CheckpointKey old{campaign_level_id(from.adapter),11,500};
    auto first_money=p::starter(),second_money=p::starter();first_money.money=70;second_money.money=0;
    const std::vector<p::CheckpointMember> previous{{*a,1,first_money},{*b,1,second_money}};
    CHECK(store.seal_checkpoint(from,campaign,old,previous).status==p::Status::created);
    auto live=previous;live[0].state.money=20;live[0].state.items[2].kind=p::Kind::antirad;live[1].state.items[0].condition=750;
    const pr::Owner source{from,world,campaign,91,3,0,0};
    const rr::Source frozen{{personal_checkpoint_native::CaptureState::captured,from,campaign,live},source,old,profiles};
    const pr::Target target{to,42,99,{1,2,3},{0,1,0}};
    // The durable previous group may know exact native state while the
    // standalone legacy enrollment record still does not. A live route
    // must not silently downgrade that knowledge on its next checkpoint.
    const pr::Route knowledge_route{source,old,target,5,7,9};
    auto known=p::CheckpointResult{p::Status::restored,previous};
    auto& exact=known.members.front().state;
    exact.wounds=managed_wound::Snapshot{};
    exact.metabolism=managed_metabolism::capture(.5f,.01f,.75f,.9f);CHECK(exact.metabolism);
    CHECK(p::exact_pm_condition(exact.items.front(),.9999f));
    auto lost=frozen.capture;CHECK(!pr::canonical_capture(knowledge_route,lost,known));
    auto carried=frozen.capture;carried.members.front().state=exact;
    carried.members.front().state.metabolism=managed_metabolism::capture(.45f,.008f,.6f,.9f);
    CHECK(carried.members.front().state.metabolism&&pr::canonical_capture(knowledge_route,carried,known));
    auto lost_metabolism=carried;lost_metabolism.members.front().state.metabolism.reset();
    CHECK(!pr::canonical_capture(knowledge_route,lost_metabolism,known));
    auto lost_condition=carried;lost_condition.members.front().state.items.front().condition_bits.reset();
    CHECK(!pr::canonical_capture(knowledge_route,lost_condition,known));
    auto lost_wounds=carried;lost_wounds.members.front().state.metabolism.reset();lost_wounds.members.front().state.wounds.reset();
    CHECK(!pr::canonical_capture(knowledge_route,lost_wounds,known));
    CHECK(pr::canonical_capture(knowledge_route,carried,{p::Status::restored,previous}));
    exact.psy_health_bits=managed_metabolism::capture_psy(.42f);CHECK(exact.psy_health_bits);
    auto psychic=carried;psychic.members.front().state.psy_health_bits=managed_metabolism::capture_psy(.51f);
    CHECK(pr::canonical_capture(knowledge_route,psychic,known)&&!pr::canonical_capture(knowledge_route,carried,known));
    exact.survival=managed_survival::Snapshot{12000u,{},3u};
    auto info=psychic;info.members.front().state.survival=exact.survival;
    CHECK(pr::canonical_capture(knowledge_route,info,known)&&!pr::canonical_capture(knowledge_route,psychic,known));
    auto retimed_info=info;++*retimed_info.members.front().state.survival->marked;
    CHECK(!pr::canonical_capture(knowledge_route,retimed_info,known));
    auto cleared_info=info;cleared_info.members.front().state.survival->marked.reset();
    CHECK(!pr::canonical_capture(knowledge_route,cleared_info,known));
    auto active_drug=info;active_drug.members.front().state.survival->anabiotic=12300u;
    CHECK(p::valid(active_drug.members.front().state)&&!pr::canonical_capture(knowledge_route,active_drug,known));
    auto previous_drug=known;previous_drug.members.front().state.survival->anabiotic=12300u;
    CHECK(!pr::canonical_capture(knowledge_route,active_drug,previous_drug)&&!pr::canonical_capture(knowledge_route,info,previous_drug));
    bool still=true;const auto witness=[&](const rr::Source& got){return still&&rr::same_source(frozen,got);};
    const auto image=[&](unsigned tx){checkpoint_file::Header h{UINT32_MAX,7,128};const auto s=std::to_string(tx)+" exact native stock writer bytes";return party_disk::capture(h.data(),s.data(),s.size());};
    auto proof=[&](unsigned tx){
        const save_world_witness::Scope old_scope{world,source.session,old.level,0,{1}},scope{world,source.session,campaign_level_id(to.adapter),0,{1}};
        const auto section=checkpoint_file::fingerprint("actor",5);
        auto sample=std::make_shared<save_world_witness::Sample>();sample->party=scope;sample->objects={{0,UINT16_MAX,UINT16_MAX,section}};sample->object_digest=4;sample->journal={1,1,11,8};
        return native_arrival_writer::Proof{scope,old_scope,3,{0,section,42,99,target.position,target.angle},51,61,tx,
            "oxrmp_tr_61_"+std::to_string(tx)+"_1",campaign,image(tx),sample};
    };
    auto publish=[&](const auto& proof){checkpoint_file::Header h{};std::memcpy(h.data(),proof.image->bytes.data(),sizeof(h));return checkpoint_file::publish(saves,proof.slot,h,proof.image->bytes.data()+sizeof(h),proof.image->bytes.size()-sizeof(h));};
    auto key=[&](const auto& proof){return p::CheckpointKey{campaign_level_id(to.adapter),proof.image->receipt,proof.image->bytes.size()};};
    auto shuffled=frozen;std::reverse(shuffled.capture.members.begin(),shuffled.capture.members.end());
    rr::Run canonical;CHECK(canonical.prepare(shuffled,target,61,51,9,saves,witness)&&canonical.cancel_before_writer(witness));
    int source_scene=0,target_scene=0;
    rr::SceneLife scene_life;
    CHECK(scene_life.birth(&source_scene)&&scene_life.capture_source(&source_scene)&&scene_life.departed(&source_scene));
    CHECK(scene_life.teardown(&source_scene,true)&&scene_life.teardown(&source_scene,true)); // net_Stop then destructor
    CHECK(scene_life.birth(&target_scene)&&scene_life.destination(&target_scene)&&scene_life.teardown(&target_scene,false));
    CHECK(scene_life.teardown(&source_scene,true)); // idempotent old exact retired source
    CHECK(!scene_life.teardown(&target_scene,true)); // unrelated target retirement before writer
    scene_life.clear();
    CHECK(scene_life.birth(&source_scene)&&scene_life.capture_source(&source_scene)&&scene_life.departed(&source_scene));
    CHECK(scene_life.teardown(&source_scene,false)&&scene_life.teardown(&source_scene,true));
    CHECK(scene_life.birth(&source_scene)&&scene_life.destination(&source_scene)); // address reuse means a NEW birth
    CHECK(!scene_life.teardown(&source_scene,true)); // never mistaken for duplicate source retirement
    scene_life.clear();
    CHECK(scene_life.birth(&source_scene)&&scene_life.capture_source(&source_scene)&&!scene_life.birth(&target_scene));
    scene_life.clear();
    rr::Run cancel;CHECK(cancel.prepare(frozen,target,61,51,1,saves,witness)&&cancel.cancel_before_writer(witness));
    CHECK(!cancel.cancel_before_writer(witness));
    rr::Run wrong;CHECK(wrong.prepare(frozen,target,61,51,2,saves,witness));
    auto foreign=proof(2);CHECK(publish(foreign));++foreign.source_generation;
    CHECK(!wrong.seal(foreign,witness)&&store.load_checkpoint(to,campaign,key(foreign)).status==p::Status::missing);
    rr::Run thawed;CHECK(thawed.prepare(frozen,target,61,51,3,saves,witness));
    auto leak=proof(3);CHECK(publish(leak));still=false;
    CHECK(!thawed.seal(leak,witness)&&store.load_checkpoint(to,campaign,key(leak)).status==p::Status::missing);still=true;
    rr::Run good;CHECK(good.prepare(frozen,target,61,51,4,saves,witness));
    auto arrival_proof=proof(4);CHECK(publish(arrival_proof));
    bool off_owner=false;std::thread other_thread([&](){off_owner=!good.owner_thread()&&!good.seal(arrival_proof,witness);good.invalidate();});other_thread.join();
    CHECK(off_owner&&good.phase()==rr::Run::Phase::prepared&&good.seal(arrival_proof,witness)&&good.phase()==rr::Run::Phase::sealed);
    CHECK(!good.pin_input(arrival_proof.slot.c_str())); // sealed but not actually departed
    CHECK(good.departed(true)&&good.phase()==rr::Run::Phase::departing&&good.expected_slot(arrival_proof.slot.c_str()));
    CHECK(good.requires_reader(arrival_proof.slot.c_str())&&!good.completed_reader()&&!good.requires_reader("unrelated"));
    // Simulate ordinary FS no longer able to open the generated arrival
    // file after actual native seal. Only the fixture's temporary file is
    // removed, NOT the previous immutable group or standalone profiles.
    CHECK(fs::remove(saves/(arrival_proof.slot+".scop")));
    CHECK(!good.pin_input("unrelated"));
    const auto held=good.pin_input(arrival_proof.slot.c_str());CHECK(held==arrival_proof.image&&!good.pin_input(arrival_proof.slot.c_str()));
    CHECK(good.load_input(arrival_proof.slot.c_str(),held->bytes.data(),held->bytes.size()));
    const auto loaded=key(arrival_proof);
    CHECK(good.loaded({to,world,campaign,loaded,0,42,99},[](const auto&,const auto&){return true;}));
    CHECK(good.completed_reader()&&!good.requires_reader(arrival_proof.slot.c_str())&&!good.pin_input(arrival_proof.slot.c_str()));
    bool denied_foreign_read=false;std::thread unrelated_reader([&]{denied_foreign_read=good.requires_reader(arrival_proof.slot.c_str())&&!good.completed_reader();});unrelated_reader.join();
    CHECK(denied_foreign_read);
    const pr::Owner fresh{to,world,campaign,92,1,0,0};
    const auto result=good.writer(fresh,loaded,[](const auto&,const auto&){return true;});
    CHECK(result&&pr::exact_members(result->members,live)&&!good.writer(fresh,loaded,[](const auto&,const auto&){return true;}));
    const auto prior=store.load_checkpoint(from,campaign,old);CHECK(prior.status==p::Status::restored&&pr::exact_members(prior.members,previous));
    rr::Run failed;CHECK(failed.prepare(frozen,target,61,51,5,saves,witness));
    const auto arrival=proof(5);CHECK(publish(arrival)&&failed.seal(arrival,witness)&&!failed.departed(false));
    CHECK(!failed.load_input(arrival.slot.c_str(),arrival.image->bytes.data(),arrival.image->bytes.size())&&store.load_checkpoint(to,campaign,key(arrival)).status==p::Status::restored);
    rr::Run wrong_load;CHECK(wrong_load.prepare(frozen,target,61,51,6,saves,witness));
    const auto other=proof(6);CHECK(publish(other)&&wrong_load.seal(other,witness)&&wrong_load.departed(true));
    const auto other_pin=wrong_load.pin_input(other.slot.c_str());CHECK(other_pin==other.image);
    // Even byte-identical copies are not this actual private stock reader.
    auto copied=other_pin->bytes;CHECK(!wrong_load.load_input(other.slot.c_str(),copied.data(),copied.size()));
    CHECK(!wrong_load.load_input(other.slot.c_str(),other.image->bytes.data(),other.image->bytes.size()));
    rr::Run follow;CHECK(follow.prepare(frozen,target,61,51,7,saves,witness));
    CHECK(!follow.follow_writer(fresh,loaded,900,[](const auto&,const auto&){return true;})); // not loaded
    const auto arrived=proof(7);const auto arrival_key=key(arrived);
    CHECK(publish(arrived)&&follow.seal(arrived,witness)&&follow.departed(true));
    CHECK(follow.pin_input(arrived.slot.c_str())==arrived.image);
    CHECK(follow.load_input(arrived.slot.c_str(),arrived.image->bytes.data(),arrived.image->bytes.size()));
    CHECK(follow.loaded({to,world,campaign,arrival_key,0,42,99},[](const auto&,const auto&){return true;}));
    auto next=follow.follow_writer(fresh,arrival_key,901,[](const auto&,const auto&){return true;});
    CHECK(next&&checkpoint_file::valid_slot(next->slot())&&!follow.follow_writer(fresh,arrival_key,902,[](const auto&,const auto&){return true;}));
    CHECK(!next->enter(next->slot().c_str(),fresh,arrival_key)); // no private capture before actual stock writer
    auto another=fresh;another.session++;
    CHECK(!next->current(another,arrival_key));
    auto wrong_key=arrival_key;wrong_key.receipt++;
    CHECK(!next->current(fresh,wrong_key));
    bool foreign_thread=false;std::thread no_owner([&]{
        foreign_thread=!next->current(fresh,arrival_key)&&!next->take(fresh,arrival_key)&&!next->enter(next->slot().c_str(),fresh,arrival_key);
    });no_owner.join();CHECK(foreign_thread);
    CHECK(next->current(fresh,arrival_key));
    const auto capture=next->take(fresh,arrival_key);
    CHECK(capture&&pr::exact_members(capture->members,live)&&!next->take(fresh,arrival_key));
    CHECK(!next->enter("oxrmp_cp_153_0_0_0",fresh,arrival_key)&&next->enter(next->slot().c_str(),fresh,arrival_key)&&next->entered());
    CHECK(!next->enter(next->slot().c_str(),fresh,arrival_key));
    const auto new_image=image(8);const p::CheckpointKey new_key{arrival_key.level,new_image->receipt,new_image->bytes.size()};
    CHECK(store.seal_checkpoint(to,campaign,new_key,capture->members).status==p::Status::created);
    auto new_group=store.load_checkpoint(to,campaign,new_key);
    CHECK(new_group.status==p::Status::restored&&pr::exact_members(new_group.members,live));
    rr::Run one_shot;CHECK(one_shot.prepare(frozen,target,61,51,10,saves,witness));
    const auto another_arrival=proof(10);const auto another_key=key(another_arrival);
    CHECK(publish(another_arrival)&&one_shot.seal(another_arrival,witness)&&one_shot.departed(true));
    CHECK(one_shot.pin_input(another_arrival.slot.c_str())==another_arrival.image);
    CHECK(one_shot.load_input(another_arrival.slot.c_str(),another_arrival.image->bytes.data(),another_arrival.image->bytes.size()));
    CHECK(one_shot.loaded({to,world,campaign,another_key,0,42,99},[](const auto&,const auto&){return true;}));
    auto refused=one_shot.follow_writer(fresh,another_key,903,[](const auto&,const auto&){return true;});
    CHECK(refused&&refused->take(fresh,another_key));
    // A matching reserved slot presented by a different actual writer owner
    // consumes its entry attempt; file restoration cannot make a later retry valid.
    CHECK(!refused->enter(refused->slot().c_str(),another,another_key)&&!refused->entered());
    CHECK(!refused->enter(refused->slot().c_str(),fresh,another_key));
    // Current native managed single-member policy: preserved private
    // novice jacket, exact PM wear/rounds, ordinary supplies, health/money,
    // V3 wound and V5 physiological words through the whole source capture,
    // stock arrival seal/reader, new writer and later deliberate rollback.
    // These are durable contract values supplied by the fixture; actual
    // protected CActor/stock factories are independently required in-game.
    const auto c=p::bind_guest(from,campaign,{25,26});CHECK(c);
    // This scenario starts a new managed campaign, not an extra first kit
    // issued into the previously populated legacy route's store.
    CHECK(store.join(*c,p::Arrival::first,p::StarterKit::managed_armed).status==p::Status::conflict);
    const auto managed_profiles=root/"managed-private";
    CHECK(dropin_local::io::make_private_leaf(managed_profiles));
    p::Store managed_store(managed_profiles);
    const auto initial=managed_store.join(*c,p::Arrival::first,p::StarterKit::managed_armed);
    CHECK(initial.status==p::Status::created&&initial.record);
    auto previous_managed=initial.record->state;previous_managed.money=100;previous_managed.health=725;
    previous_managed.items[0].rounds=2;previous_managed.items[1].count=6;
    CHECK(p::exact_pm_condition(previous_managed.items[0],.9654f));
    previous_managed.items.push_back({6,p::Kind::jacket,1,1000,0});
    CHECK(p::exact_jacket_condition(previous_managed.items.back(),.84375f));
    managed_wound::Row wound;wound.bone=4;wound.size_bits[2]=managed_wound::bits(.2731f);
    previous_managed.wounds=managed_wound::Snapshot{{wound},true};
    previous_managed.metabolism=managed_metabolism::capture(.68f,.018f,.84f,.92f);
    previous_managed.psy_health_bits=managed_metabolism::capture_psy(.421875f);
    previous_managed.survival=managed_survival::Snapshot{11000u,{},4u};
    CHECK(previous_managed.metabolism&&pending_inventory::managed_state(previous_managed));
    const p::CheckpointKey old_managed{old.level,12,510};
    CHECK(managed_store.seal_checkpoint(from,campaign,old_managed,{{*c,initial.record->revision,previous_managed}}).status==p::Status::created);
    auto origin_group=managed_store.load_checkpoint(from,campaign,old_managed);
    CHECK(pending_inventory::exact_group(origin_group,*c,true));
    const managed_supply::Source previous_custody{from,campaign,old_managed,origin_group.members.front()};
    managed_supply::Handoff custody; lifetime::Owner actual_owner;
    CHECK(custody.acquire(previous_custody,actual_owner.mark())==previous_managed);
    auto current=previous_managed;current.money=25;current.health=411;current.hand=1;
    current.items[0].rounds=4;current.items[1].count=3;
    CHECK(p::exact_pm_condition(current.items[0],.9639f));
    current.wounds->rows[0].size_bits[2]=managed_wound::bits(.43127f);
    current.metabolism=managed_metabolism::capture(.42f,.035f,.63f,.83f);
    CHECK(current.metabolism&&pending_inventory::managed_state(current));
    auto lost_jacket=current;lost_jacket.items.pop_back();
    auto duplicate_jacket=current;duplicate_jacket.items.push_back({7,p::Kind::jacket,1,1000,0});
    auto equipped_jacket=current;equipped_jacket.outfit=6;
    CHECK(!custody.snapshot_live(previous_custody,actual_owner.mark(),lost_jacket));
    CHECK(!custody.snapshot_live(previous_custody,actual_owner.mark(),duplicate_jacket));
    CHECK(!custody.snapshot_live(previous_custody,actual_owner.mark(),equipped_jacket));
    // Actual typed Echo acquisition in this owner window: only the
    // committed native result may extend the immutable source's custody.
    const auto before_echo=current;
    const auto carried_echo=managed_supply::world_pickup::project(current,p::Kind::echo);
    CHECK(carried_echo&&pending_inventory::managed_state(*carried_echo)&&custody.echo_pickup_source(actual_owner.mark(),current));
    const auto echo_receipt=managed_supply::world_drop::movement_receipt(*carried_echo,p::Kind::echo,0,false);
    CHECK(!custody.snapshot_live(previous_custody,actual_owner.mark(),*carried_echo));
    CHECK(custody.note_echo_pickup(actual_owner.mark(),*carried_echo,echo_receipt));
    CHECK(!custody.note_echo_pickup(actual_owner.mark(),*carried_echo,echo_receipt));
    current=*carried_echo;
    CHECK(!custody.snapshot_live(previous_custody,actual_owner.mark(),before_echo));
    auto replaced_echo=current;
    auto echo=std::find_if(replaced_echo.items.begin(),replaced_echo.items.end(),[](auto& row){return row.kind==p::Kind::echo;});CHECK(echo!=replaced_echo.items.end());
    echo->id=42;CHECK(!custody.snapshot_live(previous_custody,actual_owner.mark(),replaced_echo));
    const auto exact_current=custody.snapshot_live(previous_custody,actual_owner.mark(),current);
    CHECK(exact_current&&exact_current->members.size()==1&&exact_current->members.front().state==current);
    const rr::Source frozen_managed{*exact_current,source,old_managed,managed_profiles};
    auto managed_witness=[&](const rr::Source& got){return rr::same_source(frozen_managed,got);};
    // The actual travel boundary retires the protected body AFTER the
    // freeze. A merely valid but differing final native HP/physiology must
    // never publish the older snapshot to the destination. A still-live
    // body is also not a valid final retired capture.
    auto final_witness=[&](const rr::Source& got){
        const auto retired=custody.snapshot(previous_custody);
        return rr::same_source(frozen_managed,got)&&retired&&rr::same_capture(got.capture,*retired);
    };
    CHECK(!final_witness(frozen_managed));
    managed_supply::Handoff drifted; lifetime::Owner drifted_owner;
    CHECK(drifted.acquire(previous_custody,drifted_owner.mark())==previous_managed);
    CHECK(drifted.echo_pickup_source(drifted_owner.mark(),before_echo));
    CHECK(drifted.note_echo_pickup(drifted_owner.mark(),current,echo_receipt));
    auto last_actual=current; --last_actual.health;
    last_actual.metabolism=managed_metabolism::capture(.41f,.035f,.63f,.83f);
    CHECK(last_actual.metabolism&&drifted.retire(drifted_owner.mark(),last_actual));
    const auto final_drift=drifted.snapshot(previous_custody);
    CHECK(final_drift&&final_drift->members.front().state==last_actual&&!rr::same_capture(frozen_managed.capture,*final_drift));
    rr::Run stale_route;CHECK(stale_route.prepare(frozen_managed,target,61,51,15,saves,managed_witness));
    const auto stale_arrival=proof(15);
    CHECK(publish(stale_arrival));
    CHECK(!stale_route.seal(stale_arrival,[&](const auto& got){return rr::same_source(frozen_managed,got)&&rr::same_capture(got.capture,*final_drift);}));
    CHECK(managed_store.load_checkpoint(to,campaign,key(stale_arrival)).status==p::Status::missing);
    CHECK(managed_store.load_checkpoint(from,campaign,old_managed).members.front().state==previous_managed);
    CHECK(custody.retire(actual_owner.mark(),current)&&final_witness(frozen_managed));
    rr::Run managed_route;CHECK(managed_route.prepare(frozen_managed,target,61,51,13,saves,managed_witness));
    const auto managed_arrival=proof(13);const auto managed_key=key(managed_arrival);
    CHECK(publish(managed_arrival)&&managed_route.seal(managed_arrival,final_witness)&&managed_route.departed(true));
    CHECK(managed_route.pin_input(managed_arrival.slot.c_str())==managed_arrival.image);
    CHECK(managed_route.load_input(managed_arrival.slot.c_str(),managed_arrival.image->bytes.data(),managed_arrival.image->bytes.size()));
    CHECK(managed_route.loaded({to,world,campaign,managed_key,0,42,99},[](const auto&,const auto&){return true;}));
    CHECK(managed_route.completed_reader()&&!managed_route.requires_reader(managed_arrival.slot.c_str()));
    auto managed_writer=managed_route.follow_writer(fresh,managed_key,904,[](const auto&,const auto&){return true;});
    CHECK(managed_writer);const auto actual_capture=managed_writer->take(fresh,managed_key);
    CHECK(actual_capture&&actual_capture->members.size()==1&&actual_capture->members.front().state==current);
    CHECK(managed_writer->enter(managed_writer->slot().c_str(),fresh,managed_key));
    const auto actual_writer_image=image(14);
    const p::CheckpointKey new_managed{managed_key.level,actual_writer_image->receipt,actual_writer_image->bytes.size()};
    CHECK(managed_store.seal_checkpoint(to,campaign,new_managed,actual_capture->members).status==p::Status::created);
    const auto restored=managed_store.load_checkpoint(to,campaign,new_managed);
    CHECK(pending_inventory::exact_group(restored,*c,true)&&restored.members.front().state==current);
    managed_supply::Handoff returning,rollback; lifetime::Owner new_owner,rollback_owner;
    const managed_supply::Source actual_source{to,campaign,new_managed,restored.members.front()};
    CHECK(returning.acquire(actual_source,new_owner.mark())==current);
    CHECK(returning.retire(new_owner.mark(),current));
    CHECK(!returning.acquire(previous_custody,rollback_owner.mark())); // never reinterpret a live same-baseline rejoin as rollback
    const auto prior_managed=managed_store.load_checkpoint(from,campaign,old_managed);
    CHECK(pending_inventory::exact_group(prior_managed,*c,true)&&prior_managed.members.front().state==previous_managed);
    CHECK(rollback.acquire(previous_custody,rollback_owner.mark())==previous_managed); // actual separate loaded-world owner
    CHECK(managed_store.join(*c,p::Arrival::returning).record->state==initial.record->state); // no starter/profile rewriting
    std::cout<<"PRIVATE_ROUTE_MANAGED_V8_OK whole exact retired private Echo, worn jacket, active PM, physiology and survival flags through arrival and historical rollback\n";
    std::cout<<"PRIVATE_ROUTE_RUN_OK exact source freeze to stock proof seal, one loaded-route writer; failed/rollback route never reuses ticket\n";
    std::cout<<"PRIVATE_ROUTE_FOLLOW_EXPORT_OK exact arrival bytes, fresh owner, one capture/one exclusive writer and unchanged personal groups\n";
}
