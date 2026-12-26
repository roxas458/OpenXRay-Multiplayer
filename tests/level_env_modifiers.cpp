#include "oxrmp/level_env_modifiers.hpp"
#include <cassert>
#include <limits>
#include <vector>
using namespace oxrmp::level_env_modifiers;
using Bytes=std::vector<std::uint8_t>;
namespace {
void put(Bytes& b,std::uint32_t x){for(unsigned n=0;n<4;++n)b.push_back(std::uint8_t(x>>(n*8)));}
void real(Bytes& b,float x){std::uint32_t u;std::memcpy(&u,&x,4);put(b,u);}
void row(Bytes& b,std::uint32_t id,bool newer,float radius=10.f){put(b,id);put(b,newer?78:76);for(unsigned n=0;n<19;++n)real(b,n==3?radius:1.f);if(newer){b.push_back(255);b.push_back(255);}}
}
int main(){
    const auto empty=scan(nullptr,0);if(!empty||!empty->rows.empty())return 1;
    Bytes old;row(old,0,false);row(old,1,false,0.f);auto a=scan(old.data(),old.size());if(!a||a->version!=0x15||a->rows.size()!=2||a->rows[0].offset!=8)return 2;
    Bytes newer;put(newer,0);put(newer,4);put(newer,0x16);row(newer,1,true);auto b=scan(newer.data(),newer.size());if(!b||b->version!=0x16||b->rows.size()!=1||b->rows[0].offset!=20)return 3;
    auto truncated=newer;truncated.pop_back();if(scan(truncated.data(),truncated.size()))return 4;
    auto sparse=newer;sparse[12]=2;if(scan(sparse.data(),sparse.size()))return 5;
    auto bad_version=newer;bad_version[8]=0xff;if(scan(bad_version.data(),bad_version.size()))return 6;
    Bytes bad;row(bad,0,false,std::numeric_limits<float>::quiet_NaN());if(scan(bad.data(),bad.size()))return 7;
    Bytes negative;row(negative,0,false,-1.f);if(scan(negative.data(),negative.size()))return 8;
    Bytes too_many;for(std::uint32_t i=0;i<max_rows+1;++i)row(too_many,i,false);if(scan(too_many.data(),too_many.size()))return 9;
    return 0;
}
