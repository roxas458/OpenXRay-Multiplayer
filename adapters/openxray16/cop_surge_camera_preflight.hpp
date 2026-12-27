#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
namespace oxrmp::cop_surge_av {
// Single ordinary uncompressed object-motion chunk; native COMotion reads
// the exact same name/frame/fps, version and six stock envelope channels.
// This only bounds the installed resource, never reconstructs its motion.
inline bool bounded_camera_motion(const void* bytes,std::size_t n)noexcept{
    if(!bytes||n<8||n>512*1024)return false;
    struct Reader{const unsigned char* p;std::size_t n;
        bool take(unsigned count,std::uint32_t& v){if(count>n)return false;v=0;for(unsigned i=0;i<count;++i)v|=std::uint32_t(p[i])<<(8*i);p+=count;n-=count;return true;}
        bool fp(float& v){static_assert(sizeof(float)==sizeof(std::uint32_t)&&std::numeric_limits<float>::is_iec559);std::uint32_t bits;if(!take(4,bits))return false;std::memcpy(&v,&bits,4);return std::isfinite(v);}
        bool skip(unsigned count){if(count>n)return false;p+=count;n-=count;return true;}
    } r{static_cast<const unsigned char*>(bytes),n};
    std::uint32_t chunk{},size{};if(!r.take(4,chunk)||chunk!=0x1100||!r.take(4,size)||size!=r.n)return false;
    std::size_t name=0;while(name<r.n&&name<128&&r.p[name])++name;
    if(name>=r.n||name>=128||!r.skip(static_cast<unsigned>(name+1)))return false;
    std::uint32_t first{},last{},version{};float fps{};
    if(!r.take(4,first)||!r.take(4,last)||last<=first||!r.fp(fps)||fps<1.f||fps>240.f||double(last-first)/fps>600.||
       !r.take(2,version)||(version!=3&&version!=4&&version!=5))return false;
    const auto old=version==3;bool moving=false;
    for(int channel=0;channel<6;++channel){
        std::uint32_t pre{},post{},count{};
        if(!r.take(old?4:1,pre)||!r.take(old?4:1,post)||pre>5||post>5||!r.take(old?4:2,count)||count>4096)return false;
        float prev=0.f;
        for(std::uint32_t i=0;i<count;++i){
            float value{},time{};std::uint32_t shape{};
            if(!r.fp(value)||std::abs(value)>(channel<3?2.f:6.284f)||!r.fp(time)||time<0.f||time>600.f||
               (i&&time<=prev)||!r.take(old?4:1,shape)||shape>5)return false;
            if(old){for(int k=0;k<7;++k){float p{};if(!r.fp(p)||std::abs(p)>32.f)return false;}}
            else if(shape!=4&&!r.skip(14))return false;
            prev=time;if(i&&time>0.f)moving=true;
        }
    }
    return moving&&!r.n;
}
}
