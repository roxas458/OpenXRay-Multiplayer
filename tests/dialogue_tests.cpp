#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"dialogue failure at "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    CHECK(wire_version==17 && static_cast<unsigned>(EquipmentSlot::held)==3);
    DialogueOffer offer{3,42,18,19,{{100,"\u0415\u0441\u0442\u044c \u0440\u0430\u0431\u043e\u0442\u0430?"},{101,"Goodbye"}},"\u0421\u044b\u0447"};
    CHECK(valid_dialogue_offer(offer));
    auto bad=offer;bad.options[1].phrase=100;CHECK(!valid_dialogue_offer(bad));
    bad=offer;bad.options.resize(9,{99,"Choice"});CHECK(!valid_dialogue_offer(bad));
    bad=offer;bad.options[0].label="one\ntwo";CHECK(!valid_dialogue_offer(bad));
    bad=offer;bad.options[0].label=std::string("\xc0\xaf",2);CHECK(!valid_dialogue_offer(bad));
    bad=offer;bad.options[0].label="a\xe2\x80\xae" "b";CHECK(!valid_dialogue_offer(bad));
    Message published{Kind::dialogue_offer,1};published.offer=offer;
    auto full=published;full.offer.npc_label.assign(64,'n');full.offer.options.clear();
    for(unsigned i=0;i<64;++i)full.offer.options.push_back({i+1,std::string(96,'a')});
    CHECK(valid_dialogue_offer(full.offer));
    auto big=encode(full);CHECK(big.size()==42+64+64*(9+96) && big.size()>max_packet);
    auto round=decode(big.data(),big.size());CHECK(round && round->offer.options==full.offer.options);
    CHECK(!decode(big.data(),big.size()-1));
    auto over=big;over.push_back(0);CHECK(!decode(over.data(),over.size()));
    auto other=big;other[3]=static_cast<std::uint8_t>(Kind::dialogue_request);CHECK(!decode(other.data(),other.size()));
    full.offer.options.push_back({65,"too many"});CHECK(encode(full).empty());
    Message request{Kind::dialogue_request,2}; request.choice={7,3,42,18,19,100};
    Message reply{Kind::dialogue_reply,2};reply.reply={7,3,DialogueResult::accepted};
    Message event{Kind::dialogue_event,1};event.event={2,request.choice,12,"\u0415\u0441\u0442\u044c \u0440\u0430\u0431\u043e\u0442\u0430?","\u0421\u044b\u0447"};
    Message invite{Kind::dialogue_invite,2};invite.invite={1,42,18,42};
    Message inv_reply{Kind::dialogue_invite_reply,2};inv_reply.invite_reply={1,DialogueResult::accepted};
    auto max_card=event;max_card.event.label.assign(dialogue_label_max,'a');max_card.event.npc_label.assign(dialogue_name_max,'n');
    max_card.event.card={TaskChange::completed,std::string(dialogue_label_max,'t')};
    for(auto m:{published,request,reply,event,invite,inv_reply,max_card}) {
        auto b=encode(m);CHECK(!b.empty() && b.size()<=max_packet);
        auto r=decode(b.data(),b.size());CHECK(r && encode(*r)==b);
        for(std::size_t n=0;n<b.size();++n)CHECK(!decode(b.data(),n));
        b.push_back(0);CHECK(!decode(b.data(),b.size()));
    }
    published.id=2;CHECK(encode(published).empty());
    event.id=2;CHECK(encode(event).empty());
    request.id=1;CHECK(encode(request).empty());
    reply.reply.result=static_cast<DialogueResult>(192);CHECK(encode(reply).empty());
    published.id=1;published.offer.options.clear();published.offer.npc=published.offer.dialogue=0;published.offer.npc_label.clear();
    CHECK(!encode(published).empty());
    published.offer.npc=5;CHECK(encode(published).empty());
}
