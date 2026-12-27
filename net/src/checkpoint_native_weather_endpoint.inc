bool Endpoint::request_checkpoint_native_weather(const native_guest_role::LocalSource& owner){
    namespace rw=remote_live_weather;
    try{
        const auto now=Clock::now();const auto receipt=checkpoint_native_guest_receipt();
        if(!receipt||!p_->checkpoint_scene_guest_open(now)||!p_->checkpoint_motion_guest->owner.same(owner))return false;
        auto& local=*p_->checkpoint_motion_guest;
        if(local.weather_subscription&&(local.weather_mirror.fresh(now)||
            (now>=local.weather_requested_at&&now-local.weather_requested_at<std::chrono::milliseconds(750))))return true;
        if(local.weather_request_serial==UINT64_MAX)return false;
        const auto* grant=p_->checkpoint_guest_grant();if(!grant)return false;
        rw::Frame frame{rw::Op::subscribe,receipt->offer().token,receipt->request_serial(),
            local.weather_request_serial+1,local.acknowledged->grant};
        frame.stage_protocol=true;frame.av_protocol=true;
        if(!p_->checkpoint_weather_send(p_->remote,*grant,std::move(frame)))return false;
        if(!local.weather_subscription)local.weather_subscription=local.acknowledged->grant;
        ++local.weather_request_serial;local.weather_requested_at=now;return true;
    }catch(...){return false;}
}
std::optional<remote_live_weather::Presentation> Endpoint::checkpoint_native_weather_view(const native_guest_role::LocalSource& owner)const{
    const auto now=Clock::now();
    if(!checkpoint_native_guest_receipt()||!p_->checkpoint_scene_guest_open(now)||
       !p_->checkpoint_motion_guest->owner.same(owner)||!p_->checkpoint_motion_guest->weather_subscription)return {};
    return p_->checkpoint_motion_guest->weather_mirror.fresh(now);
}
