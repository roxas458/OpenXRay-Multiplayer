bool Endpoint::handoff_send(const handoff_wire::Packet& p) {
 if(!is_ready()||!handoff_wire::valid(false,id(),p))return false;
 if(p_->server)return p_->handoff_request(id(),p,Clock::now());
 Message m{Kind::handoff_request,id()};m.handoff=p;
 if(!send(p_->remote,m))return false;
 enet_host_flush(p_->host);return true;
}
