#include "oxrmp/protocol.hpp"
#include <algorithm>
using namespace oxrmp;
int main() {
    Profile profile{Game::call_of_pripyat,std::string(128,'a'),std::string(128,'b'),wire_version};
    std::vector<Message> records{{Kind::hello,0,profile},{Kind::welcome,2},{Kind::reject,1},{Kind::joined,2},{Kind::left,2},{Kind::ready,2}};
    Message pose{Kind::pose,2}; pose.pose={1,{-100000000,100000000,0},{0,0,1000},0}; records.push_back(pose);
    Message action{Kind::action,2}; action.action={1,Motion::jump}; records.push_back(action);
    Message interaction{Kind::interact,2}; interaction.interaction={1,5,1,ObjectAction::open}; records.push_back(interaction);
    Message world{Kind::world_snapshot,1}; world.world={5,{ObjectKind::container,true,false,1}}; records.push_back(world);
    Message transfer{Kind::item_transfer,2}; transfer.transfer={1,6,1,{OwnerKind::player,2}}; records.push_back(transfer);
    Message item{Kind::item_snapshot,1}; item.item={6,7,{OwnerKind::ground,0},1}; records.push_back(item);
    Message contents{Kind::contents_snapshot,1}; contents.contents={5,1,{}};
    records.push_back(contents);
    for(unsigned n=1;n<=24;++n) contents.contents.sections.push_back({n,1});
    records.push_back(contents);
    Message native{Kind::native_item,1}; native.native={1,2,3,1,NativeLocation::ground,1000,{-100000000,100000000,0}}; records.push_back(native);
    if(decode(nullptr,0) || !encode({Kind::welcome,1}).empty() || !encode({Kind::reject,2}).empty()) return 1;
    for(const auto& record:records) {
        const auto bytes=encode(record);
        if(bytes.empty() || bytes.size()>max_packet) return 2;
        auto decoded=decode(bytes.data(),bytes.size());
        if(!decoded || encode(*decoded)!=bytes) return 3;
        for(std::size_t n=0;n<bytes.size();++n) if(decode(bytes.data(),n)) return 4;
        auto extra=bytes; extra.push_back(0);
        if(decode(extra.data(),extra.size())) return 5;
    }
    // A shortened contents snapshot can be structurally valid only when its
    // declared count also matches. Truncation above never changes that count.
    Bytes oversized(max_packet+1,0);
    if(decode(oversized.data(),oversized.size())) return 6;
    if(encode(records.front()).size()!=267 || encode(contents).size()!=265) return 7;
    return 0;
}
