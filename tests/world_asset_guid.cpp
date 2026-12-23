#include "world_asset_guid.hpp"
#include <cstring>
#include <iostream>
#include <vector>
namespace w=oxrmp::world_asset;
using Bytes=std::vector<std::uint8_t>;
void n(Bytes& b,std::uint64_t x,int l){for(int i=0;i<l;++i){b.push_back(x&255);x>>=8;}}
void ck(Bytes& b,std::uint32_t id,const Bytes& data){n(b,id,4);n(b,data.size(),4);b.insert(b.end(),data.begin(),data.end());}
Bytes fixture(std::uint32_t sv=10,std::uint8_t gv=10,bool agree=true){
    Bytes b,h,g;n(h,sv,4);n(h,11,8);n(h,12,8);n(h,21,8);n(h,22,8);n(h,445,4);n(h,3,4);
    n(g,gv,1);n(g,256,2);n(g,8,4);n(g,1,4);n(g,agree?21:88,8);n(g,22,8);n(g,3,1);n(g,0,8);
    ck(b,0,h);ck(b,1,Bytes(410,0));ck(b,2,Bytes(222,0));ck(b,3,Bytes(333,0));ck(b,4,g);return b;
}
#define CHECK(b) do{if(!(b)){std::cerr<<"GUID failure at "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
    unsigned count=0;std::size_t volume=0;const oxrmp::party_profile::World expected{{11,12},{21,22}};
    auto get=[&](const Bytes& bytes){auto read=[&](std::uint64_t off,void* out,std::size_t size){
        ++count;volume+=size;if(off>bytes.size()||size>bytes.size()-off)return false;
        std::memcpy(out,bytes.data()+off,size);return true;};return w::parse(bytes.size(),read);};
    auto data=fixture();const auto result=get(data);
    CHECK(result&&*result==expected&&count==7&&volume==112);
    CHECK(!get(fixture(9))&&!get(fixture(10,11))&&!get(fixture(10,10,false)));
    for(std::size_t len=0;len<data.size();++len)CHECK(!get(Bytes(data.begin(),data.begin()+len)));
    auto x=data;x.push_back(0);CHECK(!get(x));x=data;x[3]=0x80;CHECK(!get(x));x=data;x[4]=0xff;CHECK(!get(x));
    x=data;x[52]=0;CHECK(!get(x));x=data;std::fill(x.begin()+12,x.begin()+28,0);CHECK(!get(x));
    CHECK(w::compare(result,expected)==w::Status::matched);
    CHECK(w::compare(result,{{11,12},{99,22}})==w::Status::mismatch);
    CHECK(w::compare({},expected)==w::Status::unverified);
    CHECK(w::bounded_entry(64ull<<20,32ull<<20)&&w::bounded_entry(128u<<10,1024));
    CHECK(!w::bounded_entry((64ull<<20)+1,32ull<<20)&&!w::bounded_entry(64ull<<20,(32ull<<20)+1));
    CHECK(!w::bounded_entry((128u<<10)+1,1024)&&!w::bounded_entry(1024,0)&&!w::bounded_entry(112,112));
    CHECK(!w::bounded_entry(UINT64_MAX,UINT64_MAX));
    for(auto s:{w::Status::unverified,w::Status::compressed,w::Status::mismatch,w::Status::checking})CHECK(!w::matched(s));
    std::cout<<"FIXED_LOCAL_COP_WORLD_GUIDS_TWO_HEADERS_BOUNDED_READS_NEGATIVES_OK\n";
}
