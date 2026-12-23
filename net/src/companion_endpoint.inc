// The durable member is chosen by a trusted local enrollment, NOT by any
// packet. Always derive link liveness/id from this exact host's ENet state.
bool Endpoint::companion_configure(personal::Guid campaign,personal::Guid story){
    return p_->server&&is_ready()&&ground_generation()&&p_->companion_book.configure(p_->profile,campaign,story);
}
std::optional<companion::Lease> Endpoint::companion_enroll(std::uint64_t peer,const personal::Binding& key,const companion::Evidence& actor){
    if(!p_->server||!is_ready()||p_->travel_frozen||actor.authority_.endpoint!=this||actor.authority_.world!=ground_generation())return {};
    return p_->companion_book.enroll(ground_generation(),
        [this](std::uint64_t id){return p_->companion_live_link(id);},peer,key,actor);
}
bool Endpoint::companion_matches(const companion::Lease& lease,std::uint64_t peer,const companion::Evidence& actor){
    if(!p_->server||!is_ready()||p_->travel_frozen||actor.authority_.endpoint!=this||actor.authority_.world!=ground_generation())return false;
    return p_->companion_book.matches(ground_generation(),
        [this](std::uint64_t id){return p_->companion_live_link(id);},lease,peer,actor);
}
bool Endpoint::companion_matches(const companion::Lease& lease,std::uint64_t peer,const companion::Evidence& actor,const personal::Binding& member){
    if(!p_->server||!is_ready()||p_->travel_frozen||actor.authority_.endpoint!=this||actor.authority_.world!=ground_generation())return false;
    return p_->companion_book.matches(ground_generation(),
        [this](std::uint64_t id){return p_->companion_live_link(id);},lease,peer,actor,&member);
}
