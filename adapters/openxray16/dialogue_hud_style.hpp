#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>

// Screen-space layout only. No engine state or texture pointers. Keep the
// ordinary notification outside the original widescreen dialogue frame, and
// give an explicitly opened answer list additional width.
namespace oxrmp::dialogue_hud_style {
struct Metrics {
    float left{},right{},top{},limit{},pad{},gap{},line{},scale{};
    float width()const noexcept{return right-left;}
    float text_width()const noexcept{return std::max(0.f,width()-2.f*pad);}
    std::size_t rows(float at)const noexcept{
        if(!std::isfinite(at)||line<=0.f||at<top||at>=limit)return 0;
        return static_cast<std::size_t>(std::max(0.f,std::floor((limit-at-2.f*pad)/line)));
    }
    float bottom(float at,std::size_t count)const noexcept{
        return std::min(limit,at+pad*2.f+line*static_cast<float>(count));
    }
};
inline Metrics metrics(float w,float h,float line,bool replies)noexcept{
    if(!std::isfinite(w)||!std::isfinite(h)||!std::isfinite(line)||w<160.f||h<100.f)return {};
    const float scale=std::clamp(h/1080.f,.55f,1.5f);
    const float right=w*.978f;
    const float fraction=replies?(w<900.f?.68f:.43f):(w<900.f?.48f:.32f);
    const float target=(replies?610.f:460.f)*scale;
    const float width=std::min(w*fraction,target);
    return {right-width,right,h*.052f,h*.83f,std::clamp(h*.010f,5.f,14.f),
        std::clamp(h*.007f,4.f,10.f),std::max(12.f,line),scale};
}
// The guest's current choices and the voluntary watcher are drawn below
// the accepted speech feed. Adapt to the actual font and screen instead of
// moving an overflowing menu back into already painted notifications.
struct Regions{Metrics speech,lower;};
inline Regions managed_regions(float w,float h,float line,std::size_t options,bool watching)noexcept{
    Regions r{metrics(w,h,line,false),metrics(w,h,line,true)};
    r.lower.limit=h*.94f;
    if(r.lower.width()<=0.f)return {};
    const float wanted=h*.46f;
    const auto rows=std::min<std::size_t>(options,8)+2;
    const float earlier=r.lower.limit-r.lower.pad*2.f-r.lower.line*float(rows);
    r.lower.top=watching?wanted:options?std::max(r.speech.top,std::min(wanted,earlier)):wanted;
    r.speech.limit=std::min(r.speech.limit,r.lower.top-r.speech.gap);
    return r;
}
}
