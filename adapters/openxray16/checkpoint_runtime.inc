// Included once from Level.cpp's adapter. Own-thread transport/stock ALife only.
#include "checkpoint_hooks.hpp"
#include "checkpoint_options.hpp"
#include "checkpoint_transport.hpp"
#include "oxrmp/checkpoint_state.hpp"
#include "alife_simulator.h"
#include "xrAICore/Navigation/game_graph.h"
#include "xrNetServer/NET_Messages.h"
#include <random>
#include "party_rollback_runtime.inc"
namespace oxrmp::checkpoints {
namespace {
using Clock=std::chrono::steady_clock;
struct Exit {
    GameGraph::_GRAPH_ID graph=0;u32 node=0;Fvector pos{},angle{};
    std::uint64_t level=0,target=0,key=0;std::string target_name;
    Clock::time_point accepted{};
};
struct State {
    checkpoint::Host host; checkpoint::Guest guest; std::optional<Exit> exit;
    Clock::time_point until{},queued_at{},last_guest_save{};
    std::string slot; bool permit=false,replaying=false,frozen=false,unaccompanied=false,native_started=false;
    std::uint64_t epoch=0;
};
State s;
checkpoint::Departure barrier;
std::uint64_t expected_arrival=0,departure_epoch=0;
std::string expected_name;
std::uint64_t issuer=0;
std::uint32_t sequence=0;
template<class T> const char* tr(const char* en,const T* ru){return journal_view::tr(dialogue_hud::russian(),en,ru);}
void notice(const std::string& msg){Msg("OXRMP: %s",msg.c_str());native::talk_local(msg);}
std::uint64_t nonce() {
    if(!issuer){std::random_device r;issuer=std::uint64_t(r())<<32;issuer^=r();if(!issuer)issuer=1;}
    return issuer;
}
bool local_ready() {return CallOfPripyatMode&&native::session_ready()&&g_pGameLevel&&g_pGameLevel->bReady&&g_actor&&g_actor->getReady()&&!g_actor->getDestroy()&&g_actor->g_Alive()&&ai().get_alife();}
std::string slot_for(const SyncFrame& f,bool travel) {
    return std::string(travel?"oxrmp_tr_":"oxrmp_cp_")+std::to_string(f.nonce)+"_"+std::to_string(f.tx)+"_"+std::to_string(native::sync_self());
}
std::string target_name(std::uint64_t id){
    if(auto* gg=ai().get_game_graph()) for(const auto& l:gg->header().levels()){
        auto n=l.second.name().c_str();if(n&&campaign_level_id(std::string("openxray16:")+n)==id)return n;
    }
    return {};
}
std::optional<Exit> local_exit(NET_Packet& p){
    if(!local_ready()||!ai().get_game_graph()||p.inistream||p.r_elapsed()!=sizeof(GameGraph::_GRAPH_ID)+sizeof(u32)+24)return {};
    Exit x;auto start=p.r_tell();p.r(&x.graph,sizeof(x.graph));p.r(&x.node,sizeof(x.node));p.r_vec3(x.pos);p.r_vec3(x.angle);p.r_seek(start);
    auto& gg=ai().game_graph();
    if(!gg.valid_vertex_id(x.graph)||x.node==u32(-1))return {};
    for(float a:{x.pos.x,x.pos.y,x.pos.z,x.angle.x,x.angle.y,x.angle.z})if(!std::isfinite(a)||std::abs(a)>1000000.f)return {};
    const auto& levels=gg.header().levels();auto it=levels.find(gg.vertex(x.graph)->level_id());
    if(it==levels.end()||!it->second.name().c_str())return {};
    x.target_name=it->second.name().c_str();x.target=campaign_level_id("openxray16:"+x.target_name);
    x.level=native::campaign_level();if(!x.level||!x.target||x.target==x.level)return {};
    // Same local spawn graph and level GUID, exact stock exit parameters from local UI/Lua.
    std::uint64_t h=14695981039346656037ull;
    auto mix=[&](const void* data,std::size_t n){auto* b=static_cast<const unsigned char*>(data);while(n--){h^=*b++;h*=1099511628211ull;}};
    mix(&gg.header().guid(),sizeof(xrGUID));mix(&it->second.guid(),sizeof(xrGUID));
    mix(p.B.data+start,p.r_elapsed());x.key=h?h:1;x.accepted=Clock::now();return x;
}
bool matches(const Exit& x,const SyncFrame& f){return x.key==f.changer&&x.level==f.level&&x.target==f.target&&Clock::now()-x.accepted<std::chrono::seconds(90);}
void reply(SyncVerb v){
    if(s.guest.acknowledge(v)&&!native::sync_send(1,s.guest.last))notice("Could not deliver the checkpoint/travel acknowledgement.");
}
void send_all(const SyncFrame& f){
    for(auto& row:s.host.peers)if(!native::sync_send(row.first,f)&&f.verb!=SyncVerb::commit)row.second=SyncVerb::failed;
}
void release_fence() {
    if(s.frozen && s.epoch==native::connection_epoch())native::sync_thaw_travel();
    s.frozen=false;s.unaccompanied=false;s.native_started=false;
}
bool freeze(const std::vector<std::uint64_t>& peers) {
    if(!native::sync_freeze_travel(peers)){notice(tr("A player is still joining or the party changed. Wait, then choose the exit again.",u8"Кто-то подключается или состав группы изменился. Подождите и выберите выход ещё раз."));return false;}
    s.epoch=native::connection_epoch();s.frozen=true;return true;
}
void cancel(const char* why) {
    if(s.host.phase!=checkpoint::Phase::idle){auto f=s.host.frame;f.verb=SyncVerb::cancel;send_all(f);}
    release_fence();s.host={};s.exit.reset();s.permit=false;s.replaying=false;s.slot.clear();notice(why);
}
bool begin(SyncVerb verb,const Exit* x=nullptr) {
    auto peers=native::sync_members();if(peers.empty())return false;
    if(s.host.phase!=checkpoint::Phase::idle||sequence==UINT32_MAX){notice("Another party operation is active; this action was not shared.");return false;}
    SyncFrame f{nonce(),++sequence,native::campaign_level(),x?x->target:0,x?x->key:0,verb};
    if(!s.host.begin(f,peers))return false;
    if(x && native::shared_campaign() && !freeze(peers)){s.host={};return false;}
    if(x && !party_rollback::begin_travel()){release_fence();s.host={};return false;}
    s.until=Clock::now()+std::chrono::seconds(x?90:35);send_all(f);return true;
}
void launch(const SyncFrame& f) {
    if(native::shared_campaign() && native::is_host() && (!s.frozen || !s.host.agreed_roster(native::sync_members()))){
        cancel(tr("Party changed before departure. Choose the exit together again.",u8"Состав группы изменился. Снова выберите один выход всей группой."));return;
    }
    if(!local_ready()||!s.exit||!matches(*s.exit,f)) {if(native::is_host())cancel("Departure cancelled; local exit expired.");else reply(SyncVerb::failed);return;}
    s.slot=slot_for(f,true);s.permit=true;s.queued_at=Clock::now();
    auto x=*s.exit;NET_Packet p;p.w_begin(M_CHANGE_LEVEL);
    p.w(&x.graph,sizeof(x.graph));p.w(&x.node,sizeof(x.node));p.w_vec3(x.pos);p.w_vec3(x.angle);
    Level().Send(p,net_flags(TRUE)); // only local, previously accepted stock data
}
}
bool travel_active() noexcept {
    return barrier.active||s.unaccompanied||s.permit||s.replaying||s.host.phase==checkpoint::Phase::preparing||
        s.host.phase==checkpoint::Phase::committing||(!s.guest.closed&&s.guest.last.target);
}
bool watch_save() noexcept {return native::is_host()&&CallOfPripyatMode;}
void host_saved(){if(native::shared_campaign()){party_rollback::host_save_completed();return;}if(local_ready()&&native::is_host()&&begin(SyncVerb::save))notice("Host save verified. Waiting for each guest's own checkpoint.");}
void disconnected(){release_fence();party_rollback::reset();s=State{};barrier={};} // actual level teardown, not a transient network drop
const char* travel_slot(){return s.replaying&&!s.slot.empty()?s.slot.c_str():nullptr;}
bool requires_shared_world(){return CallOfPripyatMode && (menu_session::wants_campaign() || native::shared_campaign());}
bool gate_exit(NET_Packet& p) {
    if(party_rollback::blocks_travel())return true;
    if(barrier.active)return true; // one already staged local arrival; do not run the guide twice
    if(!CallOfPripyatMode)return false;
    if(!native::session_ready()){
        if(!menu_session::wants_campaign())return false;
        notice(tr("Shared Campaign is not connected. Reconnect before travelling, or select Solo to leave the party.",u8"Нет связи с общей кампанией. Подключитесь снова или выберите одиночную игру."));
        return true;
    }
    if(s.unaccompanied || s.replaying)return true;
    const auto peers=native::is_host()?native::sync_members():std::vector<std::uint64_t>{};
    auto x=local_exit(p);
    if(s.permit) {
        if(native::shared_campaign() && native::is_host() &&
           (!s.frozen || s.epoch!=native::connection_epoch() || !s.host.agreed_roster(peers))){
            cancel(tr("Party changed while departure was queued. No guest was sent onward.",u8"Состав группы изменился. Переход отменён, гости остались на месте."));return true;
        }
        if(x&&s.exit&&x->key==s.exit->key&&x->target==s.exit->target&&x->level==s.exit->level){
            s.permit=false;s.replaying=true;return false;
        }
        notice("Departure differs from the accepted route; not changing level.");return true;
    }
    if(native::is_host()&&peers.empty()&&s.host.phase==checkpoint::Phase::idle){
        if(!native::shared_campaign())return false;
        if(!x||sequence==UINT32_MAX){notice("Unsupported co-op route; leave the party to use this transition alone.");return true;}
        if(!freeze(peers))return true;
        if(!party_rollback::begin_travel()){release_fence();return true;}
        // An empty roster still uses the verified, immutable arrival-save path.
        // The source is frozen against late joins until the native teardown.
        const SyncFrame f{nonce(),++sequence,x->level,x->target,x->key,SyncVerb::prepare};
        s.exit=*x;s.slot=slot_for(f,true);s.queued_at=Clock::now();
        s.unaccompanied=true;s.replaying=true;
        return false;
    }
    if(!x){notice("Unsupported co-op route; leave the party to use this transition alone.");return true;}
    if(native::is_host()) {
        if(s.host.phase==checkpoint::Phase::idle&&begin(SyncVerb::prepare,&*x)){
            s.exit=*x;notice("Party travel to "+x->target_name+": waiting for everyone to accept the same local route.");
        }
    } else {
        if(!s.guest.closed&&s.guest.last.verb==SyncVerb::prepare&&s.guest.last.tx){
            if(!matches(*x,s.guest.last)){notice("This is not the host's route. Remain here and select the same exit.");return true;}
            s.exit=*x;reply(SyncVerb::ready);notice("Route confirmed. Waiting for the host to depart.");
        }else if(!s.guest.closed&&s.guest.last.verb==SyncVerb::ready){notice("Route already confirmed.");}
        else {s.exit=*x;notice("Waiting for the host to approve this route.");}
    }
    return true;
}
bool confirmed_route(NET_Packet& p) {
    if(requires_shared_world()){
        // Both normal and direct stock calls pass here, also after the native
        // pre-change script. No connected shared guest may stage an unagreed save.
        if(!checkpoint::may_stage(native::shared_campaign(),s.epoch==native::connection_epoch(),
            native::is_host(),s.frozen,s.unaccompanied,s.replaying&&!s.slot.empty(),s.host,s.guest,native::sync_members()))return false;
    }
    if(!s.replaying)return true;
    const auto x=local_exit(p);
    return x&&s.exit&&x->key==s.exit->key&&x->level==s.exit->level&&x->target==s.exit->target;
}
bool begin_native_route(NET_Packet& p) {
    if(!requires_shared_world())return true;
    if(s.native_started || !confirmed_route(p))return false;
    s.native_started=true;return true;
}
void travel_outcome(bool ok) {
    if(s.unaccompanied){
        s.replaying=false;s.permit=false;s.slot.clear();s.exit.reset();
        if(!ok){release_fence();notice("Host arrival save failed; staying on the source level.");}
        return; // after a verified arrival, keep the source closed until level teardown
    }
    s.native_started=false;
    if(!s.replaying)return;
    const auto host=native::is_host();
    if(ok&&s.exit){
        expected_arrival=s.exit->target;expected_name=s.exit->target_name;departure_epoch=native::connection_epoch();
        if(host){
            // Only a verified native arrival on the host permits a guest to leave.
            // From here the destination is final; a missing reply is NOT a rollback.
            if(s.host.commit()){
                barrier.stage(true,s.host.frame,Clock::now());send_all(s.host.frame);
                notice("Host arrival save verified. Waiting for guest departure receipts.");
            }
        }else{
            native::sync_expect_arrival(expected_arrival);
            barrier.stage(false,s.guest.last,Clock::now());reply(SyncVerb::departing);
            notice("Local arrival save verified; waiting for the host's receipt.");
        }
    }else if(!host)reply(SyncVerb::failed);
    else cancel("Host arrival save failed; no guest was authorized to depart.");
    s.replaying=false;s.permit=false;s.slot.clear();s.exit.reset();
}
bool hold_reconnect(){return barrier.hold();}
bool take_reconnect(){
    if(!barrier.active||!barrier.held)return false;
    const bool live=native::session_ready()&&departure_epoch==native::connection_epoch();
    bool waiters=false;
    if(barrier.host&&live)for(auto id:native::sync_members()){
        auto it=s.host.peers.find(id);
        if(it!=s.host.peers.end()&&it->second!=SyncVerb::failed){waiters=true;break;}
    }
    if(!barrier.take(live,waiters,Clock::now()))return false;
    if(barrier.host){
        const auto verified=s.host.count(SyncVerb::departing),failed=s.host.count(SyncVerb::failed);
        const auto total=s.host.peers.size();
        notice("Departing for "+expected_name+". Guest arrival saves verified: "+std::to_string(verified)+"/"+std::to_string(total)
            +", failed: "+std::to_string(failed)+", unconfirmed: "+std::to_string(total-verified-failed)
            +". If separated, load your own matching party arrival save and rejoin.");
        s.host={};
    }else if(!barrier.receipt)notice("Host receipt not confirmed. Travelling with the verified local arrival save; rejoin the host on "+expected_name+".");
    return true;
}
void update() {
    party_rollback::tick(); // also on a dead actor; never wait for the legacy alive guard
    // Network failure must not discard a native arrival that is already on disk.
    if(!local_ready()){if(!native::session_ready()&&!barrier.active)s=State{};return;}
    if(s.epoch!=native::connection_epoch()){
        if(barrier.active)return; // ClientReceive fulfils the old durable departure.
        s=State{};s.epoch=native::connection_epoch();
    }
    if(expected_arrival&&native::connection_epoch()!=departure_epoch){if(native::campaign_level()==expected_arrival)notice("Party destination reached: "+expected_name);else notice("Arrival level differs from the agreed route; check the host's level.");expected_arrival=0;expected_name.clear();}
    const auto now=Clock::now();
    for(const auto& incoming:native::sync_take()){
        auto peer=incoming.first;auto& f=incoming.second;if(f.level!=native::campaign_level())continue;
        if(native::shared_campaign() && !f.target) continue; // Shared Campaign uses v16 receipts, not an independent old save request.
        if(party_rollback::blocks_travel())continue;
        if(native::is_host()){
            if(s.host.receive(peer,f)&&f.verb==SyncVerb::departing&&barrier.active&&barrier.host){
                // Application receipt goes back while both ENet hosts still service retransmissions.
                auto ack=f;ack.verb=SyncVerb::recorded;native::sync_send(peer,ack);
            }
            continue;
        }
        switch(s.guest.receive(f)) {
        case checkpoint::Guest::Action::save:{
            bool ok=false;
            if(checkpoint_options::shared()&&!s.replaying&&!s.permit&& !g_actor->IsTalking()&&
               (s.last_guest_save==Clock::time_point{}||now-s.last_guest_save>=std::chrono::seconds(3))){
                s.last_guest_save=now;
                const auto slot=slot_for(f,false);
                ok=const_cast<CALifeSimulator*>(ai().get_alife())->oxrmp_checkpoint(slot.c_str(),true);
                if(ok)notice("Local party checkpoint saved: "+slot);
            }
            if(!ok)notice("Local checkpoint was declined or could not be written. Your other saves were not replaced.");
            reply(ok?SyncVerb::saved:SyncVerb::failed);break;
        }
        case checkpoint::Guest::Action::prepare: {
            auto n=target_name(f.target);
            if(n.empty()){reply(SyncVerb::failed);notice("The party destination is not installed.");break;}
            s.until=now+std::chrono::seconds(90);
            if(s.exit&&matches(*s.exit,f)){reply(SyncVerb::ready);notice("Local route matches. Waiting for departure.");}
            else {s.exit.reset();notice("Host proposes "+n+". Accept the same exit or guide in your game to travel together.");}
            break;
        }
        case checkpoint::Guest::Action::commit:launch(f);break;
        case checkpoint::Guest::Action::release:barrier.confirm(f);break;
        case checkpoint::Guest::Action::cancel:s.exit.reset();s.permit=false;s.slot.clear();notice("The party operation was cancelled.");break;
        default:break;
        }
    }
    if(barrier.active)return; // transport remains live until CLevel releases stock reconnect
    if(s.permit||s.replaying){
        if(now-s.queued_at>std::chrono::seconds(7)){if(native::is_host())cancel("Local transition timed out.");else {reply(SyncVerb::failed);s.permit=false;s.replaying=false;s.slot.clear();}}
        return;
    }
    if(!native::is_host()){
        if(!s.guest.closed&&s.guest.last.target&&now>s.until){reply(SyncVerb::failed);s.exit.reset();notice("Party travel request expired.");}
        return;
    }
    using P=checkpoint::Phase;
    if(s.host.phase==P::idle)return;
    auto ready=native::sync_members();
    for(auto& row:s.host.peers)if(row.second!=SyncVerb::saved&&row.second!=SyncVerb::departing&&
        std::find(ready.begin(),ready.end(),row.first)==ready.end())row.second=SyncVerb::failed;
    const unsigned failed=s.host.count(SyncVerb::failed);
    const auto n=s.host.peers.size();
    if(s.host.phase==P::saving){
        const unsigned saved=s.host.count(SyncVerb::saved);
        if(saved+failed==n||now>=s.until){notice("Guest checkpoints verified: "+std::to_string(saved)+"/"+std::to_string(n)+(saved==n?".":". Others failed, disconnected or timed out."));s.host={};}
    }else if(s.host.phase==P::preparing){
        if(failed||now>=s.until){cancel("Party travel cancelled: not everyone confirmed the same route.");return;}
        if(s.host.count(SyncVerb::ready)==n){
            notice("All routes confirmed. Verifying the host arrival save before authorizing departure.");
            launch(s.host.frame);
        }
    }
}
}
