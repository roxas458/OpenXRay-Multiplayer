// Optional independent OV8 receipt. Explicitly subscribed in the exact
// retained managed-role request; old NPSB/OV4 viewers see no new packets.
bool solved_body_live(ENetPeer* peer,const Probe& p,Clock::time_point now)const{
    const auto current=host_role_scope(peer,p,now);if(!current)return false;
    const auto& a=p.control->native_guest;const auto& s=a.solved_body;
    return a.role.request&&!a.role.retired&&s.request&&!s.retired&&native_guest_role::follows(*a.role.request,*s.request)&&
        native_guest_role::follows(*s.request,*current)&&s.source&&s.source->alive()&&s.last&&
        now>=s.verified_at&&now-s.verified_at<native_guest_source_ttl&&(!a.role.solved||a.role.solved->role==s.last->solved.role);
}
void flush_native_solved_body(ENetPeer* peer,Probe& p,Clock::time_point now){
    namespace ns=native_solved_body;
    if(!p.control||!p.native_guest_capable)return;
    auto& a=p.control->native_guest;auto& s=a.solved_body;if(!s.request)return;
    if((s.source&&!solved_body_live(peer,p,now))||a.role.retired||!host_role_scope(peer,p,now))s.retired=true;
    if(!s.retired||s.withdrawn)return;
    if(!s.sent||s.sent->sequence==UINT32_MAX){s.withdrawn=true;return;}
    if(!probe_control_room(peer))return;
    auto f=*s.sent;f.op=ns::Op::withdraw;f.sample.reset();f.psyche_protocol=false;++f.sequence;if(send_bytes(peer,ns::wire::encode(f)))s.withdrawn=true;
}
bool service_native_solved_body(const ENetEvent& e,const std::uint8_t* d,std::size_t n,Clock::time_point now){
    namespace ns=native_solved_body;namespace nr=native_guest_role;namespace ng=native_guest_actor;
    if(e.channelID!=0||!observer_loopback(e.peer))return true;
    const auto f=ns::wire::decode(d,n);
    if(server){
        if(!f||(f->op!=ns::Op::subscribe&&f->op!=ns::Op::subscribe_path&&f->op!=ns::Op::subscribe_psy))return true;
        const auto it=probes.find(e.peer);if(it==probes.end()||!it->second.control)return true;auto& p=it->second;
        const auto current=host_role_scope(e.peer,p,now);auto& a=p.control->native_guest;auto& s=a.solved_body;
        if(f->op==ns::Op::subscribe_path||f->op==ns::Op::subscribe_psy){
            if(current&&a.role.request&&!a.role.retired&&!s.retired&&s.request&&nr::follows(*s.request,f->scope)&&nr::follows(f->scope,*current)){
                s.path_requested=true;
                if(f->op==ns::Op::subscribe_psy)s.psy_requested=true;
            }
            return true;
        }
        if(current&&a.role.request&&!a.role.retired&&!s.retired&&!s.request&&nr::follows(*a.role.request,f->scope)&&nr::follows(f->scope,*current))s.request=f->scope;
        return true;
    }
    if(e.peer!=remote||!native_solved_body_requested)return true;
    if(!f||(f->psyche_protocol&&!native_solved_psy_attempts))return false;
    const auto current=guest_role_scope(now);if(!current){native_solved_body_mirror.expire();return true;}
    if(!nr::same_owner(*native_solved_body_requested,f->scope)||f->sequence<=native_solved_body_mirror.sequence()||native_solved_body_mirror.retired())return true;
    if(native_solved_body_mirror.view()&&now-native_solved_body_received>=native_guest_view_ttl){native_solved_body_mirror.expire();return true;}
    const auto grant=native_guest_role_mirror.view();if(grant&&grant->solved.role!=f->solved.role){native_solved_body_mirror.expire();return true;}
    if(f->scope.actor_sequence>current->actor_sequence||f->scope.game_sequence>current->game_sequence)return false; // reliable host ordering
    if(f->op==ns::Op::snapshot&&f->scope.actor_sequence==current->actor_sequence){
        const auto& actor=native_guest_actor_mirror.view();if(!actor||!actor->row||!(actor->row->body==f->sample->body)||actor->row->pitch!=f->sample->pitch)return false;
    }
    if(!native_solved_body_mirror.apply(*current,*f))return false;
    native_solved_body_received=now;return true;
}
