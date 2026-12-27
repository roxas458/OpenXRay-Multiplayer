// Included once, after bridge.cpp's owner-thread Endpoint and helpers.
namespace oxrmp::native {
void talk_barrier(bool blocked,bool passive_seal){
 if(!shared_campaign())return;
 if(ordinary_host_pending()){blocked=true;passive_seal=false;}
 endpoint->dialogue_barrier(blocked,passive_seal);
 align_dialogue_world();
 if(blocked){talk_requested.reset();talk_invited.reset();guest_wait={};}
}
bool talk_enabled() noexcept {return session_ready()&&profile.game==Game::call_of_pripyat;}
std::optional<TalkInvite> talk_invitation(){
 if(talk_invited&&Clock::now()-invite_received>std::chrono::seconds(8))talk_invited.reset();
 return talk_invited;
}
bool talk_invite(std::uint64_t level,std::uint64_t npc){
 if(!talk_enabled()||is_host()||!endpoint->invite_dialogue(level,npc))return false;
 if(shared_campaign())guest_wait.sent(level,npc);
 return true;
}
bool talk_accept_invite(const TalkInvite& i){
 if(!is_host()||!talk_invitation()||i.peer!=talk_invited->peer||i.invite.sequence!=talk_invited->invite.sequence)return false;
 talk_invited.reset();return endpoint->claim_dialogue_invite(i.peer,i.invite.sequence);
}
DialogueOffer talk_offer(){return talk_enabled()?endpoint->dialogue_offer():DialogueOffer{};}
bool talk_publish(const DialogueOffer& offer){return talk_enabled()&&is_host()&&endpoint->set_dialogue_offer(offer);}
void talk_watch_seen(const DialogueOffer& offer)noexcept{
 if(talk_enabled()&&is_host()&&shared_campaign())endpoint->observe_checkpoint_host_dialogue(offer);
}
void talk_watch_end()noexcept{if(talk_enabled()&&is_host())endpoint->end_checkpoint_host_dialogue_watch();}
std::optional<remote_dialogue_watch::Conversation> talk_watch(const std::optional<remote_dialogue_watch::Key>& key){
 return talk_enabled()&&is_host()&&shared_campaign()?endpoint->checkpoint_host_dialogue_watch(key):std::nullopt;
}
bool talk_publish_for(const DialogueOffer& offer,std::uint64_t recipient){return talk_enabled()&&is_host()&&recipient>1&&endpoint->set_dialogue_offer(offer,recipient);}
std::uint64_t talk_offer_owner()noexcept{return talk_enabled()&&is_host()?endpoint->dialogue_offer_owner():0;}
void talk_local(std::string notice){if(dialogue_rows.size()>=8)dialogue_rows.pop_front();dialogue_rows.push_back(std::move(notice));}
bool talk_request(std::size_t row){
 if(!talk_enabled()||is_host())return false;
 const auto o=talk_offer();if(!o.npc||row>=o.options.size())return false;
 if(talk_sequence==UINT32_MAX)return false;
 const DialogueChoice choice{++talk_sequence,o.generation,o.level,o.npc,o.dialogue,o.options[row].phrase};
 if(!endpoint->request_dialogue(choice)){talk_local("Dialogue request unavailable.");return false;}
 return true;
}
std::optional<TalkRequest> talk_next(){auto value=std::move(talk_requested);talk_requested.reset();return value;}
bool talk_claim(const TalkRequest& r){return talk_enabled()&&is_host()&&endpoint->claim_dialogue(r.peer,r.choice.sequence);}
bool talk_claim_current(const TalkRequest& r){return talk_enabled()&&is_host()&&endpoint->confirm_dialogue_claim(r.peer,r.choice);}
bool talk_finish_checked(const TalkRequest& r,DialogueResult result,std::uint64_t task,const TaskCard& card){
 return talk_enabled()&&is_host()&&endpoint->resolve_dialogue(r.peer,r.choice.sequence,result,task,card);
}
void talk_finish(const TalkRequest& r,DialogueResult result,std::uint64_t task,const TaskCard& card){(void)talk_finish_checked(r,result,task,card);}
void talk_announce(const DialogueChoice& c,const std::string& line,const std::string& npc,std::uint64_t task,const TaskCard& card,const std::optional<native_guest_dialogue::Contact>& host_contact){
 if(talk_enabled()&&is_host())endpoint->announce_dialogue(c,line,task,npc,card,host_contact);
}
bool talk_observe(const std::string& npc,const std::string& phrase,const std::optional<native_guest_dialogue::Contact>& host_contact){
 return talk_enabled()&&endpoint->report_dialogue(npc,phrase,host_contact);
}
std::vector<std::pair<std::string,TaskCard>> talk_task_cards(){
 auto out=std::move(task_cards);task_cards.clear();return out;
}
std::vector<dialogue_feed::Line> talk_spoken(){auto out=std::move(spoken);spoken.clear();return out;}
std::vector<std::string> talk_notices(){std::vector<std::string> out(dialogue_rows.begin(),dialogue_rows.end());dialogue_rows.clear();return out;}
}
