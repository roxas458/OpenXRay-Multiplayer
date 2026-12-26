#include "oxrmp/personal_profile_store.hpp"
#include "oxrmp/personal_apply.hpp"
#include "managed_supply_checkpoint.hpp"
#include "oxrmp/campaign.hpp"
#include <chrono>
#include <filesystem>
#include <iostream>
using namespace oxrmp;
namespace p=personal;namespace w=managed_wound;namespace fs=std::filesystem;
#define CHECK(x) do{if(!(x)){std::cerr<<"personal wounds line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const party_profile::World world{{11,12},{13,14}};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"wounds"),wire_version};
    const p::Guid campaign{1,2};auto a=p::bind_guest(profile,campaign,{3,4}),b=p::bind_guest(profile,campaign,{5,6});CHECK(a&&b);
    auto legacy=p::starter(),unknown=p::managed_starter();CHECK(!legacy.money&&!legacy.wounds&&unknown.money&&!unknown.wounds);
    const auto v1=p::encode(*a,{1,legacy}),v2=p::encode(*a,{1,unknown});
    CHECK(v1[4]==1&&v2[4]==2&&p::encode(*a,*p::decode(*a,v1))==v1&&p::encode(*a,*p::decode(*a,v2))==v2);
    CHECK(!p::decode(*a,v1)->state.wounds&&!p::decode(*a,v2)->state.wounds);
    auto clear=unknown;clear.wounds=w::Snapshot{};
    CHECK(!(clear==unknown)&&p::valid(clear)&&!pending_inventory::legacy_state(clear));
    const auto empty=p::encode(*a,{1,clear});CHECK(empty[4]==3&&p::decode(*a,empty)->state==clear);
    CHECK(empty.size()==v2.size()+p::wound_header_bytes&&p::encode(*a,*p::decode(*a,empty))==empty);
    w::Row arm{};arm.bone=12;arm.size_bits[2]=w::bits(.125f);arm.size_bits[8]=w::bits(10.f);
    w::Row leg{};leg.bone=3;leg.size_bits[7]=w::bits(.00001f); // no q8 rounding to zero
    auto hurt=clear;hurt.health=612;hurt.wounds=w::Snapshot{{arm,leg},true};
    CHECK(w::valid(*hurt.wounds)&&w::value(leg.size_bits[7])==.00001f);
    auto data=p::encode(*a,{2,hurt});CHECK(data[4]==3&&p::decode(*a,data)->state==hurt&&!p::decode(*b,data));
    CHECK(p::encode(*a,*p::decode(*a,data))==data);
    auto reordered=hurt;std::reverse(reordered.wounds->rows.begin(),reordered.wounds->rows.end());
    CHECK(p::valid(reordered)&&!(reordered==hurt)&&p::decode(*a,p::encode(*a,{2,reordered}))->state==reordered);
    CHECK(!p::retains_wound_knowledge(hurt,unknown)&&p::retains_wound_knowledge(hurt,clear));
    for(std::size_t n=0;n<data.size();++n)CHECK(!p::decode(*a,{data.begin(),data.begin()+n}));
    auto repair=[](p::Bytes bytes){bytes.resize(bytes.size()-4);p::detail::put(bytes,p::detail::check(bytes,bytes.size()),4);return bytes;};
    const auto at=v2.size()-4; // same manifest/item rows, V3 section before trailer
    for(auto invalid:{std::uint32_t{0x80000000u},std::uint32_t{0xbf800000u},std::uint32_t{0x7f800000u},std::uint32_t{0x7fc00000u},std::uint32_t{0x41200001u}}){
        auto bad=hurt;bad.wounds->rows[0].size_bits[2]=invalid;CHECK(!p::valid(bad)&&p::encode(*a,{1,bad}).empty());
        auto corrupt=data;const auto offset=at+p::wound_header_bytes+1+2*4;
        for(unsigned n=0;n<4;++n)corrupt[offset+n]=static_cast<std::uint8_t>(invalid>>(8*n));
        CHECK(!p::decode(*a,repair(corrupt))); // valid checksum, invalid float word
    }
    auto malformed=data;malformed[at+1]=2;CHECK(!p::decode(*a,repair(malformed)));
    malformed=data;malformed[at]=65;CHECK(!p::decode(*a,repair(malformed)));
    malformed=data;malformed[at]=1;CHECK(!p::decode(*a,repair(malformed))); // row-count/length mismatch
    malformed=data;malformed[at+p::wound_header_bytes+p::wound_row_bytes]=arm.bone;CHECK(!p::decode(*a,repair(malformed)));
    malformed=data;malformed[at+p::wound_header_bytes]=64;CHECK(!p::decode(*a,repair(malformed)));
    malformed=data;malformed[4]=2;CHECK(!p::decode(*a,repair(malformed))); // cannot smuggle extension into V2
    malformed=data;malformed.insert(malformed.end()-4,0);CHECK(!p::decode(*a,repair(malformed)));
    auto invalid=hurt;invalid.money.reset();CHECK(!p::valid(invalid));
    invalid=hurt;invalid.wounds->rows[0].size_bits.fill(0);CHECK(!p::valid(invalid));
    invalid=hurt;invalid.wounds->rows[1].bone=invalid.wounds->rows[0].bone;CHECK(!p::valid(invalid));
    auto full=clear;full.items.clear();
    for(unsigned n=0;n<w::max_rows;++n){w::Row row{};row.bone=static_cast<std::uint8_t>(n);row.size_bits.fill(w::bits(10.f));full.wounds->rows.push_back(row);}
    for(unsigned n=1;n<=p::capacity;++n)full.items.push_back({static_cast<std::uint16_t>(n),p::Kind::bandage,1,1000,0});
    auto large=p::encode(*a,{1,full});CHECK(large.size()<=p::max_bytes&&p::decode(*a,large)->state==full);
    full.wounds->rows.push_back(arm);CHECK(!p::valid(full));
    // Detached value-only model can copy exact known data; still no engine receipt.
    personal_apply::Ticket t{profile,{1,campaign_level_id(profile.adapter),23,50,1},campaign,a->player(),1};
    personal_apply::Detached detached(t,{personal_apply::Issue::none,unknown});
    CHECK(detached.apply(t,*a,data)==personal_apply::Issue::none&&detached.state()==hurt&&!personal_apply::native_isolation_available());
    const auto root=fs::temp_directory_path()/("oxrmp-personal-wounds-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(root));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{root};
    const p::Store store(root);CHECK(store.join(*a,p::Arrival::first,p::StarterKit::managed_supplies).status==p::Status::created&&store.join(*b,p::Arrival::first).status==p::Status::created);
    const p::CheckpointKey old{campaign_level_id(profile.adapter),111,500},mixed{old.level,222,500},healed{old.level,333,500};
    CHECK(store.seal_checkpoint(profile,campaign,old,{{*a,1,unknown},{*b,1,legacy}}).status==p::Status::created);
    CHECK(store.update(*a,1,hurt).status==p::Status::updated&&store.join(*a,p::Arrival::returning).record->state==hurt);
    CHECK(store.update(*a,2,unknown).status==p::Status::conflict);
    CHECK(store.seal_checkpoint(profile,campaign,mixed,{{*a,2,unknown},{*b,1,legacy}}).status==p::Status::conflict);
    CHECK(store.seal_checkpoint(profile,campaign,mixed,{{*a,2,hurt},{*b,1,legacy}}).status==p::Status::created);
    const auto old_group=store.load_checkpoint(profile,campaign,old),group=store.load_checkpoint(profile,campaign,mixed);
    CHECK(old_group.members.size()==2&&!old_group.members[0].state.wounds&&group.members.size()==2&&group.members[0].state==hurt&&!group.members[1].state.wounds);
    CHECK(store.seal_checkpoint(profile,campaign,healed,{{*a,2,clear},{*b,1,legacy}}).status==p::Status::created);
    CHECK(store.load_checkpoint(profile,campaign,healed).members[0].state==clear&&store.load_checkpoint(profile,campaign,mixed).members[0].state==hurt);
    // Managed custody cannot erase already-known wounds during native
    // capture/retirement. Only separately verified healing can yield known clear.
    managed_supply::Handoff custody;const managed_supply::Source source{profile,campaign,mixed,{*a,2,hurt}};lifetime::Owner life;
    CHECK(custody.acquire(source,life.mark())==hurt);
    CHECK(!custody.snapshot_live(source,life.mark(),unknown)&&!custody.retire(life.mark(),unknown));
    CHECK(custody.retire(life.mark(),clear)&&custody.snapshot(source)->members.front().state==clear);
    // The old baseline may itself be V2. Once an audited retired native
    // bag supplies a known observation, a transient reconnect cannot lose it.
    managed_supply::Handoff from_unknown;const managed_supply::Source older{profile,campaign,old,{*a,1,unknown}};
    lifetime::Owner before_reconnect,after_reconnect;
    CHECK(from_unknown.acquire(older,before_reconnect.mark())==unknown&&from_unknown.retire(before_reconnect.mark(),hurt));
    CHECK(from_unknown.acquire(older,after_reconnect.mark())==hurt);
    CHECK(!from_unknown.snapshot_live(older,after_reconnect.mark(),unknown)&&!from_unknown.retire(after_reconnect.mark(),unknown));
    CHECK(from_unknown.retire(after_reconnect.mark(),clear));
    // V5 exact native metabolism words accompany the same known wound
    // image. Neither old profile reconstruction nor a reconnect may
    // replace small live hunger/radiation/stamina changes with defaults.
    namespace meta=managed_metabolism;
    auto metabolism=hurt;metabolism.metabolism=meta::capture(.999999f,.0000001f,.61328125f,.9f);
    CHECK(metabolism.metabolism&&p::valid(metabolism)&&!pending_inventory::legacy_state(metabolism));
    const auto v5=p::encode(*a,{3,metabolism});
    CHECK(v5[4]==5&&v5[7]==1&&v5.size()==data.size()+p::condition_header_bytes+p::metabolism_bytes);
    CHECK(p::decode(*a,v5)&&p::decode(*a,v5)->state==metabolism&&p::encode(*a,*p::decode(*a,v5))==v5&&!p::decode(*b,v5));
    CHECK(!p::decode(*a,v1)->state.metabolism&&!p::decode(*a,v2)->state.metabolism&&!p::decode(*a,data)->state.metabolism);
    CHECK(!p::retains_metabolism_knowledge(metabolism,hurt)&&p::retains_metabolism_knowledge(hurt,metabolism));
    CHECK(!meta::capture(-0.f,0.f,1.f,1.f)&&!meta::capture(1.f,2.f,1.f,1.f)&&!meta::capture(1.f,0.f,.9f,.8f)&&!meta::capture(1.f,0.f,0.f,.01f));
    auto lost=metabolism;lost.wounds.reset();CHECK(!p::valid(lost));lost=metabolism;lost.money.reset();CHECK(!p::valid(lost));
    for(std::size_t n=0;n<v5.size();++n)CHECK(!p::decode(*a,{v5.begin(),v5.begin()+n}));
    auto bad_v5=v5;bad_v5[7]=0;CHECK(!p::decode(*a,repair(bad_v5)));
    bad_v5=v5;bad_v5[4]=4;CHECK(!p::decode(*a,repair(bad_v5))); // V4 may not smuggle a zero-count physiology extension
    bad_v5=v5;const auto metabolic_at=at+p::condition_header_bytes;
    for(unsigned n=0;n<4;++n)bad_v5[metabolic_at+n]=static_cast<std::uint8_t>(0x80000000u>>(8*n));
    CHECK(!p::decode(*a,repair(bad_v5)));
    CHECK(store.update(*a,2,metabolism).status==p::Status::updated&&store.join(*a,p::Arrival::returning).record->state==metabolism);
    CHECK(store.update(*a,3,hurt).status==p::Status::conflict);
    const p::CheckpointKey physiological{old.level,444,500};
    CHECK(store.seal_checkpoint(profile,campaign,physiological,{{*a,3,hurt},{*b,1,legacy}}).status==p::Status::conflict);
    CHECK(store.seal_checkpoint(profile,campaign,physiological,{{*a,3,metabolism},{*b,1,legacy}}).status==p::Status::created);
    CHECK(store.load_checkpoint(profile,campaign,physiological).members[0].state==metabolism&&store.load_checkpoint(profile,campaign,mixed).members[0].state==hurt);
    managed_supply::Handoff physiological_handoff;const managed_supply::Source physiology_source{profile,campaign,physiological,{*a,3,metabolism}};lifetime::Owner physiology_owner;
    CHECK(physiological_handoff.acquire(physiology_source,physiology_owner.mark())==metabolism);
    CHECK(!physiological_handoff.retire(physiology_owner.mark(),hurt)&&!physiological_handoff.snapshot_live(physiology_source,physiology_owner.mark(),hurt));
    auto later=metabolism;later.metabolism=meta::capture(.6f,0.f,.3f,.9f);
    CHECK(physiological_handoff.retire(physiology_owner.mark(),later)&&physiological_handoff.snapshot(physiology_source)->members[0].state==later);
    // V6 stores the independent actual native psychic-health word. V5's
    // four-word metabolism image and old unknown values remain byte-exact.
    auto psyche=metabolism;psyche.psy_health_bits=meta::capture_psy(.53212345f);
    CHECK(psyche.psy_health_bits&&p::valid(psyche)&&meta::capture_psy(0.f)==0u&&meta::capture_psy(1.f)==meta::one);
    const auto v6=p::encode(*a,{4,psyche});CHECK(v6[4]==6&&v6[7]==1&&v6.size()==v5.size()+p::psy_health_bytes);
    CHECK(p::decode(*a,v6)&&p::decode(*a,v6)->state==psyche&&p::encode(*a,*p::decode(*a,v6))==v6&&!p::decode(*b,v6));
    personal_apply::Detached psychic_detached(t,{personal_apply::Issue::none,unknown});
    CHECK(psychic_detached.apply(t,*a,v6)==personal_apply::Issue::none&&psychic_detached.state()==psyche);
    CHECK(!p::decode(*a,v5)->state.psy_health_bits&&p::encode(*a,*p::decode(*a,v5))==v5);
    CHECK(!p::retains_psy_knowledge(psyche,metabolism)&&!p::retains_metabolism_knowledge(psyche,metabolism));
    CHECK(p::retains_psy_knowledge(metabolism,psyche)&&p::retains_metabolism_knowledge(metabolism,psyche));
    const auto psyche_at=metabolic_at+p::metabolism_bytes;
    for(auto invalid:{0x80000000u,0x3f800001u,0x7f800000u,0x7fc00000u,0xbf800000u}){
        auto bad=psyche;bad.psy_health_bits=invalid;CHECK(!p::valid(bad)&&p::encode(*a,{4,bad}).empty());
        auto corrupt=v6;for(unsigned n=0;n<4;++n)corrupt[psyche_at+n]=static_cast<std::uint8_t>(invalid>>(8*n));
        CHECK(!p::decode(*a,repair(corrupt)));
    }
    auto bad_v6=v6;bad_v6[4]=5;CHECK(!p::decode(*a,repair(bad_v6)));
    bad_v6=v6;bad_v6[7]=0;CHECK(!p::decode(*a,repair(bad_v6)));
    auto incomplete=psyche;incomplete.metabolism.reset();CHECK(!p::valid(incomplete));
    for(std::size_t n=0;n<v6.size();++n)CHECK(!p::decode(*a,{v6.begin(),v6.begin()+n}));
    CHECK(store.update(*a,3,psyche).status==p::Status::updated&&store.join(*a,p::Arrival::returning).record->state==psyche);
    CHECK(store.update(*a,4,metabolism).status==p::Status::conflict);
    const p::CheckpointKey psychic{old.level,555,500};
    CHECK(store.seal_checkpoint(profile,campaign,psychic,{{*a,4,metabolism},{*b,1,legacy}}).status==p::Status::conflict);
    CHECK(store.seal_checkpoint(profile,campaign,psychic,{{*a,4,psyche},{*b,1,legacy}}).status==p::Status::created);
    CHECK(store.load_checkpoint(profile,campaign,psychic).members[0].state==psyche&&store.load_checkpoint(profile,campaign,physiological).members[0].state==metabolism);
    managed_supply::Handoff psychic_handoff;const managed_supply::Source psychic_source{profile,campaign,psychic,{*a,4,psyche}};lifetime::Owner psychic_owner;
    CHECK(psychic_handoff.acquire(psychic_source,psychic_owner.mark())==psyche);
    CHECK(!psychic_handoff.retire(psychic_owner.mark(),metabolism)&&!psychic_handoff.snapshot_live(psychic_source,psychic_owner.mark(),metabolism));
    auto recovered=psyche;recovered.psy_health_bits=meta::one;
    CHECK(psychic_handoff.retire(psychic_owner.mark(),recovered)&&psychic_handoff.snapshot(psychic_source)->members[0].state==recovered);
    // V8 contains genuinely known independent native info presence, not a
    // reconstruction of an older profile or a copy of the story actor.
    auto survival=psyche;survival.survival=managed_survival::Snapshot{};
    const auto v8=p::encode(*a,{5,survival});
    CHECK(v8[4]==8&&v8[7]==7&&v8.size()==v6.size()+p::survival_bytes);
    CHECK(p::decode(*a,v8)&&p::decode(*a,v8)->state==survival&&p::encode(*a,*p::decode(*a,v8))==v8);
    CHECK(!p::decode(*a,v6)->state.survival&&p::encode(*a,*p::decode(*a,v6))==v6);
    CHECK(!p::retains_survival_knowledge(survival,psyche)&&!p::retains_metabolism_knowledge(survival,psyche));
    auto flags=survival;flags.survival->marked=12345;
    auto active_drug=flags;active_drug.survival->anabiotic=12900;
    const auto flag_bytes=p::encode(*a,{5,active_drug});
    CHECK(p::decode(*a,flag_bytes)->state==active_drug&&!p::decode(*b,flag_bytes));
    CHECK(p::encode(*a,*p::decode(*a,flag_bytes))==flag_bytes);
    CHECK(!pending_inventory::managed_state(active_drug)&&!pending_inventory::exact_group({p::Status::restored,{{*a,5,active_drug}}},*a,true));
    auto future_counter=flags;future_counter.survival->counter=3;
    CHECK(p::decode(*a,p::encode(*a,{5,future_counter}))->state==future_counter);
    CHECK(!p::retains_survival_knowledge(future_counter,flags)); // counter is independently known
    CHECK(pending_inventory::managed_state(future_counter)&&!pending_inventory::legacy_state(future_counter)); // bind still needs the actual stock script set
    auto counter_zero=future_counter;counter_zero.survival->counter=0;
    CHECK(p::valid(counter_zero)&&pending_inventory::managed_state(counter_zero)); // known zero is not unknown
    CHECK(pending_inventory::exact_group({p::Status::restored,{{*a,5,future_counter}}},*a,true));
    managed_supply::Handoff counter_custody;lifetime::Owner counter_owner;
    auto counter_source=psychic_source;counter_source.member.state=future_counter;
    CHECK(counter_custody.acquire(counter_source,counter_owner.mark())==future_counter);
    CHECK(!counter_custody.retire(counter_owner.mark(),counter_zero)&&!counter_custody.retire(counter_owner.mark(),flags));
    CHECK(counter_custody.retire(counter_owner.mark(),future_counter));
    auto jacket=survival;jacket.items.push_back({99,p::Kind::jacket,1,1000,0});CHECK(p::exact_jacket_condition(jacket.items.back(),.84375f));
    const auto jacket_v8=p::encode(*a,{5,jacket});
    CHECK(jacket_v8[4]==8&&p::decode(*a,jacket_v8)->state==jacket);
    const auto survival_at=psyche_at+p::psy_health_bytes;
    auto bad_v8=v8;bad_v8[survival_at]=8;CHECK(!p::decode(*a,repair(bad_v8)));
    bad_v8=v8;bad_v8[survival_at+1]=1;CHECK(!p::decode(*a,repair(bad_v8))); // absent marked time must be zero
    bad_v8=v8;bad_v8[survival_at]=1;CHECK(!p::decode(*a,repair(bad_v8))); // positive row needs exact actual time
    bad_v8=v8;bad_v8[7]=3;CHECK(!p::decode(*a,repair(bad_v8)));
    auto incomplete_survival=survival;incomplete_survival.psy_health_bits.reset();CHECK(!p::valid(incomplete_survival));
    for(std::size_t n=0;n<v8.size();++n)CHECK(!p::decode(*a,{v8.begin(),v8.begin()+n}));
    CHECK(store.update(*a,4,survival).status==p::Status::updated&&store.join(*a,p::Arrival::returning).record->state==survival);
    CHECK(store.update(*a,5,psyche).status==p::Status::conflict);
    CHECK(!pending_inventory::legacy_state(survival));
    const p::CheckpointKey independent{old.level,777,500};
    CHECK(store.seal_checkpoint(profile,campaign,independent,{{*a,5,survival},{*b,1,legacy}}).status==p::Status::created);
    CHECK(store.load_checkpoint(profile,campaign,independent).members[0].state==survival);
    managed_supply::Handoff detached_info;const managed_supply::Source info_source{profile,campaign,independent,{*a,5,survival}};lifetime::Owner info_owner;
    CHECK(detached_info.acquire(info_source,info_owner.mark())==survival);
    CHECK(!detached_info.retire(info_owner.mark(),psyche)&&!detached_info.snapshot_live(info_source,info_owner.mark(),psyche));
    CHECK(!detached_info.retire(info_owner.mark(),flags)&&!detached_info.snapshot_live(info_source,info_owner.mark(),flags));
    CHECK(detached_info.retire(info_owner.mark(),survival));
    managed_supply::Handoff known_info;auto flag_source=info_source;flag_source.member.state=flags;lifetime::Owner flags_owner;
    CHECK(known_info.acquire(flag_source,flags_owner.mark())==flags);
    auto retimed=flags;++*retimed.survival->marked;
    auto cleared=flags;cleared.survival->marked.reset();
    CHECK(!known_info.retire(flags_owner.mark(),retimed)&&!known_info.snapshot_live(flag_source,flags_owner.mark(),retimed));
    CHECK(!known_info.retire(flags_owner.mark(),cleared)&&!known_info.retire(flags_owner.mark(),survival));
    CHECK(!known_info.retire(flags_owner.mark(),active_drug)&&!known_info.snapshot_live(flag_source,flags_owner.mark(),active_drug));
    CHECK(known_info.retire(flags_owner.mark(),flags)&&known_info.snapshot(flag_source)->members[0].state==flags);
    auto active_source=flag_source;active_source.member.state=active_drug;
    managed_supply::Handoff unresumed_drug;
    CHECK(!unresumed_drug.acquire(active_source,flags_owner.mark()));
    // A prior active-drug checkpoint remains readable: reject its native
    // restore without changing the saved bytes or removing either flag.
    const p::CheckpointKey active_checkpoint{old.level,778,500};
    CHECK(store.seal_checkpoint(profile,campaign,active_checkpoint,{{*a,5,active_drug}}).status==p::Status::created);
    const auto still_active=store.load_checkpoint(profile,campaign,active_checkpoint);
    CHECK(still_active.status==p::Status::restored&&still_active.members[0].state==active_drug&&
        !pending_inventory::exact_group(still_active,*a,true));
    std::cout<<"PERSONAL_WOUNDS_OK V1/V2 unknown, V3 exact ordered wound words, malformed semantic/checksum lengths, V5 metabolism/V6 psyche, mixed immutable groups, no known->unknown downgrade\n";
}
