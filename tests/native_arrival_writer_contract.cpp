#include "native_arrival_writer.hpp"
#include "saved_registry_fixture.hpp"
#include <chrono>
#include <iostream>
using namespace oxrmp;
namespace aw=native_arrival_writer;namespace sw=save_world_witness;namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;
#define CHECK(x) do{if(!(x)){std::cerr<<"arrival writer line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
void le(Bytes& b,std::uint64_t v,unsigned n){while(n--){b.push_back(std::uint8_t(v));v>>=8;}}
void append(Bytes& b,const Bytes& a){b.insert(b.end(),a.begin(),a.end());}
void tlv(Bytes& b,unsigned id,const Bytes& x){le(b,id,4);le(b,x.size(),4);append(b,x);}
void real(Bytes& b,float x){std::uint32_t bits;std::memcpy(&bits,&x,4);le(b,bits,4);}
struct Fixture{Bytes raw;std::size_t journal{};sw::ActorStateBoundary boundary;std::size_t actor_tail{};};
Fixture make(const aw::Place& p,const party_profile::Guid& campaign,const party_profile::World& world,unsigned flags=41,bool wrong_update=false,unsigned holder=UINT16_MAX,Bytes wrapper={}){
    // Real pinned v128 CSE_Abstract Spawn_Write then first CSE_ALifeObject
    // fields inherited by exact CSE_ALifeCreatureActor. No generic decoder.
    Bytes spawn{1,0,'a','c','t','o','r',0,0,0,0};
    for(auto x:p.position)real(spawn,x);
    for(auto x:p.angle)real(spawn,x);
    le(spawn,0,2);le(spawn,p.actor,2);le(spawn,UINT16_MAX,2);le(spawn,UINT16_MAX,2);le(spawn,flags,2);
    le(spawn,128,2);le(spawn,1,2);le(spawn,1,2);le(spawn,0,2);le(spawn,0,2);
    le(spawn,18+wrapper.size(),2);le(spawn,p.graph,2);real(spawn,0.f);le(spawn,0,4);le(spawn,p.node,4);le(spawn,holder,2);
    Fixture x;x.boundary={static_cast<std::uint32_t>(spawn.size()),0,static_cast<std::uint16_t>(holder)};
    append(spawn,wrapper);x.boundary.packet_size=static_cast<std::uint32_t>(spawn.size());
    tlv(x.raw,0,{7,0,0,0});Bytes sp{'s',0};le(sp,world.spawn[0],8);le(sp,world.spawn[1],8);Bytes sc;tlv(sc,0,sp);tlv(sc,1,{});tlv(x.raw,1,sc);
    Bytes update{0,0};real(update,1.f);le(update,0,4);le(update,0,1);
    auto position=p.position;if(wrong_update)++position[0];for(auto v:position)real(update,v);
    real(update,0.f);real(update,p.angle[1]);real(update,p.angle[0]);real(update,0.f);append(update,{0,0,0});
    Bytes objects;le(objects,1,4);le(objects,spawn.size(),2);
    x.actor_tail=x.raw.size()+8+objects.size()+x.boundary.native_end;
    append(objects,spawn);le(objects,update.size(),2);append(objects,update);tlv(x.raw,2,objects);
    tlv(x.raw,5,Bytes(16,0));x.journal=x.raw.size()+8;tlv(x.raw,9,{1,0,0,0,0,0,0,0});
    const auto tag=dropin_lineage::encode(campaign);tlv(x.raw,dropin_lineage::tag,Bytes(tag.begin(),tag.end()));return x;
}
std::optional<host_save_baseline::SourceFacts> sample(const Fixture& f,const sw::Scope& target,bool missing=false,bool duplicate=false,bool wrong_packet=false){
    int writer;sw::Writer pass(&writer,target);sw::journal_range(&writer,f.journal,f.journal+8,1,1);
    SavedRegistryFixtureRow actor{0,UINT16_MAX,0,"actor",{}};SavedRegistryFixture rows{{0,&actor}};
    if(!pass.registry_begin(&writer,rows))return {};observe_stock_fixture(pass,&writer,rows);
    int packet,foreign;const auto identity=reinterpret_cast<std::uintptr_t>(&actor);
    pass.actor_packet_begin(&writer,0,identity,&packet);
    if(!missing)pass.actor_state_end(wrong_packet?&foreign:&packet,0,identity,f.boundary.native_end,f.boundary.holder);
    if(duplicate)pass.actor_state_end(&packet,0,identity,f.boundary.native_end,f.boundary.holder);
    pass.actor_packet_end(&writer,0,identity,&packet,f.boundary.packet_size);
    if(!pass.registry_end(&writer,rows))return {};
    auto facts=host_save_baseline::inspect(f.raw.data(),f.raw.size());if(facts)facts->world_sample=pass.freeze(f.raw.data(),f.raw.size(),facts->objects,facts->game_time);
    return facts;
}
int main(){
    const party_profile::World world{{1,2},{3,4}};const party_profile::Guid campaign{5,6};
    int scene,server,actor,story,registry,manager,rows,root,objective;
    const sw::Scope from{world,9,11,0,{1}};
    const aw::Owner original{from,campaign,3,&scene,&server,&actor,&story,&registry,&manager,&rows,{{&root,"authored",0,{{&objective,1,100,0}}}}};
    const auto section=checkpoint_file::fingerprint("actor",5);
    const aw::Place source{0,section,3,44,{1,2,3},{0,1,0}};
    const aw::Place place{0,section,7,88,{4,5,6},{0,2,0}};
    const aw::Route route{original,13,91,92,1,place};auto target=from;target.level=13;
    const aw::Live before{original,11,source},during{original,13,place};
    auto f=make(place,campaign,world);auto facts=sample(f,target);CHECK(facts&&facts->world_sample);
    auto moved=aw::serialized_place(f.raw.data(),f.raw.size(),0,section,aw::ActorStateKind::direct,f.boundary);CHECK(moved&&*moved==place);
    auto bad_place=place;++bad_place.graph;auto other=make(bad_place,campaign,world);CHECK(aw::serialized_place(other.raw.data(),other.raw.size(),0,section,aw::ActorStateKind::direct,other.boundary)!=moved);
    auto nonplayer=make(place,campaign,world,33);CHECK(!aw::serialized_place(nonplayer.raw.data(),nonplayer.raw.size(),0,section,aw::ActorStateKind::direct,nonplayer.boundary));
    auto phantom=make(place,campaign,world,41|16);CHECK(!aw::serialized_place(phantom.raw.data(),phantom.raw.size(),0,section,aw::ActorStateKind::direct,phantom.boundary));
    auto seated=make(place,campaign,world,41,false,69);CHECK(!aw::serialized_place(seated.raw.data(),seated.raw.size(),0,section,aw::ActorStateKind::direct,seated.boundary));
    auto position_overridden=make(place,campaign,world,41,true);CHECK(!aw::serialized_place(position_overridden.raw.data(),position_overridden.raw.size(),0,section,aw::ActorStateKind::direct,position_overridden.boundary)); // actual UPDATE_Read overwrites spawn position
    CHECK(!aw::serialized_place(f.raw.data(),f.raw.size(),1,section,aw::ActorStateKind::direct,f.boundary));
    // Actual retail S_ACTOR does not end at holder: base native bytes,
    // start_position_filled bool, then original marker's count=1 (u16).
    const auto retail=make(place,campaign,world,41,false,UINT16_MAX,{1,1,0});
    const auto retail_zero=make(place,campaign,world,41,false,UINT16_MAX,{0,1,0});
    const auto parse_retail=[&](const Fixture& r){
        return aw::serialized_place(r.raw.data(),r.raw.size(),0,section,aw::ActorStateKind::retail_script,r.boundary);
    };
    CHECK(parse_retail(retail)==moved&&parse_retail(retail_zero)==moved);
    CHECK(!aw::serialized_place(retail.raw.data(),retail.raw.size(),0,section,aw::ActorStateKind::direct,retail.boundary));
    CHECK(!parse_retail(f)); // the direct fixture is not the retail wrapper
    CHECK(!parse_retail(make(place,campaign,world,41,false,5,{1,1,0}))); // never hide seated actor behind marker
    CHECK(!parse_retail(make(place,campaign,world,41,false,UINT16_MAX,{2,1,0}))); // invalid native bool
    CHECK(!parse_retail(make(place,campaign,world,41,false,UINT16_MAX,{1,2,0}))); // wrong stock count
    CHECK(!parse_retail(make(place,campaign,world,41,false,UINT16_MAX,{1,1,0,7}))); // extra script data
    auto forged=retail;forged.raw[forged.actor_tail-1]=0;CHECK(!parse_retail(forged)); // exact holder byte readback
    auto wrong_boundary=retail;--wrong_boundary.boundary.native_end;CHECK(!parse_retail(wrong_boundary));
    auto wrong_packet_size=retail;++wrong_packet_size.boundary.packet_size;CHECK(!parse_retail(wrong_packet_size));
    auto wrapping=route;wrapping.source.actor_state_kind=aw::ActorStateKind::retail_script;
    const aw::Live retail_before{wrapping.source,11,source},retail_during{wrapping.source,13,place};
    auto retail_facts=sample(retail,target);
    CHECK(retail_facts&&retail_facts->world_sample&&retail_facts->world_sample->actor_state);
    const auto route_slot=aw::slot_name(wrapping);
    aw::Pass retail_pass(wrapping,retail_before);CHECK(retail_pass.begin(route_slot,retail_during)&&retail_pass.enter(route_slot,retail_during)==target);
    CHECK(retail_pass.serialized(route_slot,retail_during,retail.raw.data(),retail.raw.size(),*retail_facts));
    for(unsigned mode=0;mode<3;++mode){
        const auto unverified=sample(retail,target,mode==0,mode==1,mode==2);
        CHECK(unverified&&unverified->world_sample&&!unverified->world_sample->actor_state);
        aw::Pass missing(wrapping,retail_before);CHECK(missing.begin(route_slot,retail_during)&&missing.enter(route_slot,retail_during)==target);
        CHECK(!missing.serialized(route_slot,retail_during,retail.raw.data(),retail.raw.size(),*unverified));
    }
    aw::Pass wrong_kind(wrapping,retail_before);CHECK(!wrong_kind.begin(route_slot,during));
    const auto saves=fs::temp_directory_path()/("oxrmp-native-arrival-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(saves));struct Clean{fs::path d;~Clean(){std::error_code e;fs::remove_all(d,e);}}clean{saves};
    checkpoint_file::Header header{UINT32_MAX,7,static_cast<std::uint32_t>(f.raw.size())};const std::string compressed="verified exclusive native writer fixture";
    auto slot=aw::slot_name(route);CHECK(checkpoint_file::publish(saves,slot,header,compressed.data(),compressed.size()));
    aw::Pass pass(route,before);CHECK(!pass.enter(slot,during).valid());
    CHECK(pass.begin(slot,during));CHECK(pass.enter(slot,during)==target);
    CHECK(pass.serialized(slot,during,f.raw.data(),f.raw.size(),*facts));
    CHECK(pass.written(slot,during,saves,header.data(),compressed.data(),compressed.size()));
    const auto proof=pass.finish(true,during);CHECK(proof&&proof->scope.level==13&&proof->source_scope==from&&proof->source_generation==3&&proof->slot==slot&&
        proof->target==place&&proof->image&&proof->world->journal.tasks==1&&proof->world->objects.size()==1);
    CHECK(!pass.finish(true,during));
    aw::Pass wrong(route,before);auto stale=during;stale.owner.tasks[0].objectives[0].phase=2;
    CHECK(!wrong.begin(slot,stale)); // stock pre-change callback altered canonical phase
    aw::Pass shadow(route,before);CHECK(shadow.begin(slot,during)&&shadow.enter(slot,during)==target);
    CHECK(!shadow.serialized(slot,during,other.raw.data(),other.raw.size(),*sample(other,target))); // stock bytes not accepted destination
    CHECK(!shadow.written(slot,during,saves,header.data(),compressed.data(),compressed.size()));
    aw::Pass changed(route,before);CHECK(changed.begin(slot,during)&&changed.enter(slot,during)==target);
    CHECK(changed.serialized(slot,during,f.raw.data(),f.raw.size(),*facts));
    CHECK(changed.written(slot,during,saves,header.data(),compressed.data(),compressed.size()));
    CHECK(!changed.finish(true,stale)); // stock save callback changed canonical task state before source restoration
    aw::Pass not_saved(route,before);CHECK(not_saved.begin(slot,during)&&not_saved.enter(slot,during)==target);
    CHECK(not_saved.serialized(slot,during,f.raw.data(),f.raw.size(),*facts));
    CHECK(!not_saved.written(slot,during,saves,header.data(),"wrong bytes",11)&&!not_saved.finish(true,during));
    aw::Pass no_owner(route,before);auto replaced=during;replaced.owner.story=&root;CHECK(!no_owner.begin(slot,replaced));
    aw::Pass no_ready(route,before);auto admit=during;admit.owner.party.members.push_back(2);CHECK(!no_ready.begin(slot,admit));
    aw::Pass recursive(route,before);CHECK(recursive.begin(slot,during)&&recursive.enter(slot,during)==target);CHECK(!recursive.enter(slot,during).valid());
    CHECK(!recursive.serialized(slot,during,f.raw.data(),f.raw.size(),*facts));
    aw::Pass disk_changed(route,before);CHECK(disk_changed.begin(slot,during)&&disk_changed.enter(slot,during)==target);
    CHECK(disk_changed.serialized(slot,during,f.raw.data(),f.raw.size(),*facts)&&disk_changed.written(slot,during,saves,header.data(),compressed.data(),compressed.size()));
    {std::fstream disk(saves/(slot+".scop"),std::ios::in|std::ios::out|std::ios::binary);disk.seekp(-1,std::ios::end);disk.put('X');}
    CHECK(!disk_changed.finish(true,during)); // a stock post-save callback could replace/modify the exclusive file
    std::cout<<"NATIVE_ARRIVAL_WRITER_CONTRACT_OK exact serialized actor graph/node/pose, lineage, actual disk bytes and same canonical task owner phases\n";
}
