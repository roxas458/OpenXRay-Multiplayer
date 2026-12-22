#pragma once
namespace oxrmp::environment_render {
// The real CEnvironment and the state-restoration test use this identical scope.
template<class Env,class Desc> class PresentationScope{
    Env* active_=nullptr;
    Desc* selectors_[2]{};bool fx_=false,style_=false;float t_=0,speed_=0;
public:
    PresentationScope()=default;
    PresentationScope(const PresentationScope&)=delete;
    PresentationScope& operator=(const PresentationScope&)=delete;
    void enter(Env& e,Desc* lhs,Desc* rhs,float time,float speed,bool style){
        if(active_)return;
        // The retail OnFrame would have advanced local selectors or ended the
        // local effect; don't stall that independent state underneath the sky.
        if(e.bWFX&&e.wfx_time<=0.f)e.StopWFX();
        e.SelectEnvs(e.GetGameTime());
        selectors_[0]=e.Current[0];selectors_[1]=e.Current[1];t_=e.GetGameTime();speed_=e.fTimeFactor;
        fx_=e.bWFX;style_=e.CurrentEnv.soc_style;
        e.bWFX=false; // SetGameTime otherwise decrements the local WFX timer!
        e.SetGameTime(time,speed);
        e.Current[0]=lhs;e.Current[1]=rhs;e.CurrentEnv.soc_style=style;active_=&e;
    }
    ~PresentationScope(){
        if(!active_)return;
        auto& e=*active_;e.Current[0]=selectors_[0];e.Current[1]=selectors_[1];
        e.SetGameTime(t_,speed_);e.bWFX=fx_;e.CurrentEnv.soc_style=style_;
        // The mixed CurrentEnv & renderer resources deliberately remain live for
        // this frame; the next stock pass replaces them when the lease ends.
    }
};
}
