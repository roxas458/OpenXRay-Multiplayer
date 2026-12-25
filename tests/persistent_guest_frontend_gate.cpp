#include "persistent_guest_frontend.hpp"
#include <iostream>
#include <stdexcept>
#include <string>
using namespace oxrmp::guest_frontend;
#define CHECK(b) do{if(!(b))throw std::runtime_error(std::string("frontend route line ")+std::to_string(__LINE__)+": " #b);}while(false)
int main()try{
    int level{},other{};
    Reservation normal(false);
    CHECK(normal.claim(&level)==Claim::ordinary);
    CHECK(normal.start(&level,false,false)==Start::ordinary);
    CHECK(normal.start(&level,true,true)==Start::ordinary);
    auto denied=[&](const void* attached,bool sentinel,bool enabled){
        Reservation selected(true);CHECK(selected.claim(&level)==Claim::restricted);
        CHECK(selected.start(attached,sentinel,enabled)==Start::refused);
        CHECK(selected.start(&level,true,true)==Start::refused);
    };
    denied(&other,true,true);denied(&level,false,true);denied(&level,true,false);
    Reservation duplicate(true);CHECK(duplicate.claim(&level)==Claim::restricted);
    CHECK(duplicate.claim(&other)==Claim::refused&&duplicate.start(&level,true,true)==Start::refused);
    Reservation selected(true);CHECK(selected.claim(&level)==Claim::restricted);
    CHECK(selected.start(&level,true,true)==Start::restricted);
    CHECK(selected.start(&level,true,true)==Start::refused);
    Reservation missing(true);CHECK(missing.start(&level,true,true)==Start::refused);
    Reservation null_level(true);CHECK(null_level.claim(nullptr)==Claim::refused);
    std::cout<<"verified local route reservation: deny-only exact Level and one-shot start; no gameplay admission\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
