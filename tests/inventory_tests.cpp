#include "oxrmp/protocol.hpp"
using namespace oxrmp;
int main() {
    InventoryLedger ledger;
    ItemState i{1,20,{OwnerKind::ground,0},1};
    if(!ledger.add(i) || ledger.add(i)) return 1;
    ItemTransfer t{1,1,1,{OwnerKind::player,2}};
    if(ledger.transfer(2,t,false) || !ledger.transfer(2,t,true) || ledger.transfer(2,t,true)) return 2;
    t={2,1,2,{OwnerKind::player,3}};
    if(ledger.transfer(3,t,true) || !ledger.transfer(2,t,true)) return 3;
    t={3,1,3,{OwnerKind::ground,0}};
    if(!ledger.transfer(3,t,true) || ledger.get(1)->revision!=4) return 4;
    InventoryMirror mirror;
    if(!mirror.apply(*ledger.get(1)) || mirror.apply(i)) return 5;
    Message m{Kind::item_snapshot,1}; m.item=*ledger.get(1);
    auto b=encode(m); auto d=decode(b.data(),b.size());
    if(b.size()!=41 || !d || d->item.revision!=4) return 6;
    m={Kind::item_transfer,3}; m.transfer=t; b=encode(m); d=decode(b.data(),b.size());
    if(b.size()!=37 || !d || d->transfer.destination.kind!=OwnerKind::ground) return 7;
    m={Kind::contents_snapshot,1}; m.contents={42,1,{{10,2},{20,1}}};
    b=encode(m); d=decode(b.data(),b.size());
    if(b.size()!=45 || !d || d->contents.sections!=m.contents.sections) return 8;
    for(std::size_t n=0;n<b.size();++n) if(decode(b.data(),n)) return 9;
    ContentsMirror cm;
    if(!cm.apply(m.contents) || cm.apply(m.contents)) return 10;
    m.contents.revision=2; m.contents.sections.clear();
    if(!cm.apply(m.contents) || !cm.get(42)->sections.empty()) return 11;
    m.contents.sections={{20,1},{10,1}}; if(!encode(m).empty()) return 12;
    m.id=2; m.contents.sections.clear(); if(!encode(m).empty()) return 13;
    ItemState held{2,20,{OwnerKind::player,8},1};
    if(!ledger.add(held)) return 14;
    auto released=ledger.release_player(8);
    if(released.size()!=1 || released[0].owner.kind!=OwnerKind::ground || released[0].revision!=2 || !ledger.release_player(8).empty()) return 15;
    return 0;
}
