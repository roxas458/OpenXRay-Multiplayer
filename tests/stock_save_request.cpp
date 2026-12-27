#include "stock_save_request.hpp"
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
    std::cout<<"STOCK_SAVE_REQUEST_OK\n";
}
