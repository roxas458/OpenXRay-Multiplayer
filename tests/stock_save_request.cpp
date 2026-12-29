#include "stock_save_request.hpp"
#include "stock_route_autosave.hpp"
#include <iostream>
#include <vector>
namespace sr=oxrmp::stock_save_request;
#define CHECK(v) do{if(!(v)){std::cerr<<"stock save request line "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
    const auto packet=[](std::string value,unsigned flag){std::vector<unsigned char> bytes(value.begin(),value.end());bytes.push_back(0);bytes.push_back(static_cast<unsigned char>(flag));return bytes;};
    auto manual=packet("My shared save",1),quick=packet("User - quicksave",0),localized=packet("User - "+std::string(1,char(0xc0)),1);
    auto a=sr::decode(manual.data(),manual.size()),b=sr::decode(quick.data(),quick.size()),c=sr::decode(localized.data(),localized.size());
    CHECK(a&&a->slot=="My shared save"&&a->update&&b&&b->slot=="User - quicksave"&&!b->update&&c&&c->slot.back()==char(0xc0));
    for(auto invalid:{"", "..\\another", "../another", "C:\\file", "abc:stream", "NUL.file", "com1", "bad.", "bad ", "OXrmp_cp_154_1_2_3"}){
        auto bad=packet(invalid,1);CHECK(!sr::decode(bad.data(),bad.size()));
    }
    auto bad_flag=packet("real",2);CHECK(!sr::decode(bad_flag.data(),bad_flag.size()));
    auto embedded=packet(std::string("ab\0cd",5),1);CHECK(!sr::decode(embedded.data(),embedded.size()));
    auto missing=packet("real",1);missing.pop_back();CHECK(!sr::decode(missing.data(),missing.size()));
    const auto long_name=packet(std::string(sr::max_basename,'x'),1),too_long=packet(std::string(sr::max_basename+1,'x'),1);
    CHECK(sr::decode(long_name.data(),long_name.size())&&!sr::decode(too_long.data(),too_long.size()));
    namespace ra=oxrmp::stock_route_autosave;
    CHECK(ra::rules.size()==11&&ra::find("jup_b15_zulus_go_to_pripyat","1")&&
          ra::find("jup_b15_zulus_go_to_pripyat","2")&&!ra::find("jup_b15_zulus_go_to_pripyat","3"));
    const std::string slot="User - Guide to Jupiter";
    ra::Attempt missing_save(slot,true);CHECK(!missing_save.settled());
    ra::Attempt failed_save(slot,true);failed_save.packet(slot,1);failed_save.feedback(slot.c_str(),1,false);CHECK(!failed_save.settled());
    ra::Attempt wrong_slot(slot,true);wrong_slot.packet(slot,1);wrong_slot.feedback("User - unrelated",1,true);wrong_slot.feedback(slot.c_str(),1,true);CHECK(!wrong_slot.settled());
    ra::Attempt stale(slot,true);stale.packet(slot,2);stale.feedback(slot.c_str(),1,true);CHECK(!stale.settled());
    ra::Attempt orphan_feedback(slot,true);orphan_feedback.feedback(slot.c_str(),1,true);CHECK(!orphan_feedback.settled());
    ra::Attempt exact(slot,true);CHECK(exact.matches(slot));
    ra::active=&exact;CHECK(ra::owns_slot(slot)&&!ra::owns_slot("other"));
    ra::observe_packet(slot,2);ra::observe_feedback(slot.c_str(),2,true);CHECK(exact.settled());
    ra::active=nullptr;CHECK(!ra::owns_slot(slot));
    // Duplicate/unrelated feedback never upgrades a rejected departure or
    // permits bypassing the actual native mandatory save.
    exact.feedback(slot.c_str(),2,true);CHECK(!exact.settled());
    ra::Attempt disabled(slot,false);CHECK(disabled.settled());
    disabled.feedback(slot.c_str(),1,true);CHECK(!disabled.settled());
    // A selected remote departure cannot consume an older/common save
    // without the exact member image and subsequent native retirement.
    ra::RemoteEscrow no_capture;no_capture.retire();CHECK(!no_capture.consume(true,true));
    ra::RemoteEscrow not_retired;not_retired.capture();CHECK(!not_retired.consume(true,true));
    ra::RemoteEscrow bad_save;bad_save.capture();bad_save.retire();CHECK(!bad_save.consume(false,true)&&!bad_save.consume(true,true));
    ra::RemoteEscrow foreign_scene;foreign_scene.capture();foreign_scene.retire();CHECK(!foreign_scene.consume(true,false));
    ra::RemoteEscrow duplicate_capture;duplicate_capture.capture();duplicate_capture.capture();duplicate_capture.retire();CHECK(!duplicate_capture.consume(true,true));
    ra::RemoteEscrow selected;selected.capture();CHECK(selected.captured());selected.retire();CHECK(selected.consume(true,true)&&!selected.consume(true,true));
    std::cout<<"STOCK_SAVE_REQUEST_OK\n";
}
