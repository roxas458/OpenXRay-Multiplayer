#include "save_world_witness.hpp"
#include <iostream>
using namespace oxrmp;
namespace sw=save_world_witness;
using B=std::vector<std::uint8_t>;
#define CHECK(x) do{if(!(x)){std::cerr<<"save witness failed at "<<__LINE__<<'\n';return 1;}}while(false)
void le(B& b,std::uint64_t v,unsigned n){while(n--){b.push_back(std::uint8_t(v));v>>=8;}}
void append(B& b,const B& o){b.insert(b.end(),o.begin(),o.end());}
void tlv(B& b,unsigned id,const B& o){le(b,id,4);le(b,o.size(),4);append(b,o);}
B packet(unsigned id,unsigned parent,const char* section){
    B b{1,0};while(*section)b.push_back(*section++);b.push_back(0);b.push_back(0);
    b.resize(b.size()+28);le(b,id,2);le(b,parent,2);le(b,65535,2);le(b,33,2);
    le(b,128,2);le(b,1,2);le(b,1,2);le(b,0,2);le(b,3,2);le(b,3,2);b.push_back(7);return b;
}
struct Example{B bytes;std::size_t j{};};
Example make(unsigned child=12,unsigned parent=0){
    B o;le(o,2,4);for(auto p:{packet(0,65535,"actor"),packet(child,parent,"medkit")}){
        le(o,p.size(),2);append(o,p);le(o,3,2);append(o,{0,0,77});
    }
    Example x;tlv(x.bytes,2,o);x.j=x.bytes.size()+8+2; // other stock registries precede/follow journal
    tlv(x.bytes,9,{42,42,1,0,0,0,0,0,0,0,0,0,0,0,0,99});return x;
}
int main(){
    const sw::Scope scope{{{1,2},{3,4}},7,19,0,{1,22}};
    const party_profile::Guid campaign{8,9};
    bootstrap::BaselineId base{7,19,123,128,5};
    int owner=0,other=0;auto sample=[&](const Example& x,sw::Scope c){
        sw::Writer w(&owner,c);sw::journal_range(&owner,x.j,x.j+13,1,0);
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
    {sw::Writer w(&owner,scope);sw::journal_range(&owner,x.j,x.j+13,1,0);CHECK(w.freeze(x.bytes.data(),x.bytes.size(),2,99));CHECK(!w.freeze(x.bytes.data(),x.bytes.size(),2,99));}
    // No retained pointer to writer storage or mutable live journal.
    const auto frozen=sample(x,scope);x.bytes.clear();CHECK(frozen&&frozen->objects.size()==2&&frozen->journal.digest==p->journal.digest);
    std::cout<<"immutable same-writer stock object roster and journal; no gameplay authority\n";
}
