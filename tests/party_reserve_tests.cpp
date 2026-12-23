#include "oxrmp/party_reserve.hpp"
#include "oxrmp/party_reserve_store.hpp"
#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
using namespace oxrmp::reserve;
#define CHECK(x) do { if(!(x)){std::cerr<<"line "<<__LINE__<<": " #x "\n";return 1;} }while(false)
int main(){
    Item med{100,handoff::Section::medkit,0x3f800000u,1,1};
    Item band{500,handoff::Section::bandage,0x3f000000u,2,2};
    Ledger bag; CHECK(bag.mark(med,{})); CHECK(!bag.mark(med,{})); CHECK(bag.mark(band,{9,2,0}));
    auto total=bag.counts();CHECK(total.general[1]==1 && total.task[0]==1);
    Message msg{Kind::reserve_snapshot,1};msg.reserve_counts=total;
    auto wire=oxrmp::encode(msg);CHECK(wire.size()==18 && oxrmp::decode(wire.data(),wire.size())->reserve_counts==total);
    CHECK(!oxrmp::decode(wire.data(),wire.size()-1));wire[17]=33;CHECK(!oxrmp::decode(wire.data(),wire.size()));
    msg.id=2;CHECK(oxrmp::encode(msg).empty());msg.id=1;msg.reserve_counts.task[2]=31;CHECK(oxrmp::encode(msg).empty());
    auto old=encode(bag,"world1");CHECK(!old.empty()); CHECK(!decode(old.data(),old.size(),"world2"));
    auto restored=decode(old.data(),old.size(),"world1");CHECK(restored && restored->counts()==total);
    for(std::size_t n=0;n<old.size();++n)CHECK(!decode(old.data(),n,"world1"));
    auto bad=old;bad.push_back(1);CHECK(!decode(bad.data(),bad.size(),"world1"));
    // On load only observations of the actual backpack survive. A spent item,
    // a replaced object at the same native ID, or a now-scripted item is dropped.
    auto live=med;live.condition=0;
    restored->reconcile([&](uint16_t id)->std::optional<Item>{return id==100?std::optional<Item>(live):std::nullopt;});
    CHECK(restored->size()==0 && bag.size()==2);CHECK(bag.erase(100));CHECK(!bag.erase(100));
    // A native drop/destroy invalidates a reservation immediately; picking up an
    // indistinguishable item in the next frame may not restore it.
    Store st;auto inventory=[&](uint16_t id)->std::optional<Item>{return id==100?std::optional<Item>(med):std::nullopt;};
    st.refresh("world1",inventory);CHECK(st.mark(med,{}));auto saved=st.save();
    CHECK(st.erase(100));st.refresh("world1",inventory);CHECK(!st.marked(100));
    auto chunk=[](const auto& blob){std::vector<uint8_t> v;
        for(auto word:{chunk_tag,static_cast<uint32_t>(blob.size())})for(unsigned i=0;i<4;++i)v.push_back(static_cast<uint8_t>(word>>(8*i)));
        v.insert(v.end(),blob.begin(),blob.end());return v;};
    auto tlv=chunk(saved);auto data=load_chunk(tlv.data(),tlv.size());CHECK(data==saved);
    st.loaded(data);CHECK(st.save().empty());st.refresh("world1",inventory);CHECK(st.marked(100));
    st.loaded(data);st.refresh("otherworld",inventory);CHECK(!st.marked(100));
    st.loaded(data);st.refresh("world1",[](uint16_t)->std::optional<Item>{return {};});CHECK(!st.marked(100));
    auto duplicate=tlv;duplicate.insert(duplicate.end(),tlv.begin(),tlv.end());CHECK(load_chunk(duplicate.data(),duplicate.size()).empty());
    tlv[3]|=128u;CHECK(load_chunk(tlv.data(),tlv.size()).empty());tlv.pop_back();CHECK(load_chunk(tlv.data(),tlv.size()).empty());
    auto invalid=med;invalid.type=handoff::Section::unknown;CHECK(!bag.mark(invalid,{}));
    invalid=med;invalid.remaining=3;CHECK(!bag.mark(invalid,{}));
    invalid=med;invalid.local=UINT16_MAX;CHECK(!bag.mark(invalid,{}));
    invalid=med;invalid.condition=0x7f800000;CHECK(!bag.mark(invalid,{}));
    for(unsigned i=0;i<31;++i){auto it=med;it.local=i;CHECK(bag.mark(it,{}));}
    CHECK(bag.size()==32);med.local=32;CHECK(!bag.mark(med,{}));return 0;
}
