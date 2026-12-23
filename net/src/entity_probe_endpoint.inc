bool Endpoint::observe_entity(const entity_probe::Source& s,const entity_probe::Stalker& row){
    if(!p_->matching_source(s)||!entity_probe::valid(row)||p_->entity_retired||p_->entity_seq>=UINT32_MAX-1)return false;
    if(p_->entity_row){
        const auto& prior=*p_->entity_row;if(!entity_probe::identity(prior,row))return false;
        if(prior.graph==row.graph&&prior.node==row.node&&prior.values==row.values)return true;
    }
    p_->entity_row=row;++p_->entity_seq;return true;
}
bool Endpoint::retire_entity(const entity_probe::Source& s,std::uint16_t entity,std::uint32_t ordinal){
    if(!p_->matching_source(s)||!p_->entity_row||p_->entity_retired||p_->entity_row->ordinal!=ordinal||p_->entity_row->entity!=entity)return false;
    p_->entity_retired=true;++p_->entity_seq;return true;
}
bool Endpoint::subscribe_entity(){
    if(!dropin_snapshot_complete()||!p_->remote_offer||p_->entity_requested)return false;
    if(!send_bytes(p_->remote,entity_probe::wire::subscription(p_->remote_offer->token)))return false;
    p_->entity_requested=true;return true;
}
std::optional<entity_probe::Frame> Endpoint::entity_view()const{
    return dropin_snapshot_complete()&&p_->entity_requested?p_->entity_mirror.view():std::nullopt;
}
