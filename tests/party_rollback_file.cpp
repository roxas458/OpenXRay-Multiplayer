#include "party_rollback_file.hpp"
#include "party_life.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
namespace fs=std::filesystem;
using namespace oxrmp;
int main() {
    const auto root=fs::temp_directory_path()/("oxrmp-rescue-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(root);
    struct Cleanup {fs::path d;~Cleanup(){std::error_code e;fs::remove_all(d,e);}} cleanup{root};
    const checkpoint_file::Header h{0xffffffffu,410,421}; const unsigned char p[]={0x0,0x27,0xdf,0x81};
    using namespace party_disk;
    auto first=capture(h.data(),p,sizeof(p));
    if(!first || !first->receipt || first->bytes.size()!=sizeof(h)+sizeof(p))return 1;
    auto bad=h; bad[0]=0;
    if(capture(bad.data(),p,sizeof(p))||capture(h.data(),nullptr,20)||capture(h.data(),p,0))return 2;
    const auto slot=slot_name(123,1,2);
    if(slot_name(0,1,2)!=""||slot_name(1,0,2)!=""||slot_name(1,1,0)!=""||slot==slot_name(123,1,3))return 3;
    if(matches_disk(root,slot,*first)||publish(root,"../solo",*first)||!publish(root,slot,*first))return 4;
    if(!matches_disk(root,slot,*first)||publish(root,slot,*first)||matches_disk(root,"../solo",*first))return 5;
    const party_disk::Previous previous{slot,first};
    if(previous.challenge(root,slot_name(123,2,2),first->receipt)||
       previous.challenge(root,slot,first->receipt+1)||previous.challenge(root,slot,first->receipt)!=first)return 11;
    const auto path=root/(slot+".scop");
    { std::fstream f(path,std::ios::in|std::ios::out|std::ios::binary);f.seekp(-1,std::ios::end);f.put('x'); }
    if(matches_disk(root,slot,*first)||previous.challenge(root,slot,first->receipt))return 6;
    if(first->bytes.back()!=p[3])return 7; // immutable capture independent of disk
    { std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(first->bytes.data()),static_cast<std::streamsize>(first->bytes.size()-1)); }
    if(matches_disk(root,slot,*first))return 8;
    { std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(first->bytes.data()),static_cast<std::streamsize>(first->bytes.size()));f.put('x'); }
    if(matches_disk(root,slot,*first))return 9;
    if(matches_disk(root,slot_name(123,2,2),*first))return 10;
    party_life::Window life;life.start();life.sample(false);
    if(life.take(true))return 12; // joining dead does not invent an edge
    life.sample(true);life.sample(false);if(life.take(false)||!life.take(true)||life.take(true))return 13;
    life.sample(true);life.sample(false);life.sample(true);if(life.take(true))return 14; // no longer dead
    life.sample(false);life.stop();life.start();life.sample(false);if(life.take(true))return 15; // new session
    std::cout<<"NATIVE_ROLLBACK_EXACT_SAVE_BYTES_OK\n";
}
