#include "managed_world_drop.hpp"
#include <iostream>
using namespace oxrmp;
namespace p=managed_supply::world_pickup;
#define CHECK(x) do{if(!(x)){std::cerr<<"managed world pickup "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    p::Journal j;int scene{},server{},registry{},object{},entity{},other{};
    lifetime::Owner bag,placement,wrong;
    const auto now=p::Clock::now();
    const p::Key source{&scene,&server,&registry,&object,&entity,73,4,bag.mark()};
    CHECK(j.retirement_activity(bag.mark(),now)==false);
    auto key=j.begin(source,placement.mark(),now);CHECK(key&&j.blocked()&&!j.begin(source,placement.mark(),now));
    CHECK(j.retirement_activity(bag.mark(),now)==true&&!j.retirement_activity(wrong.mark(),now));
    CHECK(!j.retirement_activity(bag.mark(),now+std::chrono::seconds(9))&&j.blocked());
    CHECK(!j.claim(*key,bag.mark(),now)&&!j.complete_removal(*key,true,now));
    j.removing(&other,73);j.removing(&registry,72);
    CHECK(!j.server_returned(*key,true,now)&&j.state(*key,now)==p::Status::recovery&&j.blocked());
    CHECK(!j.retirement_activity(bag.mark(),now));
    j.reset_world();auto first=j.begin(source,placement.mark(),now);CHECK(first&&!p::same(*first,*key));
    j.removing(&registry,73);CHECK(j.server_returned(*first,true,now));
    CHECK(!j.complete_removal(*first,true,now)); // mere absence without actual native client destruction is NOT a receipt
    j.destroying(&scene,73,&object);CHECK(!j.complete_removal(*first,false,now));
    CHECK(j.complete_removal(*first,true,now)&&!j.claim(*first,wrong.mark(),now));
    CHECK(j.claim(*first,bag.mark(),now)&&!j.claim(*first,bag.mark(),now));
    CHECK(j.credited(*first,now)&&!j.credited(*first,now)&&!j.blocked());
    auto second=j.begin(source,placement.mark(),now);CHECK(second);
    j.parent_changing(&scene,73);j.removing(&registry,73);CHECK(!j.server_returned(*second,true,now)&&j.blocked());
    j.reset_world();second=j.begin(source,placement.mark(),now);CHECK(second);
    j.removing(&registry,73);CHECK(j.server_returned(*second,true,now));j.destroying(&scene,73,&other);
    CHECK(j.state(*second,now)==p::Status::recovery&&!j.complete_removal(*second,true,now));
    j.reset_world();second=j.begin(source,placement.mark(),now);CHECK(second);j.removing(&registry,73);CHECK(j.server_returned(*second,true,now));
    CHECK(j.state(*second,now+std::chrono::seconds(8))==p::Status::recovery&&j.blocked());
    j.reset_world();auto bandage=source;bandage.kind=personal::Kind::bandage;second=j.begin(bandage,placement.mark(),now);CHECK(second);
    auto wrong_kind=*second;wrong_kind.kind=personal::Kind::medkit;CHECK(!p::same(*second,wrong_kind)&&!j.claim(wrong_kind,bag.mark(),now));
    j.removing(&registry,73);CHECK(j.server_returned(*second,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*second,true,now)&&!j.claim(wrong_kind,bag.mark(),now)&&j.claim(*second,bag.mark(),now)&&j.credited(*second,now));
    auto antirad=source;antirad.kind=personal::Kind::antirad;
    second=j.begin(antirad,placement.mark(),now);CHECK(second);
    auto stale_bandage=*second;stale_bandage.kind=personal::Kind::bandage;
    j.removing(&registry,73);CHECK(j.server_returned(*second,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*second,true,now)&&!j.claim(stale_bandage,bag.mark(),now)&&j.claim(*second,bag.mark(),now)&&j.credited(*second,now));
    for(const auto kind:{personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
        auto food=source;food.kind=kind;second=j.begin(food,placement.mark(),now);CHECK(second);
        auto wrong=*second;wrong.kind=personal::Kind::antirad;
        j.removing(&registry,73);CHECK(j.server_returned(*second,true,now));j.destroying(&scene,73,&object);
        CHECK(j.complete_removal(*second,true,now)&&!j.claim(wrong,bag.mark(),now)&&j.claim(*second,bag.mark(),now)&&j.credited(*second,now));
    }
    auto false_alias=source;false_alias.cop_gear_alias=true;CHECK(!j.begin(false_alias,placement.mark(),now));
    // The true original script-wrapped source cannot be reinterpreted as a
    // plain direct CSE after removal, or boxed as an ordinary consumable.
    for(const auto kind:{personal::Kind::jacket,personal::Kind::echo}){
        auto gear=source;gear.kind=kind;gear.cop_gear_alias=true;
        auto held=j.begin(gear,placement.mark(),now);CHECK(held&&held->cop_gear_alias);
        auto direct=*held;direct.cop_gear_alias=false;CHECK(!p::same(*held,direct));
        j.removing(&registry,73);CHECK(j.server_returned(*held,true,now));j.destroying(&scene,73,&object);
        CHECK(j.complete_removal(*held,true,now)&&!j.claim(direct,bag.mark(),now)&&!j.claim(*held,wrong.mark(),now));
        CHECK(j.claim(*held,bag.mark(),now)&&j.credited(*held,now)&&!j.credited(*held,now));
    }
    // Actual anomaly binder settlement has separate irreversible pre-take
    // and post-destruction edges. Native CSE absence alone never grants it.
    int anomaly_ids[10]{};p::AnomalySource anomaly{&anomaly_ids[0],&anomaly_ids[1],&anomaly_ids[2],&anomaly_ids[3],
        &anomaly_ids[4],&anomaly_ids[5],&anomaly_ids[6],&anomaly_ids[7],&anomaly_ids[8],&anomaly_ids[9],81,123,{{73,0,"ordinary_path"},{89,1,"remaining_path"}}};
    int scanner_rows[6]{};p::AnomalyPda initial_pda{&scanner_rows[0],{&scanner_rows[1],&scanner_rows[2],&scanner_rows[3],&scanner_rows[4],&scanner_rows[5]},p::PdaLevel::jupiter,false,0,0,0};
    CHECK(p::valid(initial_pda));anomaly.pda=initial_pda;
    auto active_pda=initial_pda;active_pda.scanner_reward=true;active_pda.placed=5;active_pda.desired=5;CHECK(p::valid(active_pda)); // active rows require an exact complete map/zone cohort
    active_pda.level=p::PdaLevel::pripyat;CHECK(p::valid(active_pda));auto wrong_projection=active_pda;wrong_projection.desired=4;CHECK(!p::valid(wrong_projection));
    auto one_scanner=initial_pda;one_scanner.scanner_reward=true;one_scanner.placed=1;one_scanner.desired=1;
    CHECK(p::valid(one_scanner));auto map_anomaly=anomaly;map_anomaly.pda=one_scanner;CHECK(!p::valid(map_anomaly,73));
    int map_ids[12]{};p::AnomalyMap native_map;native_map.manager=&map_ids[0];native_map.registry=&map_ids[1];native_map.task_rows=&map_ids[2];
    native_map.entity=&map_ids[3];native_map.marker=&map_ids[4];native_map.recipe=&map_ids[5];native_map.story_registry=&map_ids[6];native_map.object=91;native_map.hint="original localized hint";
    native_map.roster.push_back({native_map.marker,native_map.object,"primary_object","",true,false,false});
    native_map.tasks.push_back({&map_ids[7],0,nullptr});CHECK(p::valid(native_map));
    p::ScannerZone selected_zone{&map_ids[8],"actual_anomaly",anomaly.zone_object,anomaly.zone_entity,anomaly.binder,anomaly.fields,
        anomaly.local_ways,anomaly.local_points,anomaly.zone,anomaly.spawned,{{anomaly.roster[1],&map_ids[9],"remaining_art"}}};
    map_anomaly.scanners.push_back({0,selected_zone,native_map});CHECK(p::valid(map_anomaly,73));
    auto missing_row=map_anomaly;missing_row.pda->placed=5;missing_row.pda->desired=5;CHECK(!p::valid(missing_row,73));
    auto missing_marker=native_map;missing_marker.object=92;missing_marker.entity=&map_ids[10];missing_marker.marker=nullptr;
    CHECK(p::valid(missing_marker));p::ScannerZone absent_zone{&map_ids[8],"other_anomaly"};CHECK(p::valid(absent_zone,73));
    auto multiple=missing_row;multiple.scanners.push_back({2,absent_zone,missing_marker});CHECK(p::valid(multiple,73));
    auto duplicate_target=multiple;duplicate_target.scanners.back().map.object=native_map.object;CHECK(!p::valid(duplicate_target,73));
    auto swapped=multiple;std::swap(swapped.scanners[0],swapped.scanners[1]);CHECK(!p::valid(swapped,73));
    auto changed_roster=multiple;changed_roster.scanners.back().map.roster.clear();CHECK(!p::valid(changed_roster,73));
    auto stale_absent=multiple;stale_absent.scanners.back().zone.binder=&map_ids[11];CHECK(!p::valid(stale_absent,73));
    auto bad_projection=multiple;bad_projection.scanners.front().zone.remaining.clear();CHECK(!p::valid(bad_projection,73));
    auto unordered=multiple;unordered.pda->order={2,0,1,3,4};std::swap(unordered.scanners[0],unordered.scanners[1]);CHECK(p::valid(unordered,73));
    auto task_owned=native_map;task_owned.tasks.front().marker=native_map.marker;CHECK(!p::valid(task_owned));
    auto duplicate_marker=native_map;duplicate_marker.roster.push_back(native_map.roster.front());CHECK(!p::valid(duplicate_marker));
    auto scripted_marker=native_map;scripted_marker.roster.front().owner="unrelated_task";CHECK(!p::valid(scripted_marker));
    CHECK(p::valid(anomaly,73));auto duplicate_path=anomaly;duplicate_path.roster[1].id=73;CHECK(!p::valid(duplicate_path,73));
    auto managed_art=source;managed_art.kind=personal::Kind::medusa;managed_art.anomaly=std::make_shared<const p::AnomalySource>(anomaly);
    auto fake_kind=managed_art;fake_kind.kind=personal::Kind::echo;CHECK(!j.begin(fake_kind,placement.mark(),now));
    auto anomaly_key=j.begin(managed_art,placement.mark(),now);CHECK(anomaly_key&&anomaly_key->anomaly);
    j.removing(&registry,73);CHECK(j.state(*anomaly_key,now)==p::Status::recovery);j.reset_world(); // no original count debit witnessed
    anomaly_key=j.begin(managed_art,placement.mark(),now);CHECK(anomaly_key&&j.anomaly_taken(*anomaly_key,true,now));
    j.removing(&registry,81);CHECK(j.state(*anomaly_key,now)==p::Status::recovery);j.reset_world(); // actual zone lost
    anomaly_key=j.begin(managed_art,placement.mark(),now);CHECK(anomaly_key&&j.anomaly_taken(*anomaly_key,true,now));
    j.removing(&registry,73);CHECK(j.server_returned(*anomaly_key,true,now)&&!j.anomaly_removal_ready(*anomaly_key,now));
    j.destroying(&scene,73,&object);CHECK(j.anomaly_removal_ready(*anomaly_key,now)&&!j.complete_removal(*anomaly_key,true,now));
    auto forged_anomaly=*anomaly_key;forged_anomaly.anomaly=std::make_shared<const p::AnomalySource>(anomaly);
    CHECK(!p::same(*anomaly_key,forged_anomaly)&&!j.anomaly_retired(forged_anomaly,true,now));
    CHECK(j.anomaly_retired(*anomaly_key,true,now)&&j.complete_removal(*anomaly_key,true,now)&&j.claim(*anomaly_key,bag.mark(),now)&&j.credited(*anomaly_key,now));
    auto unsupported=source;unsupported.kind=personal::Kind::pm;CHECK(!j.begin(unsupported,placement.mark(),now));
    j.reset_world();second=j.begin(source,placement.mark(),now);CHECK(second);j.registry_gone(&registry);
    CHECK(j.state(*second,now)==p::Status::recovery);j.reset_world();placement.retire();CHECK(!j.begin(source,placement.mark(),now));
    // A real box extraction has a distinct source and an indispensable
    // exact parent detach. Ground pickup cannot substitute for either edge.
    lifetime::Owner new_placement;int box_object{},box_entity{};
    auto box=source;box.box=p::Box{&box_object,&box_entity,91,5};
    CHECK(!j.begin(box,new_placement.mark(),now)&&!j.begin_box(source,now));
    // Legacy ordinary box extraction admits the six pristine supplies;
    // new native source-qualified gear uses the same exclusive journal.
    for(const auto kind:{personal::Kind::antirad,personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
        auto supply_box=box;supply_box.kind=kind;
        auto receipt=j.begin_box(supply_box,now);CHECK(receipt&&receipt->kind==kind&&receipt->box);
        j.removing(&registry,73);CHECK(j.server_returned(*receipt,true,now));
        CHECK(j.box_detach(*receipt,true,now));j.destroying(&scene,73,&object);
        CHECK(j.complete_removal(*receipt,true,now)&&j.claim(*receipt,bag.mark(),now)&&j.credited(*receipt,now));
    }
    auto unsupported_box=box;unsupported_box.kind=personal::Kind::jacket;CHECK(!j.begin_box(unsupported_box,now));
    unsupported_box.kind=personal::Kind::pm;CHECK(!j.begin_box(unsupported_box,now));
    for(const auto kind:{personal::Kind::echo,personal::Kind::jacket,personal::Kind::medusa}){
        auto gear=box;gear.kind=kind;
        if(kind==personal::Kind::jacket)gear.outfit=personal::OutfitSection::sunrise;
        gear.cop_gear_alias=kind!=personal::Kind::medusa;
        CHECK(p::native_box_supported(kind)&&!managed_supply::world_drop::box_supported(kind));
        CHECK(!j.begin(gear,new_placement.mark(),now)&&!j.begin_corpse_ruck(gear,now)&&!j.begin_host_ruck(gear,now));
        auto forged=gear;
        if(kind==personal::Kind::jacket)forged.outfit.reset();else forged.outfit=personal::OutfitSection::sunrise;
        CHECK(!j.begin_box(forged,now));
        forged=gear;forged.anomaly=std::make_shared<const p::AnomalySource>(anomaly);CHECK(!j.begin_box(forged,now));
        if(kind==personal::Kind::medusa){forged=gear;forged.cop_gear_alias=true;CHECK(!j.begin_box(forged,now));}
        auto receipt=j.begin_box(gear,now);CHECK(receipt&&receipt->box&&receipt->kind==kind);
        CHECK(!j.claim(*receipt,bag.mark(),now)&&!j.begin_box(gear,now));
        j.removing(&registry,73);CHECK(j.server_returned(*receipt,true,now));
        CHECK(j.box_detach(*receipt,true,now));j.destroying(&scene,73,&object);
        CHECK(j.complete_removal(*receipt,true,now)&&!j.claim(*receipt,wrong.mark(),now));
        CHECK(j.claim(*receipt,bag.mark(),now)&&j.credited(*receipt,now)&&!j.credited(*receipt,now));
    }

    CHECK(managed_supply::world_drop::reviewed_handoff(personal::Kind::antirad)&&managed_supply::world_drop::reviewed_handoff(personal::Kind::bread));
    // Remaining original child identity and lifetime are part of the proof.
    int child_go{},child_cse{},added{};
    auto retained_box=box;retained_box.box->spawned=123;retained_box.box->remaining.resize(1);
    retained_box.box->remaining[0]={&child_go,&child_cse,89,456,personal::Kind::bandage,p::BoxChildState{"bandage",1,5,0x3f800000u,0x3f800000u,{},{}}};
    CHECK(p::valid(*retained_box.box)&&p::retained(*retained_box.box,89));
    // A public source with 256 total rows may yield ONE authorized supply,
    // even though the independent private pack only has 64 ledger rows.
    std::array<int,2*p::stock_box_capacity> dense_objects{};
    auto dense=box;
    for(std::size_t n=0;n+1<p::stock_box_capacity;++n){
        auto child=retained_box.box->remaining.front();
        child.id=static_cast<std::uint16_t>(1000+n);child.object=&dense_objects[2*n];child.entity=&dense_objects[2*n+1];
        dense.box->remaining.push_back(child);
    }
    CHECK(dense.box->remaining.size()>personal::capacity&&p::valid(*dense.box));
    auto dense_fault=dense;dense_fault.box->remaining.back().object=dense_fault.box->remaining.front().entity;
    CHECK(!p::valid(*dense_fault.box)&&!j.begin_box(dense_fault,now));
    dense_fault=dense;auto overflow=dense.box->remaining.back();++overflow.id;
    overflow.object=&dense_objects[dense_objects.size()-2];overflow.entity=&dense_objects.back();
    dense_fault.box->remaining.push_back(overflow);CHECK(!j.begin_box(dense_fault,now));
    auto dense_key=j.begin_box(dense,now);CHECK(dense_key);
    const auto last=dense.box->remaining.back().id;CHECK(p::retained(*dense.box,last));
    j.removing(&registry,last);CHECK(j.state(*dense_key,now)==p::Status::recovery);j.reset_world();
    dense_key=j.begin_box(dense,now);CHECK(dense_key);
    j.removing(&registry,source.id);CHECK(j.server_returned(*dense_key,true,now));
    CHECK(j.box_detach(*dense_key,true,now));j.destroying(&scene,source.id,&object);
    CHECK(j.complete_removal(*dense_key,true,now)&&j.claim(*dense_key,bag.mark(),now)&&j.credited(*dense_key,now));
    CHECK(!j.claim(*dense_key,bag.mark(),now));
    auto forged_box=retained_box;forged_box.box->remaining[0].id=73;CHECK(!j.begin_box(forged_box,now));
    forged_box=retained_box;forged_box.box->remaining[0].kind=personal::Kind::pm;CHECK(!j.begin_box(forged_box,now));
    auto retained_key=j.begin_box(retained_box,now);CHECK(retained_key);
    forged_box=*retained_key;forged_box.box->remaining[0].spawned++;CHECK(!p::same(*retained_key,forged_box));
    j.parent_changing(&scene,99,nullptr,&box_object); // unrelated new child enters the locked exact box
    CHECK(j.state(*retained_key,now)==p::Status::recovery);j.reset_world();
    retained_key=j.begin_box(retained_box,now);CHECK(retained_key);j.removing(&registry,89);
    CHECK(j.state(*retained_key,now)==p::Status::recovery);j.reset_world();
    retained_key=j.begin_box(retained_box,now);CHECK(retained_key);j.destroying(&scene,89,&child_go);
    CHECK(j.state(*retained_key,now)==p::Status::recovery);j.reset_world();
    retained_key=j.begin_box(retained_box,now);CHECK(retained_key);j.parent_changing(&scene,99,&added,nullptr);
    CHECK(j.state(*retained_key,now)==p::Status::pending);j.removing(&registry,73);CHECK(j.server_returned(*retained_key,true,now));
    CHECK(j.box_detach(*retained_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*retained_key,true,now)&&j.claim(*retained_key,bag.mark(),now)&&j.credited(*retained_key,now));
    // Unsupported native child is retained-only, never an action kind.
    int weapon_go{},weapon_cse{};
    auto mixed=retained_box;mixed.box->remaining.resize(2);
    mixed.box->remaining[1]={&weapon_go,&weapon_cse,90,457,personal::Kind{},
        p::BoxChildState{"wpn_unsupported",2,5,0x3f000000u,0x3f000000u,{"upgrade1"},{"upgrade1"}}};
    CHECK(p::valid(*mixed.box)&&p::retained(*mixed.box,90));
    auto invalid_mixed=mixed;invalid_mixed.box->remaining[1].state.reset();
    CHECK(!p::valid(*invalid_mixed.box)&&!j.begin_box(invalid_mixed,now));
    invalid_mixed=mixed;invalid_mixed.kind=personal::Kind{};
    CHECK(!j.begin_box(invalid_mixed,now));
    auto mixed_key=j.begin_box(mixed,now);CHECK(mixed_key);
    invalid_mixed=*mixed_key;invalid_mixed.box->remaining[1].state->condition++;
    CHECK(!p::same(*mixed_key,invalid_mixed));
    invalid_mixed=*mixed_key;invalid_mixed.box->remaining[1].state->local_upgrades.clear();
    CHECK(!p::same(*mixed_key,invalid_mixed));
    invalid_mixed=*mixed_key;invalid_mixed.box->remaining[1].state->stock_counts=std::array<std::uint32_t,4>{{3,8,3,90}};
    CHECK(!p::same(*mixed_key,invalid_mixed));
    j.removing(&registry,90);CHECK(j.state(*mixed_key,now)==p::Status::recovery);j.reset_world();
    mixed_key=j.begin_box(mixed,now);CHECK(mixed_key);
    j.removing(&registry,73);CHECK(j.server_returned(*mixed_key,true,now));
    CHECK(j.box_detach(*mixed_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*mixed_key,true,now)&&j.claim(*mixed_key,bag.mark(),now)&&j.credited(*mixed_key,now));
    auto box_key=j.begin_box(box,now);CHECK(box_key&&j.box_locked(&scene,91,&box_object)&&!j.box_locked(&scene,91,&other));
    auto wrong_box=*box_key;wrong_box.box->graph=7;CHECK(!p::same(*box_key,wrong_box)&&!j.box_detach(wrong_box,true,now));
    j.removing(&registry,73);CHECK(j.server_returned(*box_key,true,now));
    j.destroying(&scene,73,&object);CHECK(!j.complete_removal(*box_key,true,now)&&j.state(*box_key,now)==p::Status::recovery);
    j.reset_world();box_key=j.begin_box(box,now);CHECK(box_key);
    j.removing(&registry,73);CHECK(j.server_returned(*box_key,true,now));
    CHECK(j.box_detach(*box_key,true,now)&&j.detached(*box_key));
    j.destroying(&scene,73,&object);CHECK(j.complete_removal(*box_key,true,now));
    CHECK(j.claim(*box_key,bag.mark(),now)&&j.credited(*box_key,now)&&!j.box_locked(&scene,91,&box_object));
    box_key=j.begin_box(box,now);CHECK(box_key);j.removing(&registry,73);CHECK(j.server_returned(*box_key,true,now));
    CHECK(!j.box_detach(*box_key,false,now)&&j.state(*box_key,now)==p::Status::recovery);j.reset_world();
    box_key=j.begin_box(box,now);CHECK(box_key);j.removing(&registry,91);CHECK(j.state(*box_key,now)==p::Status::recovery);j.reset_world();
    box_key=j.begin_box(box,now);CHECK(box_key);j.removing(&registry,73);CHECK(j.server_returned(*box_key,true,now));
    CHECK(j.box_detach(*box_key,true,now)&&!j.box_detach(*box_key,true,now)&&j.state(*box_key,now)==p::Status::recovery);j.reset_world();
    // Stock actor0 ruck source is a distinct immutable parent roster, not
    // loose ground, a container, or a fabricated recipient item. Credit
    // only after the actual source-parent detach AND local destruction.
    int host_go{},host_cse{};
    p::HostRuck host{&host_go,&host_cse,321,42,42,{{&child_go,&child_cse,89,456,0x3f800000u,0x3f800000u,1,0}}};
    CHECK(p::valid_host_ruck(host)&&p::retained(host,89));
    auto host_source=source;host_source.host_ruck=std::make_shared<const p::HostRuck>(host);
    CHECK(!j.begin(host_source,new_placement.mark(),now)&&!j.begin_box(host_source,now));
    auto fake_host=host_source;fake_host.kind=personal::Kind::pm;CHECK(!j.begin_host_ruck(fake_host,now));
    // All six closed ordinary consumables may use the same actual source
    // journal. Wrong kind cannot claim another item's removal receipt.
    for(auto kind:{personal::Kind::medkit,personal::Kind::bandage,personal::Kind::antirad,
                  personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
        auto one=host_source;one.kind=kind;const auto receipt=j.begin_host_ruck(one,now);
        CHECK(receipt&&receipt->kind==kind);
        auto wrong_kind=*receipt;wrong_kind.kind=kind==personal::Kind::medkit?personal::Kind::bread:personal::Kind::medkit;
        CHECK(!p::same(*receipt,wrong_kind)&&!j.host_detach(wrong_kind,true,now));
        j.removing(&registry,73);CHECK(j.server_returned(*receipt,true,now)&&j.host_detach(*receipt,true,now));
        j.destroying(&scene,73,&object);CHECK(j.complete_removal(*receipt,true,now));
        CHECK(!j.claim(wrong_kind,bag.mark(),now)&&j.claim(*receipt,bag.mark(),now));
        CHECK(j.credited(*receipt,now)&&!j.credited(*receipt,now));
    }
    // Every reviewed stock game item and known reserve box can use the
    // actor0-only menu transaction. These are value/ledger regressions,
    // not proof that a live installation or arbitrary stock class supports it.
    CHECK(managed_supply::pm_recipe::public_auxiliary_default(0)&&managed_supply::pm_recipe::public_auxiliary_default(90));
    CHECK(!managed_supply::pm_recipe::public_auxiliary_default(1)&&!managed_supply::pm_recipe::public_auxiliary_default(91));
    auto typed_host=host;typed_host.remaining[0].stock_counts=std::array<std::uint32_t,4>{{7,15,7,90}};
    auto changed_stock=typed_host;(*changed_stock.remaining[0].stock_counts)[0]++;
    CHECK(!p::same_host_ruck(typed_host,changed_stock));
    const auto recipient=personal::managed_starter();
    for(const auto& spec:native_weapon::private_specs){
        personal::Item row{1,personal::Kind::weapon,1,1000,1};
        row.native_weapon=native_weapon::Record{spec.section,spec.family,spec.slot,spec.ammo,spec.capacity,0,0,false};
        CHECK(personal::exact_pm_condition(row,.8f));
        p::HostTransferItem host_typed_item{row.kind,{},row,{}};
        CHECK(p::valid_host_transfer_item(host_typed_item)&&!p::valid_host_transfer_item({row.kind}));
        auto bad=host_typed_item;bad.weapon->native_weapon->addons=1;CHECK(!p::valid_host_transfer_item(bad));
        auto native_source=host_source;native_source.kind=row.kind;native_source.weapon=row;native_source.cop_gear_alias=true;
        native_source.host_ruck=std::make_shared<const p::HostRuck>(typed_host);
        const auto next=p::project(recipient,native_source);CHECK(next&&next->money==recipient.money&&next->hand==recipient.hand);
        const auto* acquired=p::acquired_weapon(recipient,*next);CHECK(acquired&&acquired->native_weapon==row.native_weapon&&acquired->condition_bits==row.condition_bits&&acquired->rounds==row.rounds);
        CHECK(!j.begin(native_source,new_placement.mark(),now)&&!j.begin_box(native_source,now)&&!j.begin_corpse_ruck(native_source,now));
        const auto receipt=j.begin_host_ruck(native_source,now);CHECK(receipt&&receipt->weapon==native_source.weapon);
        auto stale=*receipt;++stale.weapon->rounds;
        CHECK(!p::same(*receipt,stale)&&!j.host_detach(stale,true,now));
        j.removing(&registry,73);CHECK(j.server_returned(*receipt,true,now)&&j.host_detach(*receipt,true,now));
        j.destroying(&scene,73,&object);CHECK(j.complete_removal(*receipt,true,now)&&!j.claim(stale,bag.mark(),now));
        CHECK(j.claim(*receipt,bag.mark(),now)&&j.credited(*receipt,now)&&!j.credited(*receipt,now));
    }
    for(const auto type:native_weapon::private_cartridges){
        personal::Item row{1,personal::Kind::ammo,3,1000,0};row.native_ammo=type;
        p::HostTransferItem host_typed_item{row.kind,{},{},row};
        CHECK(p::valid_host_transfer_item(host_typed_item)&&!p::valid_host_transfer_item({row.kind}));
        auto bad=host_typed_item;bad.ammo->count=0;CHECK(!p::valid_host_transfer_item(bad));
        bad=host_typed_item;bad.ammo->count=65;CHECK(!p::valid_host_transfer_item(bad));
        auto native_source=host_source;native_source.kind=row.kind;native_source.ammo=row;native_source.cop_gear_alias=true;
        native_source.host_ruck=std::make_shared<const p::HostRuck>(typed_host);
        const auto next=p::project(recipient,native_source);CHECK(next&&next->money==recipient.money&&next->hand==recipient.hand);
        const auto* acquired=p::acquired_ammo(recipient,*next);CHECK(acquired&&acquired->native_ammo==row.native_ammo&&acquired->count==3);
        CHECK(!p::project(*next,native_source)); // never concatenate into duplicate reserve boxes
        const auto receipt=j.begin_host_ruck(native_source,now);CHECK(receipt&&receipt->ammo==native_source.ammo);
        auto stale=*receipt;++stale.ammo->count;
        j.removing(&registry,73);CHECK(j.server_returned(*receipt,true,now)&&j.host_detach(*receipt,true,now));
        j.destroying(&scene,73,&object);CHECK(j.complete_removal(*receipt,true,now)&&!j.claim(stale,bag.mark(),now));
        CHECK(j.claim(*receipt,bag.mark(),now)&&j.credited(*receipt,now)&&!j.credited(*receipt,now));
    }
    // A real native container or dead inventory source is distinct from
    // actor0 and loose public ground. Every closed admitted typed descriptor
    // receives precisely one credit after actual roster removal and detach.
    for(const auto& spec:native_weapon::private_specs){
        personal::Item row{1,personal::Kind::weapon,1,1000,1};
        row.native_weapon=native_weapon::Record{spec.section,spec.family,spec.slot,spec.ammo,spec.capacity,0,0,false};
        CHECK(personal::exact_pm_condition(row,.8f));
        auto typed=box;typed.kind=row.kind;typed.weapon=row;typed.cop_gear_alias=true;
        const auto key=j.begin_box(typed,now);CHECK(key&&key->weapon==typed.weapon);
        auto wrong=*key;++wrong.weapon->rounds;
        CHECK(!j.claim(*key,bag.mark(),now)&&!j.box_detach(wrong,true,now));
        j.removing(&registry,73);CHECK(j.server_returned(*key,true,now)&&j.box_detach(*key,true,now));
        j.destroying(&scene,73,&object);CHECK(j.complete_removal(*key,true,now));
        CHECK(!j.claim(wrong,bag.mark(),now)&&j.claim(*key,bag.mark(),now)&&j.credited(*key,now)&&!j.credited(*key,now));
    }
    for(const auto type:native_weapon::private_cartridges){
        personal::Item row{1,personal::Kind::ammo,3,1000,0};row.native_ammo=type;
        auto typed=box;typed.kind=row.kind;typed.ammo=row;typed.cop_gear_alias=true;
        auto dead=typed_host;dead.parent=103;dead.graph=19;
        typed.box.reset();typed.host_ruck=std::make_shared<const p::HostRuck>(dead);
        const auto key=j.begin_corpse_ruck(typed,now);CHECK(key&&key->ammo==typed.ammo);
        auto wrong=*key;++wrong.ammo->count;
        CHECK(!j.claim(*key,bag.mark(),now)&&!j.host_detach(wrong,true,now));
        j.removing(&registry,73);CHECK(j.server_returned(*key,true,now)&&j.host_detach(*key,true,now));
        j.destroying(&scene,73,&object);CHECK(j.complete_removal(*key,true,now));
        CHECK(!j.claim(wrong,bag.mark(),now)&&j.claim(*key,bag.mark(),now)&&j.credited(*key,now)&&!j.credited(*key,now));
    }
    // Separate actual corpse owner identity, not actor0 and not an
    // inventory_box. Ordinary source cannot claim it as a different parent.
    auto corpse=host;corpse.parent=103;corpse.graph=19;
    auto corpse_source=host_source;corpse_source.host_ruck=std::make_shared<const p::HostRuck>(corpse);
    CHECK(!j.begin_host_ruck(corpse_source,now)&&!j.begin_corpse_ruck(host_source,now)&&!j.begin_box(corpse_source,now));
    // Original loot availability preserves all retained placements.
    // The host-side source census also retains other actual belt/slot
    // children. A changed placement cannot acknowledge another removal.
    {
        auto retained_slot=corpse;
        retained_slot.remaining.front().place=1;retained_slot.remaining.front().slot=2;
        auto retained_placement=retained_slot;
        retained_placement.remaining.front().place=2; // useful belt instead
        CHECK(!p::same_host_ruck(retained_slot,retained_placement));
        retained_placement=retained_slot;retained_placement.remaining.front().slot=3;
        CHECK(!p::same_host_ruck(retained_slot,retained_placement));
        auto selected=corpse_source;selected.host_ruck=std::make_shared<const p::HostRuck>(retained_slot);
        const auto key=j.begin_corpse_ruck(selected,now);CHECK(key);
        j.removing(&registry,73);CHECK(j.server_returned(*key,true,now));
        auto forged_placement=*key;forged_placement.host_ruck=std::make_shared<const p::HostRuck>(retained_placement);
        CHECK(!j.host_detach(forged_placement,true,now));
        CHECK(j.host_detach(*key,true,now));j.destroying(&scene,73,&object);
        CHECK(j.complete_removal(*key,true,now)&&j.claim(*key,bag.mark(),now)&&j.credited(*key,now)&&!j.credited(*key,now));
    }
    auto corpse_key=j.begin_corpse_ruck(corpse_source,now);CHECK(corpse_key&&j.corpse_locked(&scene,103,&host_go));
    CHECK(!j.corpse_locked(&scene,104,&host_go)&&!j.corpse_locked(&scene,103,&object));
    // A formerly unknown native child entering or leaving this canonical
    // corpse would not match an old retained ID, but must fault by parent.
    j.parent_changing(&scene,999,nullptr,&host_go);CHECK(j.state(*corpse_key,now)==p::Status::recovery);j.reset_world();
    corpse_key=j.begin_corpse_ruck(corpse_source,now);CHECK(corpse_key);
    j.parent_changing(&scene,999,&host_go,nullptr);CHECK(j.state(*corpse_key,now)==p::Status::recovery);j.reset_world();
    corpse_key=j.begin_corpse_ruck(corpse_source,now);CHECK(corpse_key);
    j.parent_changing(&scene,999,&object,&added);CHECK(j.state(*corpse_key,now)==p::Status::pending);
    j.removing(&registry,103);CHECK(j.state(*corpse_key,now)==p::Status::recovery);j.reset_world();
    corpse_key=j.begin_corpse_ruck(corpse_source,now);CHECK(corpse_key);j.removing(&registry,73);CHECK(j.server_returned(*corpse_key,true,now));
    CHECK(j.host_detach(*corpse_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*corpse_key,true,now)&&j.claim(*corpse_key,bag.mark(),now)&&j.credited(*corpse_key,now));
    CHECK(!j.corpse_locked(&scene,103,&host_go));
    auto echo_corpse=corpse_source;echo_corpse.kind=personal::Kind::echo;echo_corpse.cop_gear_alias=true;
    CHECK(!j.begin_host_ruck(echo_corpse,now)&&!j.begin_box(echo_corpse,now));
    auto false_gear=echo_corpse;false_gear.kind=personal::Kind::jacket;CHECK(!j.begin_corpse_ruck(false_gear,now));
    const auto echo_corpse_key=j.begin_corpse_ruck(echo_corpse,now);CHECK(echo_corpse_key);
    j.removing(&registry,73);CHECK(j.server_returned(*echo_corpse_key,true,now));
    CHECK(j.host_detach(*echo_corpse_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*echo_corpse_key,true,now)&&j.claim(*echo_corpse_key,bag.mark(),now)&&j.credited(*echo_corpse_key,now));

    // A separate actor0 menu lane accepts the exact single passive Echo,
    // never a pseudo ordinary box or the corpse parent's receipt.
    auto echo_host=host_source;echo_host.kind=personal::Kind::echo;echo_host.cop_gear_alias=true;
    CHECK(!j.begin_corpse_ruck(echo_host,now)&&!j.begin_box(echo_host,now));
    const auto host_echo_key=j.begin_host_ruck(echo_host,now);CHECK(host_echo_key&&j.blocked());
    j.removing(&registry,73);CHECK(j.server_returned(*host_echo_key,true,now));
    CHECK(j.host_detach(*host_echo_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*host_echo_key,true,now)&&j.claim(*host_echo_key,bag.mark(),now)&&j.credited(*host_echo_key,now));
    auto medusa_host=host_source;medusa_host.kind=personal::Kind::medusa;
    auto wrong_host_medusa=medusa_host;wrong_host_medusa.cop_gear_alias=true;
    CHECK(!j.begin_host_ruck(wrong_host_medusa,now)&&!j.begin_corpse_ruck(medusa_host,now)&&!j.begin_box(medusa_host,now));
    const auto host_medusa_key=j.begin_host_ruck(medusa_host,now);CHECK(host_medusa_key&&j.blocked());
    j.removing(&registry,73);CHECK(j.server_returned(*host_medusa_key,true,now));
    CHECK(j.host_detach(*host_medusa_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*host_medusa_key,true,now)&&j.claim(*host_medusa_key,bag.mark(),now)&&j.credited(*host_medusa_key,now));
    auto sunrise_host=host_source;sunrise_host.kind=personal::Kind::jacket;sunrise_host.cop_gear_alias=true;
    // Exact host source now permits the original novice section as well.
    // The local provider chooses this from the selected physical item.
    auto invalid_host_outfit=sunrise_host;invalid_host_outfit.outfit=static_cast<personal::OutfitSection>(2);
    CHECK(!j.begin_host_ruck(invalid_host_outfit,now));
    invalid_host_outfit.kind=personal::Kind::echo;invalid_host_outfit.outfit=personal::OutfitSection::sunrise;
    CHECK(!j.begin_host_ruck(invalid_host_outfit,now));
    const auto host_novice_key=j.begin_host_ruck(sunrise_host,now);CHECK(host_novice_key&&!host_novice_key->outfit);
    auto stale_outfit=*host_novice_key;stale_outfit.outfit=personal::OutfitSection::sunrise;
    CHECK(!p::same(*host_novice_key,stale_outfit));
    j.removing(&registry,73);CHECK(j.server_returned(*host_novice_key,true,now));
    CHECK(j.host_detach(*host_novice_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*host_novice_key,true,now)&&!j.claim(stale_outfit,bag.mark(),now));
    CHECK(j.claim(*host_novice_key,bag.mark(),now)&&j.credited(*host_novice_key,now));
    CHECK(!j.claim(*host_novice_key,bag.mark(),now));
    sunrise_host.outfit=personal::OutfitSection::sunrise;
    CHECK(!j.begin_corpse_ruck(sunrise_host,now)&&!j.begin_box(sunrise_host,now));
    const auto host_sunrise_key=j.begin_host_ruck(sunrise_host,now);CHECK(host_sunrise_key&&j.blocked());
    j.removing(&registry,73);CHECK(j.server_returned(*host_sunrise_key,true,now));
    CHECK(j.host_detach(*host_sunrise_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*host_sunrise_key,true,now)&&j.claim(*host_sunrise_key,bag.mark(),now)&&j.credited(*host_sunrise_key,now));
    auto sunrise_corpse=echo_corpse;sunrise_corpse.kind=personal::Kind::jacket;sunrise_corpse.outfit=personal::OutfitSection::sunrise;
    CHECK(!j.begin_host_ruck(sunrise_corpse,now)&&!j.begin_box(sunrise_corpse,now));
    const auto sunrise_corpse_key=j.begin_corpse_ruck(sunrise_corpse,now);CHECK(sunrise_corpse_key);
    j.removing(&registry,73);CHECK(j.server_returned(*sunrise_corpse_key,true,now));
    CHECK(j.host_detach(*sunrise_corpse_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*sunrise_corpse_key,true,now)&&j.claim(*sunrise_corpse_key,bag.mark(),now)&&j.credited(*sunrise_corpse_key,now));
    auto medusa_corpse=corpse_source;medusa_corpse.kind=personal::Kind::medusa;
    CHECK(!j.begin_host_ruck(medusa_corpse,now)&&!j.begin_box(medusa_corpse,now));
    auto fake_medusa=medusa_corpse;fake_medusa.cop_gear_alias=true;CHECK(!j.begin_corpse_ruck(fake_medusa,now));
    const auto medusa_corpse_key=j.begin_corpse_ruck(medusa_corpse,now);CHECK(medusa_corpse_key);
    j.removing(&registry,73);CHECK(j.server_returned(*medusa_corpse_key,true,now));
    CHECK(j.host_detach(*medusa_corpse_key,true,now));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*medusa_corpse_key,true,now)&&j.claim(*medusa_corpse_key,bag.mark(),now)&&j.credited(*medusa_corpse_key,now));
    auto host_with_selected=host;host_with_selected.remaining[0].id=73;
    fake_host=host_source;fake_host.host_ruck=std::make_shared<const p::HostRuck>(host_with_selected);CHECK(!j.begin_host_ruck(fake_host,now));
    auto host_key=j.begin_host_ruck(host_source,now);CHECK(host_key&&j.blocked()&&j.pending_host_ruck(&scene,73));
    j.removing(&registry,73);CHECK(j.server_returned(*host_key,true,now));
    CHECK(!j.box_detach(*host_key,true,now)&&j.state(*host_key,now)==p::Status::recovery);j.reset_world();
    host_key=j.begin_host_ruck(host_source,now);CHECK(host_key);j.removing(&registry,73);CHECK(j.server_returned(*host_key,true,now));
    j.destroying(&scene,73,&object);CHECK(j.state(*host_key,now)==p::Status::recovery&&!j.complete_removal(*host_key,true,now));j.reset_world();
    host_key=j.begin_host_ruck(host_source,now);CHECK(host_key);
    j.parent_changing(&scene,999,nullptr,&host_go);CHECK(j.state(*host_key,now)==p::Status::recovery);j.reset_world();
    host_key=j.begin_host_ruck(host_source,now);CHECK(host_key);j.parent_changing(&scene,89);CHECK(j.state(*host_key,now)==p::Status::recovery);j.reset_world();
    host_key=j.begin_host_ruck(host_source,now);CHECK(host_key);j.removing(&registry,73);CHECK(j.server_returned(*host_key,true,now));
    auto replaced_host=*host_key;replaced_host.host_ruck=std::make_shared<const p::HostRuck>(host);
    CHECK(!p::same(*host_key,replaced_host)&&!j.host_detach(replaced_host,true,now));
    CHECK(j.host_detach(*host_key,true,now)&&j.host_detached(*host_key));j.destroying(&scene,73,&object);
    CHECK(j.complete_removal(*host_key,true,now)&&!j.claim(*host_key,wrong.mark(),now)&&j.claim(*host_key,bag.mark(),now));
    CHECK(j.credited(*host_key,now)&&!j.credited(*host_key,now)&&!j.blocked());
        auto before=personal::managed_starter();auto after=p::project(before);CHECK(after&&after->items[0].id==3&&after->items[0].count==2&&after->money==before.money&&after->health==before.health);
    before.items.erase(before.items.begin());after=p::project(before);CHECK(after&&after->items.front().kind==personal::Kind::medkit&&after->items.front().id==1&&before.items.front().id==4);
    before.items={{3,personal::Kind::medkit,64,1000,0}};CHECK(!p::project(before));
    auto starter=personal::managed_starter();auto supplies=p::project(starter,personal::Kind::bandage);CHECK(supplies&&supplies->items[0]==starter.items[0]&&supplies->items[1].id==4&&supplies->items[1].count==3);
    const auto medicine=p::project(starter,personal::Kind::antirad);CHECK(medicine&&medicine->money==starter.money&&medicine->health==starter.health&&medicine->hand==starter.hand);
    const auto medicine_receipt=managed_supply::world_drop::actual_receipt(p::Status::applied,*medicine);
    CHECK(medicine_receipt.antirads_known&&medicine_receipt.antirads==managed_supply::world_drop::count_kind(starter,personal::Kind::antirad)+1);
    // Distinct exact ordinary food rows. Actual pickup preserves logical
    // stack and every unrelated asset and produces a closed count readback.
    const auto bread=p::project(starter,personal::Kind::bread);CHECK(bread&&bread->items.back().id==5&&bread->items.back().count==2);
    const auto sausage=p::project(*bread,personal::Kind::sausage);CHECK(sausage);
    const auto food=p::project(*sausage,personal::Kind::tin);CHECK(food&&food->money==starter.money&&food->health==starter.health&&food->hand==starter.hand);
    const auto foods=managed_supply::world_drop::actual_receipt(p::Status::applied,*food);
    CHECK(foods.foods_known&&foods.foods[0]==2&&foods.foods[1]==1&&foods.foods[2]==1);
    const auto pickup_receipt=managed_supply::world_drop::movement_receipt(*food,personal::Kind::tin,0,false);
    CHECK(pickup_receipt.status==p::Status::applied&&pickup_receipt.moved_kind==personal::Kind::tin&&!pickup_receipt.moved_drop&&pickup_receipt.moved_before==0&&!pickup_receipt.moved_box);
    CHECK(managed_supply::world_drop::movement_receipt(*food,personal::Kind::tin,1,false).status==p::Status::recovery);
    for(const auto kind:{personal::Kind::antirad,personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
        const auto initial=managed_supply::world_drop::count_kind(starter,kind);
        const auto picked=p::project(starter,kind);CHECK(picked);
        const auto boxed=managed_supply::world_drop::movement_receipt(*picked,kind,initial,false,true);
        const auto ground=managed_supply::world_drop::movement_receipt(*picked,kind,initial,false);
        CHECK(boxed.status==p::Status::applied&&boxed.moved_box&&boxed.moved_kind==kind&&boxed.moved_before==initial&&!boxed.moved_drop);
        CHECK(ground.status==p::Status::applied&&!ground.moved_box&&ground.moved_kind==kind&&ground.moved_before==initial);
        CHECK(managed_supply::world_drop::movement_receipt(*picked,kind,initial+1,false,true).status==p::Status::recovery);
        CHECK(managed_supply::world_drop::movement_receipt(starter,kind,initial+1,true,true).status==p::Status::recovery);
    }
    const auto drop_receipt=managed_supply::world_drop::movement_receipt(*bread,personal::Kind::bread,3,true);
    CHECK(drop_receipt.status==p::Status::applied&&drop_receipt.moved_kind==personal::Kind::bread&&drop_receipt.moved_drop&&drop_receipt.moved_before==3);
    CHECK(managed_supply::world_drop::movement_receipt(*bread,personal::Kind::bread,2,true).status==p::Status::recovery);
    {
        const personal::Item borrowed_novice{63,personal::Kind::jacket,1,1000,0};
        const auto gifted=p::project_gift(starter,borrowed_novice);CHECK(gifted);
        const auto received=std::find_if(gifted->items.begin(),gifted->items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});
        CHECK(received!=gifted->items.end()&&received->id!=borrowed_novice.id);
        auto expected_novice=borrowed_novice;expected_novice.id=received->id;CHECK(*received==expected_novice);
        CHECK(!p::project_gift(*gifted,borrowed_novice));
        auto used_sunrise=borrowed_novice;used_sunrise.native_outfit=personal::OutfitSection::sunrise;
        CHECK(personal::exact_jacket_condition(used_sunrise,.713f));
        const auto gifted_sunrise=p::project_gift(starter,used_sunrise);CHECK(gifted_sunrise);
        const auto arrived=std::find_if(gifted_sunrise->items.begin(),gifted_sunrise->items.end(),[](const auto& row){return row.kind==personal::Kind::jacket;});
        CHECK(arrived!=gifted_sunrise->items.end());auto expected_sunrise=used_sunrise;expected_sunrise.id=arrived->id;
        CHECK(*arrived==expected_sunrise&&gifted_sunrise->health==starter.health&&gifted_sunrise->money==starter.money&&!gifted_sunrise->outfit);
        CHECK(!p::project_gift(*gifted_sunrise,borrowed_novice));
        used_sunrise.condition_bits.reset();CHECK(!p::project_gift(starter,used_sunrise));
    }
    // All supported stock carriers transfer as one passive exact row,
    // never merge with an existing identical section or replace another.
    for(const auto& spec:native_weapon::private_specs){
        personal::Item weapon{63,personal::Kind::weapon,1,1000,1};
        weapon.native_weapon=native_weapon::Record{spec.section,spec.family,spec.slot,spec.ammo,spec.capacity,0,0,false};
        CHECK(personal::exact_pm_condition(weapon,.7125f));
        auto sender=starter;sender.money=7;sender.items.push_back(weapon);
        auto receiver=starter;receiver.money=19;
        const auto initial=p::project_gift(receiver,weapon);CHECK(initial);
        receiver=*initial; // recipient already owns another of the same kind
        const auto source_after=p::debit_private_stock_gift(sender,weapon.id);
        CHECK(source_after&&source_after->items==starter.items&&source_after->money==sender.money);
        const auto target_after=p::project_gift(receiver,weapon);CHECK(target_after&&target_after->money==receiver.money);
        const auto* arrived=p::received_private_stock_gift(receiver,*target_after,weapon);CHECK(arrived&&arrived->id!=initial->items.front().id&&arrived->id!=weapon.id);
        auto exact=weapon;exact.id=arrived->id;CHECK(*arrived==exact);
        auto active=sender;active.hand=weapon.id;CHECK(!p::debit_private_stock_gift(active,weapon.id));
        auto forged=weapon;forged.native_weapon->addons=1;CHECK(!p::project_gift(receiver,forged));
        auto altered=*target_after;auto changed=std::find_if(altered.items.begin(),altered.items.end(),[&](const auto& row){return row.id==arrived->id;});
        CHECK(changed!=altered.items.end());++changed->rounds;
        CHECK(!p::received_private_stock_gift(receiver,altered,weapon));
    }
    // Reserve gift moves one real box and EVERY contained cartridge.
    // The existing one-box-per-section rule rejects an independent
    // target box instead of silently merging or doubling either native unit.
    for(const auto type:native_weapon::private_cartridges){
        personal::Item box{63,personal::Kind::ammo,7,1000,0};box.native_ammo=type;
        auto sender=starter;sender.items.push_back(box);sender.money=9;
        auto receiver=starter;receiver.money=23;
        const auto source_after=p::debit_private_stock_gift(sender,box.id);
        CHECK(source_after&&source_after->items==starter.items&&source_after->money==sender.money);
        const auto target_after=p::project_gift(receiver,box);CHECK(target_after&&target_after->money==receiver.money);
        const auto* arrived=p::received_private_stock_gift(receiver,*target_after,box);
        CHECK(arrived&&arrived->count==7&&arrived->native_ammo==box.native_ammo);
        CHECK(!p::project_gift(*target_after,box)); // no duplicate same type
        auto altered=*target_after;--altered.items.front().count;
        CHECK(!p::received_private_stock_gift(receiver,altered,box));
    }
    {
        const personal::Item legacy_pm{63,personal::Kind::pm,1,627,5},legacy_box{62,personal::Kind::ammo9x18,19,1000,0};
        auto sender=starter;sender.items.push_back(legacy_box);sender.items.push_back(legacy_pm);
        const auto source_after=p::debit_private_stock_gift(sender,legacy_box.id);
        CHECK(source_after&&source_after->items.back()==legacy_pm);
        const auto received_box=p::project_gift(starter,legacy_box);CHECK(received_box&&!p::project_gift(*received_box,legacy_box));
        const auto received_pm=p::project_gift(*received_box,legacy_pm);CHECK(received_pm&&!p::project_gift(*received_pm,legacy_pm));
        const auto* arrived=p::received_private_stock_gift(*received_box,*received_pm,legacy_pm);
        CHECK(arrived&&!arrived->condition_bits&&arrived->condition==627&&arrived->rounds==5);
        auto foreign_box=legacy_box;foreign_box.kind=personal::Kind::ammo;foreign_box.native_ammo=native_weapon::Ammo::fmj9x18;
        CHECK(!p::project_gift(*received_pm,foreign_box));
    }
    // Equipped private pair: value projection is independent of every
    // retained native slot, and only the selected real child may move.
    {
        auto source=personal::managed_armed_starter();
        source.money=51;source.wounds=managed_wound::Snapshot{};
        source.metabolism=managed_metabolism::capture(.5f,.5f,.6f,.7f);
        source.psy_health_bits=managed_metabolism::one;
        personal::Item jacket{11,personal::Kind::jacket,1,1000,0};
        jacket.native_outfit=personal::OutfitSection::sunrise;CHECK(personal::exact_jacket_condition(jacket,.75f));
        source.items.push_back(jacket);source.items.push_back({12,personal::Kind::medusa,1,1000,0});
        source.outfit=11;source.belt=12;source.hand=1;
        source.native_worn=personal::NativeWornOutfit{11,*jacket.condition_bits,11,22,33,44,55};
        const auto clock=managed_medusa_belt::advance(managed_medusa_belt::Clock{},.05f,managed_medusa_belt::stock_rate);
        CHECK(clock);source.medusa_clock=clock->next;
        CHECK(pending_inventory::managed_worn_checkpoint_state(source));
        CHECK(!p::debit_private_gift(source,source.outfit));
        CHECK(!p::debit_private_gift(source,source.belt));
        CHECK(!p::debit_private_gift(source,source.hand));
        auto absent=source;absent.native_worn.reset();CHECK(!p::debit_private_gift(absent,4));
        auto other=source;other.money=103;other.hand=0;
        for(const auto kind:{personal::Kind::medkit,personal::Kind::bandage,personal::Kind::antirad,
            personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
            const auto one=p::project_gift(source,personal::Item{63,kind,1,1000,0});CHECK(one);
            const auto selected=std::find_if(one->items.begin(),one->items.end(),[&](const auto& row){return row.kind==kind;});
            CHECK(selected!=one->items.end());
            const auto debit=p::debit_private_gift(*one,selected->id);CHECK(debit&&*debit==source);
            const auto recipient=p::project_gift(other,*selected);CHECK(recipient&&recipient->money==other.money&&recipient->native_worn==other.native_worn&&
                recipient->medusa_clock==other.medusa_clock&&recipient->belt==other.belt&&recipient->hand==other.hand);
            const auto arrived=std::find_if(recipient->items.begin(),recipient->items.end(),[&](const auto& row){return row.kind==kind;});CHECK(arrived!=recipient->items.end());
            const auto undo=p::debit_private_gift(*recipient,arrived->id);CHECK(undo&&*undo==other);
        }
        auto echo=starter;echo.money=20;echo.items.push_back({22,personal::Kind::echo,1,1000,0});echo.detector=22;
        CHECK(pending_inventory::managed_checkpoint_state(echo));
        personal::Item box{63,personal::Kind::ammo,15,1000,0};box.native_ammo=native_weapon::private_cartridges.back();
        const auto has_box=p::project_gift(source,box);CHECK(has_box);
        const auto credit=p::project_gift(echo,box);CHECK(credit&&credit->detector==echo.detector&&credit->money==echo.money);
        const auto* arrived=p::received_private_stock_gift(echo,*credit,box);
        const auto* debit_row=p::received_private_stock_gift(source,*has_box,box);CHECK(arrived&&debit_row&&arrived->count==box.count);
        const auto returned=p::debit_private_stock_gift(*has_box,debit_row->id);CHECK(returned&&*returned==source);
        CHECK(!p::project_gift(*credit,box));
        CHECK(!p::debit_private_gift(echo,echo.detector));
        CHECK(!p::project_gift(source,jacket)); // same real outfit cannot be replaced
        const auto passive_suit=p::project_gift(echo,jacket);CHECK(passive_suit&&passive_suit->detector==echo.detector);
        auto forged=jacket;forged.native_ammo=native_weapon::private_cartridges.front();CHECK(!p::project_gift(echo,forged));
        // Existing generic public pickup does not inherit this separate
        // private gift permission, including an otherwise valid worn bag.
        // A distinct native ruck pickup may preserve exact worn gear.
        for(const auto kind:{personal::Kind::medkit,personal::Kind::bandage,personal::Kind::antirad,
            personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}){
            const auto one=p::project_ruck_pickup(source,kind);CHECK(one);
            auto copy=*one;copy.items=source.items;CHECK(copy==source);
            CHECK(managed_supply::world_drop::count_kind(*one,kind)==managed_supply::world_drop::count_kind(source,kind)+1);
            // A real droppable supply may return to stock world from that
            // equipped ruck. All other exact personal values survive.
            const auto dropped=managed_supply::world_drop::project_ruck_drop(*one,kind);
            CHECK(dropped&&*dropped==source);
        }
        CHECK(!managed_supply::world_drop::project_ruck_drop(absent,personal::Kind::medkit));
        CHECK(!managed_supply::world_drop::project_ruck_drop(echo,personal::Kind::medkit));
        for(const auto protected_kind:{personal::Kind::jacket,personal::Kind::medusa,personal::Kind::echo,personal::Kind::weapon,personal::Kind::ammo})
            CHECK(!managed_supply::world_drop::project_ruck_drop(source,protected_kind));
        auto passive=source;passive.outfit=0;passive.native_worn.reset();passive.belt=0;
        CHECK(managed_supply::world_drop::project_ruck_drop(passive,personal::Kind::medkit));
        namespace wd=managed_supply::world_drop;
        auto pristine=passive;
        for(auto& row:pristine.items)if(row.kind==personal::Kind::jacket)CHECK(personal::exact_jacket_condition(row,1.f));
        const auto spare=wd::project_passive_gear_drop(pristine,personal::Kind::jacket);CHECK(spare);
        auto unchanged=*spare;unchanged.items=pristine.items;CHECK(unchanged==pristine);
        CHECK(!wd::project_passive_gear_drop(source,personal::Kind::jacket)); // worn never forced off
        CHECK(!wd::project_passive_gear_drop(echo,personal::Kind::echo)); // active detector
        CHECK(!wd::project_passive_gear_drop(pristine,personal::Kind::medusa));
        auto used=pristine;for(auto& row:used.items)if(row.kind==personal::Kind::jacket)CHECK(personal::exact_jacket_condition(row,.8f));
        CHECK(!wd::project_passive_gear_drop(used,personal::Kind::jacket)); // no repair-by-dropping
        auto passive_echo=echo;passive_echo.detector=0;
        const auto echo_ground=wd::project_passive_gear_drop(passive_echo,personal::Kind::echo);CHECK(echo_ground);
        unchanged=*echo_ground;unchanged.items=passive_echo.items;CHECK(unchanged==passive_echo);
        const auto worn_ammo=p::project_ruck_pickup(source,personal::Kind::ammo,{},{},box);CHECK(worn_ammo);
        const auto* acquired_box=p::acquired_ammo(source,*worn_ammo);CHECK(acquired_box&&acquired_box->count==box.count&&acquired_box->native_ammo==box.native_ammo);
        CHECK(!p::project_ruck_pickup(*worn_ammo,personal::Kind::ammo,{},{},box));
        const auto& spec=native_weapon::private_specs[0];
        personal::Item ordinary_carrier{63,personal::Kind::weapon,1,1000,1};
        ordinary_carrier.native_weapon=native_weapon::Record{spec.section,spec.family,spec.slot,spec.ammo,spec.capacity,0,0,false};
        CHECK(personal::exact_pm_condition(ordinary_carrier,.8f));
        const auto worn_carrier=p::project_ruck_pickup(source,personal::Kind::weapon,ordinary_carrier);CHECK(worn_carrier);
        auto preserved=*worn_carrier;preserved.items=source.items;CHECK(preserved==source);
        CHECK(!p::project_ruck_pickup(source,personal::Kind::jacket,{},personal::OutfitSection::sunrise));
        CHECK(!p::project_ruck_pickup(source,personal::Kind::echo)&&!p::project_ruck_pickup(source,personal::Kind::medusa));
        CHECK(!p::project_ruck_pickup(absent,personal::Kind::medkit));
        CHECK(!p::project(source,personal::Kind::medkit));
    }
    CHECK(!p::project(starter,personal::Kind::pm));
    // A real passive PM is a separate exact durable unit. Ordinary supply
    // pickup/extraction cannot add a second gun or erase its rounds/wear.
    auto carried=starter;const personal::Item pm{1,personal::Kind::pm,1,627,5};carried.items.insert(carried.items.begin(),pm);
    auto with_bandage=p::project(carried,personal::Kind::bandage);CHECK(with_bandage&&with_bandage->items.front()==pm&&with_bandage->hand==0&&with_bandage->money==carried.money);
    CHECK(!p::project(carried,personal::Kind::pm));
    auto duplicate=carried;duplicate.items.insert(duplicate.items.begin()+1,{2,personal::Kind::pm,1,1000,0});CHECK(!p::project(duplicate));
    carried.items.insert(carried.items.begin()+1,{2,personal::Kind::ammo9x18,47,1000,0});
    const auto ammo=carried.items[1];auto extra=p::project(carried,personal::Kind::medkit);
    CHECK(extra&&extra->items[0]==pm&&extra->items[1]==ammo&&extra->money==carried.money);
    CHECK(!p::project(carried,personal::Kind::ammo9x18));
    // One ammo box is ONE physical unit, not 64 separate inventory objects.
    carried.items={{1,personal::Kind::pm,1,627,5},{2,personal::Kind::ammo9x18,64,1000,0},{3,personal::Kind::medkit,61,1000,0}};
    auto full=p::project(carried);CHECK(full&&full->items[1].count==64&&full->items[2].count==62&&!p::project(*full));
    carried.hand=pm.id;const auto active=p::project(carried);
    CHECK(pending_inventory::managed_state(carried)&&active&&active->hand==pm.id&&active->items[0]==carried.items[0]&&active->items[1]==carried.items[1]&&!p::project(*active));
    auto receipt=managed_supply::world_drop::actual_receipt(p::Status::applied,*supplies);CHECK(receipt.inventory_known&&receipt.medkits==1&&receipt.bandages_known&&receipt.bandages==3);
    before.items.clear();before.money.reset();CHECK(!p::project(before));
    std::cout<<"MANAGED_WORLD_PICKUP_OK exact stock remove edges/one credit/fault fence/inventory projection\n";
}
