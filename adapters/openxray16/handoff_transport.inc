// Included after bridge.cpp. Nothing here can mutate either native inventory.
namespace oxrmp::native {
namespace {
using HStage=handoff_wire::Stage;
struct HState {
 std::optional<HandoffLocal> outgoing;std::optional<handoff_wire::Packet> incoming;
 Clock::time_point out_at{},in_at{};std::uint32_t seq{};std::uint64_t next_token{},load_generation{};
 std::uint16_t watched=UINT16_MAX;std::uint64_t watch{};
 bool russian{},last_answered{};
};
HState handoff_state;
void handoff_reset() noexcept {handoff_state={};}
void handoff_retire(std::uint16_t local)noexcept{
 if(handoff_state.watched==local)handoff_state.watched=UINT16_MAX;
 if(handoff_state.outgoing && handoff_state.outgoing->local==local)handoff_state.outgoing->local=UINT16_MAX;
}
bool dupe_descriptor(handoff_wire::Packet a,handoff_wire::Packet b){a.tx=b.tx;return handoff_wire::equivalent(a,b);}
void handoff_notice(const char* en,const char* ru){talk_local(handoff_state.russian?ru:en);}
const char* handoff_itemname(handoff::Section type,bool ru){
 switch(type){
 case handoff::Section::bandage:return ru?"\xd0\xb1\xd0\xb8\xd0\xbd\xd1\x82":"bandage";
 case handoff::Section::medkit:return ru?"\xd0\xb0\xd0\xbf\xd1\x82\xd0\xb5\xd1\x87\xd0\xba\xd0\xb0":"medkit";
 case handoff::Section::antirad:return ru?"\xd0\xb0\xd0\xbd\xd1\x82\xd0\xb8\xd1\x80\xd0\xb0\xd0\xb4":"antirad";default:return "?";}
}
void handoff_expire(){
 auto now=Clock::now();auto& s=handoff_state;
 const auto gen=handoff_receipts::generation();if(gen!=s.load_generation){handoff_restore();s.load_generation=gen;}
 if(s.incoming && now-s.in_at>=std::chrono::seconds(12)){s.incoming.reset();s.last_answered=false;}
 if(s.outgoing && now-s.out_at>=std::chrono::seconds(13)){s.outgoing.reset();handoff_notice("Offer expired. Item stayed in the backpack.","\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbb\xd0\xbe\xd0\xb6\xd0\xb5\xd0\xbd\xd0\xb8\xd0\xb5\x20\xd0\xb8\xd1\x81\xd1\x82\xd0\xb5\xd0\xba\xd0\xbb\xd0\xbe\x2e\x20\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbc\xd0\xb5\xd1\x82\x20\xd0\xbe\xd1\x81\xd1\x82\xd0\xb0\xd0\xbb\xd1\x81\xd1\x8f\x20\xd0\xb2\x20\xd1\x80\xd1\x8e\xd0\xba\xd0\xb7\xd0\xb0\xd0\xba\xd0\xb5\x2e");}
}
void handoff_observe(const handoff_wire::Packet& p){
 if(!handoff_enabled() || !endpoint || !handoff_wire::valid(true,endpoint->id(),p))return;
 handoff_expire();auto& s=handoff_state;const auto me=endpoint->id();
 if(p.stage==HStage::invite && p.target==me){
  if(s.incoming||s.outgoing)return;
  s.incoming=p;s.in_at=Clock::now();s.last_answered=false;
  std::string desc="P"+std::to_string(p.source)+(s.russian?"\x20\xd0\xbf\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbb\xd0\xb0\xd0\xb3\xd0\xb0\xd0\xb5\xd1\x82\x3a\x20":" offers: ")+handoff_itemname(p.type,s.russian);
  desc+=s.russian?"\x2e\x20\xd0\xa0\xd1\x8e\xd0\xba\xd0\xb7\xd0\xb0\xd0\xba\x3a\x20\x43\x74\x72\x6c\x2b\x59\x20\xd0\xbf\xd1\x80\xd0\xb8\xd0\xbd\xd1\x8f\xd1\x82\xd1\x8c\x2c\x20\x43\x74\x72\x6c\x2b\x4e\x20\xd0\xbe\xd1\x82\xd0\xba\xd0\xb0\xd0\xb7\xd0\xb0\xd1\x82\xd1\x8c\x2e\x20\xd0\xa2\xd0\xbe\xd0\xbb\xd1\x8c\xd0\xba\xd0\xbe\x20\xd1\x81\xd0\xbe\xd0\xb3\xd0\xbb\xd0\xb0\xd1\x81\xd0\xb8\xd0\xb5\x2e":". Inventory: Ctrl+Y accept, Ctrl+N decline. Consent only.";
  talk_local(std::move(desc));return;
 }
 if(p.stage==HStage::recheck && s.outgoing && dupe_descriptor(s.outgoing->p,p)){s.outgoing->p=p;return;}
 if(p.stage==HStage::consented||p.stage==HStage::declined||p.stage==HStage::blocked||p.stage==HStage::expired){
  const bool ours=(s.outgoing&&dupe_descriptor(s.outgoing->p,p))||(s.incoming&&handoff_wire::equivalent(*s.incoming,p));
  if(!ours)return;
  if(p.stage==HStage::consented){
   // Observes consent only. It never grants ownership, even if a save is loaded.
   handoff_receipts::remember(p,me);
   handoff_notice("Both players agreed. Item stayed with its owner.","\xd0\x9e\xd0\xb1\xd0\xb0\x20\xd0\xb8\xd0\xb3\xd1\x80\xd0\xbe\xd0\xba\xd0\xb0\x20\xd1\x81\xd0\xbe\xd0\xb3\xd0\xbb\xd0\xb0\xd1\x81\xd0\xb8\xd0\xbb\xd0\xb8\xd1\x81\xd1\x8c\x2e\x20\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbc\xd0\xb5\xd1\x82\x20\xd0\xbe\xd1\x81\xd1\x82\xd0\xb0\xd0\xbb\xd1\x81\xd1\x8f\x20\xd1\x83\x20\xd0\xb2\xd0\xbb\xd0\xb0\xd0\xb4\xd0\xb5\xd0\xbb\xd1\x8c\xd1\x86\xd0\xb0\x2e");
  }else handoff_notice("Offer closed. Neither inventory was changed.","\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbb\xd0\xbe\xd0\xb6\xd0\xb5\xd0\xbd\xd0\xb8\xd0\xb5\x20\xd0\xb7\xd0\xb0\xd0\xba\xd1\x80\xd1\x8b\xd1\x82\xd0\xbe\x2e\x20\xd0\x9e\xd0\xb1\xd0\xb0\x20\xd1\x80\xd1\x8e\xd0\xba\xd0\xb7\xd0\xb0\xd0\xba\xd0\xb0\x20\xd0\xb1\xd0\xb5\xd0\xb7\x20\xd0\xb8\xd0\xb7\xd0\xbc\xd0\xb5\xd0\xbd\xd0\xb5\xd0\xbd\xd0\xb8\xd0\xb9\x2e");
  s.incoming.reset();s.outgoing.reset();s.last_answered=false;
 }
}
}
bool handoff_enabled()noexcept{const char* opt=std::getenv("OXRMP_TRANSFER_PREVIEW");
 return session_ready()&&profile.game==Game::call_of_pripyat && opt&&std::strcmp(opt,"1")==0;}
void handoff_locale(bool ru)noexcept{handoff_state.russian=ru;}
void handoff_restore()noexcept{handoff_state.watched=UINT16_MAX;handoff_state.incoming.reset();handoff_state.outgoing.reset();handoff_state.last_answered=false;}
bool handoff_offer(std::uint64_t target,std::uint16_t local,handoff::Section type,std::uint32_t condition,std::uint8_t remaining,std::uint8_t maximum,bool ru){
 if(!handoff_enabled()||local==UINT16_MAX)return false;
 auto& s=handoff_state;handoff_locale(ru);handoff_expire();
 if(s.incoming||s.outgoing||s.seq==UINT32_MAX||s.next_token==UINT64_MAX)return false;
 handoff_wire::Packet p{HStage::propose,++s.seq,0,endpoint->id(),target,++s.next_token,type,condition,remaining,maximum};
 if(!endpoint->handoff_send(p))return false;
 s.outgoing=HandoffLocal{local,p};s.out_at=Clock::now();
 handoff_notice("Offer sent for consent. No item was removed.","\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbb\xd0\xbe\xd0\xb6\xd0\xb5\xd0\xbd\xd0\xb8\xd0\xb5\x20\xd0\xbe\xd1\x82\xd0\xbf\xd1\x80\xd0\xb0\xd0\xb2\xd0\xbb\xd0\xb5\xd0\xbd\xd0\xbe\x2e\x20\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbc\xd0\xb5\xd1\x82\x20\xd0\xbd\xd0\xb5\x20\xd0\xb8\xd0\xb7\xd1\x8a\xd1\x8f\xd1\x82\x2e");return true;
}
std::uint64_t handoff_watch_item(std::uint16_t local)noexcept{
 auto& s=handoff_state;if(s.watch==UINT64_MAX||local==UINT16_MAX)return 0;
 s.watched=local;return ++s.watch;
}
bool handoff_same_item(std::uint16_t local,std::uint64_t cookie)noexcept{
 return cookie&&handoff_state.watch==cookie&&handoff_state.watched==local;
}
bool handoff_answer(bool agree){
 if(!handoff_enabled())return false;
 handoff_expire();auto& s=handoff_state;if(!s.incoming||s.last_answered)return false;
 auto p=*s.incoming;p.stage=agree?HStage::accept:HStage::decline;
 if(!endpoint->handoff_send(p))return false;
 s.last_answered=true;
 handoff_notice("Response sent. No item was added.","\xd0\x9e\xd1\x82\xd0\xb2\xd0\xb5\xd1\x82\x20\xd0\xbe\xd1\x82\xd0\xbf\xd1\x80\xd0\xb0\xd0\xb2\xd0\xbb\xd0\xb5\xd0\xbd\x2e\x20\xd0\x9f\xd1\x80\xd0\xb5\xd0\xb4\xd0\xbc\xd0\xb5\xd1\x82\x20\xd0\xbd\xd0\xb5\x20\xd0\xb4\xd0\xbe\xd0\xb1\xd0\xb0\xd0\xb2\xd0\xbb\xd0\xb5\xd0\xbd\x2e");return true;
}
std::optional<HandoffLocal> handoff_recheck(){
 if(!handoff_enabled())return {};
 handoff_expire();auto& s=handoff_state;
 return s.outgoing&&s.outgoing->p.stage==HStage::recheck?s.outgoing:std::nullopt;
}
void handoff_validate(bool still_owned){
 auto& s=handoff_state;if(!handoff_enabled()||!s.outgoing||s.outgoing->p.stage!=HStage::recheck)return;
 auto p=s.outgoing->p;p.stage=still_owned?HStage::verify:HStage::cancel;
 if(endpoint->handoff_send(p))s.outgoing->p.stage=p.stage;
}
}
