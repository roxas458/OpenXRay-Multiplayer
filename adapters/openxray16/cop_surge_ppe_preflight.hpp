#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
namespace oxrmp::cop_surge_av {
// Stock BasicPostProcessAnimator loads a small v1/v2 header, three RGB
// base/three-envelope groups, seven scalar envelopes, then optional v2
// colour-map envelope and zero-terminated name. Preflight bounded mounted
// file structure before giving it to that native loader (which asserts on
// missing/invalid resources). No reimplementation of the animation curve.
inline bool bounded_ppe(const void* bytes,std::size_t n)noexcept{
    if(!bytes||n<4||n>512*1024)return false;
    struct Reader{const unsigned char* p;std::size_t n;
        bool take(unsigned count,std::uint32_t& v){if(count>n)return false;v=0;for(unsigned i=0;i<count;++i)v|=std::uint32_t(p[i])<<(8*i);p+=count;n-=count;return true;}
        bool fp(float& v){static_assert(sizeof(float)==sizeof(std::uint32_t)&&std::numeric_limits<float>::is_iec559);std::uint32_t bits;if(!take(4,bits))return false;std::memcpy(&v,&bits,4);return std::isfinite(v)&&std::abs(v)<=100000.f;}
        bool skip(unsigned count){if(count>n)return false;p+=count;n-=count;return true;}
    } r{static_cast<const unsigned char*>(bytes),n};
    std::uint32_t version{};if(!r.take(4,version)||(version!=1&&version!=2))return false;
    bool length=false;
    const auto envelope=[&](bool positive_keys){std::uint32_t pre{},post{},count{};
        if(!r.take(1,pre)||!r.take(1,post)||pre>5||post>5||!r.take(2,count)||count>4096)return false;
        float first=0.f,last=0.f;
        for(std::uint32_t i=0;i<count;++i){float value{},time{};std::uint32_t shape{};
            if(!r.fp(value)||!r.fp(time)||time<0.f||time>600.f||(i&&time<=last)||!r.take(1,shape)||shape>5||
               (shape!=4&&!r.skip(14))||(positive_keys&&value<=0.f))return false;
            if(!i)first=time;last=time;
        }
        if(count>1&&last>first)length=true;return true;
    };
    for(int color=0;color<3;++color){float base{};if(!r.fp(base))return false;for(int channel=0;channel<3;++channel)if(!envelope(false))return false;}
    for(int scalar=0;scalar<7;++scalar)if(!envelope(scalar==5))return false; // original noise-grain track
    if(version==2){
        if(!envelope(false)||!r.n||r.n>128||r.p[r.n-1]!=0)return false;
        // Reject nonempty unusual colour-map paths rather than creating a
        // new resource reference from a modified local PPE.
        for(std::size_t i=0;i+1<r.n;++i){const auto c=r.p[i];if(!(c>='a'&&c<='z')&&!(c>='A'&&c<='Z')&&!(c>='0'&&c<='9')&&c!='_'&&c!='-'&&c!='\\')return false;}
        r.n=0;
    }
    return length&&!r.n;
}
}
