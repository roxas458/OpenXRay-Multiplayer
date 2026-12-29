#include "save_world_witness.hpp"
#include "saved_registry_fixture.hpp"
#include <iostream>
using namespace oxrmp;
namespace sw=save_world_witness;
using B=std::vector<std::uint8_t>;
#define CHECK(x) do{if(!(x)){std::cerr<<"save witness failed at "<<__LINE__<<'\n';return 1;}}while(false)
void le(B& b,std::uint64_t v,unsigned n){while(n--){b.push_back(std::uint8_t(v));v>>=8;}}
void append(B& b,const B& o){b.insert(b.end(),o.begin(),o.end());}
void tlv(B& b,unsigned id,const B& o){le(b,id,4);le(b,o.size(),4);append(b,o);}
B packet(unsigned id,unsigned parent,const char* section,const char* alias="",std::array<std::uint32_t,6> transform={}){
    B b{1,0};while(*section)b.push_back(*section++);b.push_back(0);while(*alias)b.push_back(*alias++);b.push_back(0);
    le(b,0,2);for(auto bits:transform)le(b,bits,4);le(b,0,2);le(b,id,2);le(b,parent,2);le(b,65535,2);le(b,33,2);
    le(b,128,2);le(b,1,2);le(b,1,2);le(b,0,2);le(b,3,2);le(b,3,2);b.push_back(7);return b;
}
struct Example{B bytes;std::size_t j{};};
Example make(unsigned child=12,unsigned parent=0,const char* section="medkit",const char* alias="",std::array<std::uint32_t,6> transform={}){
    B o;le(o,2,4);for(auto p:{packet(0,65535,"actor"),packet(child,parent,section,alias,transform)}){
        le(o,p.size(),2);append(o,p);le(o,3,2);append(o,{0,0,77});
    }
    Example x;tlv(x.bytes,2,o);x.j=x.bytes.size()+8+2; // other stock registries precede/follow journal
    tlv(x.bytes,9,{42,42,1,0,0,0,0,0,0,0,0,0,0,0,0,99});return x;
}
// Fake byte-only stock registries to exercise the exact restore witness,
// including qualified base dispatch rather than an enclosing virtual save.
struct StoryOutput{
    B bytes;
    const void* pointer()const{return bytes.data();}
    std::size_t size()const{return bytes.size();}
};
struct StoryInput{
    std::size_t position{};
    std::size_t tell()const{return position;}
};
struct StoryBook{
    B rows;
    unsigned writes{};
    virtual void save(StoryOutput& out){++writes;out.bytes=rows;}
};
struct StoryContainer:StoryBook{void save(StoryOutput& out)override{out.bytes={99};}};
int main(){
    {
        B stock;
        tlv(stock,0,{1,2});
        const auto first=stock.size()+8;
        tlv(stock,9,{42,42,1,2,3,44,55,7,8,9,10,66}); // tasks and infos are disjoint ranges
        StoryInput input;
        StoryContainer tasks,infos;
        tasks.rows={1,2,3};infos.rows={7,8,9,10};
        auto load=[&]{
            input.position=first+2;
            sw::read_story_registry(input,sw::StoryRegistry::tasks,[&]{input.position+=tasks.rows.size();});
            input.position=first+7;
            sw::read_story_registry(input,sw::StoryRegistry::info,[&]{input.position+=infos.rows.size();});
        };
        auto verify=[&]{
            auto shape=[](const auto&){return true;};
            sw::verify_story_registry<StoryOutput>(static_cast<StoryBook&>(tasks),input,sw::StoryRegistry::tasks,shape);
            sw::verify_story_registry<StoryOutput>(static_cast<StoryBook&>(infos),input,sw::StoryRegistry::info,shape);
        };
        {
            sw::StoryReader read(&input,stock.data(),stock.size(),true);load();CHECK(!read.complete());
            verify();CHECK(read.complete()&&tasks.writes==1&&infos.writes==1);
        }
        {
            sw::StoryReader read(&input,stock.data(),stock.size(),true);load();tasks.rows[1]=11;
            verify();CHECK(!read.complete());tasks.rows[1]=2;
        }
        {
            sw::StoryReader read(&input,stock.data(),stock.size(),true);load();infos.rows.pop_back();
            verify();CHECK(!read.complete());infos.rows.push_back(10);
        }
        {
            sw::StoryReader read(&input,stock.data(),stock.size(),true);
            read.captured(&input,sw::StoryRegistry::tasks,first+2,first+5);
            read.captured(&input,sw::StoryRegistry::info,first+4,first+11); // overlapping false proof
            verify();CHECK(!read.complete());
        }
        {
            sw::StoryReader read(&input,stock.data(),stock.size(),true);
            read.captured(&input,sw::StoryRegistry::tasks,first+2,first+5);
            verify();CHECK(!read.complete()); // no information registry read
        }
        {
            sw::StoryReader read(&input,stock.data(),stock.size(),true);load();
            {sw::StoryReader nested(&input,stock.data(),stock.size(),true);}
            verify();CHECK(!read.complete()); // nested stock operation cannot inherit authority
        }
        {
            B corrupt=stock;tlv(corrupt,9,{2,3});
            sw::StoryReader read(&input,corrupt.data(),corrupt.size(),true);load();
            verify();CHECK(!read.complete());
        }
        {
            const auto writes=tasks.writes+infos.writes;
            sw::StoryReader read(&input,nullptr,0,false);load();verify();
            CHECK(read.complete()&&tasks.writes+infos.writes==writes); // vanilla original load unchanged
        }
    }
    const sw::Scope scope{{{1,2},{3,4}},7,19,0,{1,22}};
    const party_profile::Guid campaign{8,9};
    bootstrap::BaselineId base{7,19,123,128,5};
    int owner=0,other=0;
    SavedRegistryFixtureRow actor{0,UINT16_MAX,3,"actor",{12}},kit{12,0,3,"medkit",{}};
    SavedRegistryFixture rows{{0,&actor},{12,&kit}};
    auto sample=[&](const Example& x,sw::Scope c){
        sw::Writer w(&owner,c);sw::journal_range(&owner,x.j,x.j+13,1,0);
        if(!w.registry_begin(&owner,rows))return sw::Frozen{};
        observe_stock_fixture(w,&owner,rows);
        if(!w.registry_end(&owner,rows))return sw::Frozen{};
        return w.freeze(x.bytes.data(),x.bytes.size(),2,99);
    };
    auto x=make();auto p=sample(x,scope);CHECK(p&&p->objects.size()==2&&p->objects[1].parent==0&&p->party.members.size()==2);
    CHECK(p->journal.digest&&p->journal.owners==1&&!p->journal.tasks&&p->clock==99);
    sw::Ledger l;auto proof=l.seal(p,scope,campaign,base,2);CHECK(proof&&proof->journal_revision==1&&proof->base==base);
    auto b2=base;++b2.generation;++b2.receipt;CHECK(l.seal(p,scope,campaign,b2,2)->journal_revision==1);
    auto y=x;y.bytes[y.j+4]=7;auto c=sample(y,scope);CHECK(c&&c->journal.digest!=p->journal.digest);
    auto b3=b2;++b3.generation;CHECK(l.seal(c,scope,campaign,b3,2)->journal_revision==2);
    auto changed=scope;changed.members={1,7};CHECK(!l.seal(p,changed,campaign,b3,2));changed=scope;changed.world.graph[1]++;CHECK(!l.seal(p,changed,campaign,b3,2));
    CHECK(!l.seal(p,scope,{},base,2));CHECK(!l.seal(p,scope,campaign,b3,1));
    auto wrong=b3;wrong.level++;CHECK(!l.seal(p,scope,campaign,wrong,2));
    wrong=b3;wrong.receipt=0;CHECK(!l.seal(p,scope,campaign,wrong,2));
    wrong=b3;wrong.byte_count=0;CHECK(!l.seal(p,scope,campaign,wrong,2));
    wrong=b3;wrong.epoch++;CHECK(!l.seal(p,scope,campaign,wrong,2));
    CHECK(!l.seal(c,scope,campaign,b2,2)); // obsolete/replayed generation
    CHECK(!sample(make(0),scope));CHECK(!sample(make(12,44),scope));changed=scope;changed.actor=123;CHECK(!sample(x,changed));
    changed=scope;changed.members={1,1};CHECK(!sample(x,changed));
    {sw::Writer w(&owner,scope);sw::journal_range(&other,x.j,x.j+13,1,0);CHECK(!w.freeze(x.bytes.data(),x.bytes.size(),2,99));}
    {sw::Writer w(&owner,scope);sw::journal_range(&owner,4,10,1,0);CHECK(!w.freeze(x.bytes.data(),x.bytes.size(),2,99));}
    {sw::Writer w(&owner,scope);sw::journal_range(&owner,x.j,x.j+13,1,0);sw::journal_range(&owner,x.j,x.j+13,1,0);CHECK(!w.freeze(x.bytes.data(),x.bytes.size(),2,99));}
    {sw::Writer w(&owner,scope);{sw::Writer nest(&other,scope);sw::journal_range(&other,x.j,x.j+13,1,0);CHECK(!nest.freeze(x.bytes.data(),x.bytes.size(),2,99));}CHECK(!w.freeze(x.bytes.data(),x.bytes.size(),2,99));}
    {sw::Writer w(&owner,scope);sw::journal_range(&owner,x.j,x.j+13,1,0);CHECK(w.registry_begin(&owner,rows));observe_stock_fixture(w,&owner,rows);CHECK(w.registry_end(&owner,rows));CHECK(w.freeze(x.bytes.data(),x.bytes.size(),2,99));CHECK(!w.freeze(x.bytes.data(),x.bytes.size(),2,99));}
    CHECK(sw::verify_loaded_registry(x.bytes.data(),x.bytes.size(),rows,0));
    // Original stock roots and descendants, including offline rows;
    // a registered persistent orphan cannot be passed off as complete.
    auto plan=sw::persistent_registry(rows);CHECK(plan&&plan->rows.size()==2);
    actor.save_calls=actor.redundant_calls=kit.save_calls=kit.redundant_calls=0;
    CHECK(sample(x,scope));CHECK(actor.save_calls==1&&actor.redundant_calls==1&&kit.save_calls==2&&kit.redundant_calls==1);
    actor.children.clear();CHECK(sw::persistent_registry(rows)&&!sample(x,scope));actor.children={12};
    actor.children={12,12};CHECK(!sw::persistent_registry(rows));actor.children={12};
    actor.children.push_back(60000);CHECK(sample(x,scope));actor.children.pop_back(); // native skips unregistered transient IDs
    kit.ID_Parent=66;CHECK(!sw::persistent_registry(rows));CHECK(!sw::verify_loaded_registry(x.bytes.data(),x.bytes.size(),rows,0));kit.ID_Parent=0;
    actor.ID_Parent=12;kit.children={0};CHECK(sw::persistent_registry(rows)&&!sample(x,scope));actor.ID_Parent=UINT16_MAX;kit.children.clear();
    SavedRegistryFixtureRow offline{33,UINT16_MAX,71,"ordinary_boar",{}};
    rows.emplace(33,&offline);CHECK(sw::persistent_registry(rows)->rows.size()==3);
    CHECK(!sample(x,scope)&&!sw::verify_loaded_registry(x.bytes.data(),x.bytes.size(),rows,0)); // omitted actual persistent ALife row
    offline.redundant_root=true;CHECK(sample(x,scope));
    offline.redundant_root=false;offline.saveable=false;CHECK(sample(x,scope)); // actual stock exclusions
    rows.erase(33);
    {sw::Writer w(&owner,scope);sw::journal_range(&owner,x.j,x.j+13,1,0);
     CHECK(w.registry_begin(&owner,rows));observe_stock_fixture(w,&owner,rows);auto replacement=kit;rows[12]=&replacement;
     CHECK(!w.registry_end(&owner,rows)&&!w.freeze(x.bytes.data(),x.bytes.size(),2,99));rows[12]=&kit;} // recycled native CSE identity
    {sw::Writer w(&owner,scope);sw::journal_range(&owner,x.j,x.j+13,1,0);CHECK(!w.freeze(x.bytes.data(),x.bytes.size(),2,99));} // no fake serialized-only proof
    {sw::Writer w(&owner,scope);sw::journal_range(&owner,x.j,x.j+13,1,0);CHECK(w.registry_begin(&owner,rows));
     CHECK(!w.registry_end(&owner,rows));} // missing actual eligibility/serialization observations
    // A duplicated or re-witnessed virtual call is itself an invalid pass.
    {sw::Writer w(&owner,scope);CHECK(w.registry_begin(&owner,rows));
     w.root_save(&owner,0,reinterpret_cast<std::uintptr_t>(&actor),true);
     w.root_save(&owner,0,reinterpret_cast<std::uintptr_t>(&actor),true);
     CHECK(!w.registry_end(&owner,rows));}
    // Loaded exact registry comparison includes parent, original spawn and section.
    kit.m_tSpawnID++;CHECK(!sw::verify_loaded_registry(x.bytes.data(),x.bytes.size(),rows,0));kit.m_tSpawnID--;
    kit.s_name="other_medkit";CHECK(!sw::verify_loaded_registry(x.bytes.data(),x.bytes.size(),rows,0));kit.s_name="medkit";
    // Two NPCs with the same numeric identity/section are not interchangeable
    // if their native named story instance or creature transform differs.
    actor.children.clear();kit.ID_Parent=UINT16_MAX;kit.s_name="stalker";kit.alias="zaton_named_stalker";
    kit.creature=true;kit.o_Position={4.f,5.f,-6.f};kit.o_Angle={0.f,1.f,2.f};
    const std::array<std::uint32_t,6> pose{sw::float_bits(4.f),sw::float_bits(5.f),sw::float_bits(-6.f),
        sw::float_bits(0.f),sw::float_bits(1.f),sw::float_bits(2.f)};
    const auto named=make(12,UINT16_MAX,"stalker","zaton_named_stalker",pose);
    const auto named_world=sample(named,scope);
    CHECK(named_world&&named_world->objects.size()==2&&named_world->objects[1].transform==pose);
    CHECK(sw::verify_loaded_registry(named.bytes.data(),named.bytes.size(),rows,0));
    kit.alias="zaton_other_stalker";
    CHECK(!sample(named,scope)&&!sw::verify_loaded_registry(named.bytes.data(),named.bytes.size(),rows,0));
    kit.alias="zaton_named_stalker";kit.o_Position.z=-7.f;
    CHECK(!sample(named,scope)&&!sw::verify_loaded_registry(named.bytes.data(),named.bytes.size(),rows,0));
    kit.o_Position.z=-6.f;kit.o_Angle.y=2.f;
    CHECK(!sample(named,scope)&&!sw::verify_loaded_registry(named.bytes.data(),named.bytes.size(),rows,0));
    // Stock inventory UPDATE may legitimately replace spawn position with
    // native physics state. Only the identity, not this transform, is checked.
    kit.creature=false;kit.ID_Parent=0;kit.s_name="medkit";kit.alias.clear();actor.children={12};
    CHECK(sample(x,scope)&&sw::verify_loaded_registry(x.bytes.data(),x.bytes.size(),rows,0));
    // No retained pointer to writer storage or mutable live journal.
    const auto frozen=sample(x,scope);x.bytes.clear();CHECK(frozen&&frozen->objects.size()==2&&frozen->journal.digest==p->journal.digest);
    std::cout<<"immutable same-writer stock object roster and journal; no gameplay authority\n";
}
