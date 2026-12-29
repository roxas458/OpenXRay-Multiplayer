#include "bounded_format.hpp"
#include "bridge.hpp"
#include "native_guest_runtime_bridge.hpp"
#include "remote_host_transport.hpp"
#include "ordinary_load.hpp"
#include "dropin_authority_transport.hpp"
#include "dropin_member_binding.hpp"
#include "entity_probe_hooks.hpp"
#include <random>
#include "ground_loot_transport.hpp"
#include "checkpoint_transport.hpp"
#include "rescue_transport.hpp"
#include "peer_identity_transport.hpp"
#include "dialogue_transport.hpp"
#include "dialogue_invite_window.hpp"
#include "peer_identity_transport.hpp"
#include "handoff_transport.hpp"
#include "party_reserve_bridge.hpp"
#include "oxrmp/party_reserve_store.hpp"
#include "oxrmp/party_profile.hpp"
#include "oxrmp/handoff_receipts.hpp"
#include "oxrmp/endpoint.hpp"
#include "oxrmp/replica.hpp"
#include "oxrmp/retry.hpp"
#include "oxrmp/appearance.hpp"
#include <deque>
#include <algorithm>
#include <set>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <chrono>
#include <cmath>
#include <cstdio>
#include "menu_session.hpp"
#include "menu_session.inc"
namespace oxrmp::native {
namespace {
using Clock=std::chrono::steady_clock;
std::unique_ptr<Endpoint> endpoint;
std::optional<lifetime::Mark> remote_checkpoint_attachment,remote_checkpoint_source;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
// Only an explicitly compiled fixture owner may borrow this Endpoint&. The
// actual bridge reset has to retire it before epoch/Endpoint change, even
// when the native frame itself has not yet noticed disconnect/retry.
native_guest_transport::Fence prepared_transport;
// Static destruction cannot safely invoke a game-owner callback after the
// native level/registry owner is gone. Fixture must explicitly release the
// borrow during ordinary stop/teardown before the Endpoint destructor runs.
struct PreparedTransportExitGuard {~PreparedTransportExitGuard(){if(!prepared_transport.idle())std::abort();}} prepared_transport_exit;
std::vector<PreparedParticipant> prepared_nominations;
std::optional<managed_guest_party::Roster> prepared_party;
struct RemotePreparedScope {
    lifetime::Mark listener,writer;party_profile::Guid campaign{};
    lifetime::Mark registry_owner;
    std::optional<native_guest_transport::Fence::Ticket> ticket;
};
std::optional<RemotePreparedScope> remote_prepared_scope;
#endif
Replicas replicas;
std::optional<TalkRequest> talk_requested;
std::optional<TalkInvite> talk_invited;
Clock::time_point invite_received{};
dialogue_invites::GuestWait guest_wait;
std::deque<std::string> dialogue_rows;
std::vector<dialogue_feed::Line> spoken;
std::vector<std::pair<std::string,TaskCard>> task_cards;
std::uint32_t dialogue_world=0;
void spoken_line(std::uint64_t speaker,const std::string& npc,const std::string& phrase,bool local){
    if(spoken.size()>=8)spoken.erase(spoken.begin());
    spoken.push_back(dialogue_feed::make(peer_name(speaker),npc.empty()?"NPC":npc,phrase,local));
}
std::uint32_t talk_sequence=0;
std::vector<std::pair<std::uint64_t,SyncFrame>> sync_inbox;
std::vector<std::pair<std::uint64_t,RescueFrame>> rescue_inbox;
NativeItemRegistry native_registry;
std::set<std::uint16_t> ownership_candidates;
std::uint64_t arrival_level=0;
Clock::time_point arrival_until{};
std::string map;
Retry retry;
bool configured=false, enabled=false, hosting=false;
std::uint16_t port=29860;
std::string address;
party_profile::World active_world{};
Profile profile{Game::custom,"","",wire_version};
std::uint32_t sequence=0, action_sequence=0, interaction_sequence=0;
std::uint64_t epoch=0;
bool host_epoch_required=false;std::uint64_t host_epoch_reserved=0;
void align_dialogue_world() noexcept {
    const auto world=endpoint&&party_profile::is_campaign(profile)?endpoint->ground_generation():0;
    if(world==dialogue_world)return;
    dialogue_world=world;spoken.clear();task_cards.clear();
}

bool resident_host_open=false,resident_guest_requested=false;
Clock::time_point resident_guest_retry{};
bool flag_enabled(const char* key){const auto* v=std::getenv(key);return v&&std::strcmp(v,"1")==0;}
bool resident_host_enabled(){return flag_enabled("OXRMP_HOST_RESIDENTS")&&flag_enabled("OXRMP_HOST_RESIDENT_WALK");}
bool resident_guest_enabled(){return flag_enabled("OXRMP_RESIDENT_CONTROL");}
bool host_probe=false;
struct PendingProbe {Profile target;party_profile::Guid campaign;bootstrap::BaselineId base;};
std::optional<PendingProbe> pending_probe;
std::optional<stock_probe::Sample> last_stock;
Clock::time_point next_probe_capture{};
std::uint64_t probe_stage_stamp=0;
bool probe_published_notice=false;
std::uint64_t new_probe_session(){
    // Per-listener incarnation, unrelated to user identity or campaign GUID.
    static const std::uint64_t salt=[](){std::random_device rd;return (std::uint64_t(rd())<<32)^rd();}();
    static std::uint64_t serial=0;
    while(serial!=UINT64_MAX){const auto value=salt^(++serial);if(value)return value;}
    return 0;
}
enum class LoadStage { idle,reading,verified };
LoadStage host_load=LoadStage::idle;
Motion previous_motion=Motion::idle;
bool motion_initialized=false;
struct PendingAction { Motion motion; Clock::time_point at; };
std::deque<PendingAction> pending;
Pose last{};
Clock::time_point last_send{}, last_log{}, last_report{}, last_blocked{};
unsigned rx_poses=0, accepted_poses=0;
void blocked(Logger log,Clock::time_point now,const char* reason) {
    if(now-last_blocked<std::chrono::seconds(1)) return;
    char buf[192];
    bounded_format(buf,"OXRMP: pose not published: %s",reason);
    log(buf); last_blocked=now;
}
double time_now() { return std::chrono::duration<double>(Clock::now().time_since_epoch()).count(); }
void handoff_reset() noexcept;
void handoff_retire(std::uint16_t) noexcept;
void handoff_observe(const handoff_wire::Packet&);
void retire_remote_checkpoint_attachment() noexcept {
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
    // The remote Registry borrows this actual primary Endpoint and its
    // pending control metadata. Run its existing exact retirement callback
    // before tearing down the attached listener, not after losing the lease.
    if(remote_prepared_scope){
        if(!prepared_transport.before_reset(endpoint.get(),epoch))std::abort();
        remote_prepared_scope.reset();
    }
#endif
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    if(endpoint&&remote_checkpoint_attachment)
        (void)endpoint->stop_attached_checkpoint_transfer_listener(*remote_checkpoint_attachment);
#endif
    remote_checkpoint_attachment.reset();remote_checkpoint_source.reset();
}
void clear_connection() noexcept {
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
    if(!prepared_transport.before_reset(endpoint.get(),epoch))std::abort(); // fixture only, do not delete a borrowed endpoint
    prepared_nominations.clear();prepared_party.reset();remote_prepared_scope.reset();
#endif
    retire_remote_checkpoint_attachment();
    resident_host_open=resident_guest_requested=false;resident_guest_retry={};
    host_load=LoadStage::idle;last_stock.reset();pending_probe.reset();next_probe_capture={};probe_stage_stamp=0;probe_published_notice=false;
    rescue_inbox.clear();
    reserve::local_store().disconnect();
    handoff_reset();
    sync_inbox.clear();
    talk_requested.reset();talk_invited.reset();guest_wait={};dialogue_rows.clear();spoken.clear();task_cards.clear();dialogue_world=0;talk_sequence=0;
    if(endpoint) ++epoch;
    native_registry=NativeItemRegistry{}; ownership_candidates.clear();
    endpoint.reset(); replicas.clear(); sequence=0; action_sequence=0; interaction_sequence=0; pending.clear(); motion_initialized=false; previous_motion=Motion::idle; last={}; last_send={}; last_log={}; last_report={}; last_blocked={}; rx_poses=0; accepted_poses=0;
}
void retry_later(Logger log,Clock::time_point now) {
    clear_connection();
    menu_session::current_link=menu_session::Link::retrying;
    const auto seconds=retry.failed(now);
    char message[128];
    bounded_format(message,"OXRMP: transport retry scheduled in %u s",seconds);
    log(message);
}
}
void tick(Logger log,const char* level,const float* position,const float* look,float body_x,float body_z,Motion motion,Direction direction,bool moving,const char* model,const Equipment& equipment,float health,const LoadoutDetail& detail,const party_profile::World& world) noexcept {
    try {
        if(menu_session::guest_load_quarantine)return; // explicitly select Join after loading a private save
        if(!level || !*level) { stop(); return; }
        const bool has_pose=position && look;
        // A temporary missing actor may service an existing level session, but
        // may not start a session, switch levels, or publish invented poses.
        if(!has_pose && (!configured || map!=level || !endpoint)) return;
        const bool shared=menu_session::wants_campaign();
        if(shared && has_pose && (!world.valid() || (configured && !(active_world==world)))){
            if(configured)stop();
            if(!world.valid())return; // retry after native all.spawn and graph are loaded
        }
        if(map!=level) { stop(); map=level; }
        const auto now=Clock::now();
        if(!configured) {
            configured=true;
            const char* mode=menu_session::launch_value("OXRMP_MODE");
            const char* manifest=menu_session::launch_value("OXRMP_MANIFEST");
            const char* game=menu_session::launch_value("OXRMP_GAME");
            if(!mode || !manifest || !game) return;
            Game target;
            if(std::strcmp(game,"cop")==0) target=Game::call_of_pripyat;
            else if(std::strcmp(game,"cs")==0) target=Game::clear_sky;
            else { log("OXRMP: unsupported game configuration"); return; }
            hosting=std::strcmp(mode,"host")==0;
            if(!hosting && std::strcmp(mode,"client")!=0) { log("OXRMP: invalid mode"); return; }
            if(party_profile::reserved(manifest)){log("OXRMP: reserved campaign manifest label");return;}
            profile={target,"openxray16:"+map,shared?party_profile::manifest(world,manifest):manifest,wire_version};
            if(shared && !party_profile::is_campaign(profile)){log("OXRMP: invalid shared campaign configuration");return;}
            active_world=world;
            const char* ip=menu_session::launch_value("OXRMP_ADDRESS");
            address=ip?ip:"127.0.0.1";
            if(const char* raw=menu_session::launch_value("OXRMP_PORT")) {
                unsigned value=0;
                for(const char* c=raw;*c;++c) {
                    if(*c<'0' || *c>'9' || value>6553) { value=0; break; }
                    value=value*10+unsigned(*c-'0');
                }
                if(!value || value>65535) { log("OXRMP: invalid UDP port"); return; }
                port=static_cast<std::uint16_t>(value);
            }
            // The explicit menu host needs the ordinary local story
            // bridge for its native writer. The selected VPN/LAN address
            // is only a preference for a separate authenticated listener;
            // this ordinary gameplay socket must first be forced to loopback
            // and then validated by the ORIGINAL private-address predicate.
            if(menu_session::native_menu_host_requested())address="127.0.0.1";
            if(!local_ipv4(address.c_str()) || encode({Kind::hello,0,profile}).empty()) {
                log("OXRMP: invalid local connection configuration"); return;
            }
            const auto* probe=menu_session::launch_value("OXRMP_LOCAL_DROPIN");
            const bool local_probe=probe&&std::strcmp(probe,"1")==0;
            if(local_probe&&!hosting){
                // The menu owns an independent read-only probe socket. A
                // manually loaded local actor may not fall back to OX ready,
                // even if an ordinary host happens to own the configured port.
                log("OXRMP: local drop-in preflight is menu-only; guest gameplay is not enabled");
                return;
            }
            host_probe=hosting&&local_probe;
            if(host_probe){
                const auto* dir=menu_session::launch_value("OXRMP_LOCAL_DROPIN_DIR");
                if(!shared||address!="127.0.0.1"||!dir||!*dir){
                    log("OXRMP: local drop-in preflight requires Shared Campaign, 127.0.0.1 and a configured local package directory");
                    return; // never silently downgrade an explicitly selected probe listener
                }
            }
            enabled=true;
            char message[256];
            bounded_format(message,"OXRMP: 0.15.0-dev mode=%s level=%s protocol=%u",mode,map.c_str(),unsigned(wire_version));
            log(message);
        }
        if(!enabled) return;
        if(!endpoint) {
            if(!retry.due(now)) return;
            // A marked native menu host must receive a durable owner-local
            // reservation from the actual native actor frame. Internal map
            // stop/retry cannot silently increment past that exact edition.
            if(epoch==UINT64_MAX||(hosting&&menu_session::native_menu_host_requested()&&host_epoch_required&&host_epoch_reserved!=epoch+1))return;
            endpoint=std::make_unique<Endpoint>(); ++epoch;
            const bool menu_control=hosting&&menu_session::native_menu_host_requested();
            const bool ok=host_probe?endpoint->listen_dropin(port,profile,new_probe_session(),address.c_str()):
                menu_control?endpoint->listen_native_menu_control(port,profile):
                hosting?endpoint->listen(port,profile,address.c_str()):endpoint->connect(port,profile,address.c_str());
            if(!ok || (hosting && !endpoint->ready())) {
                log("OXRMP: transport initialization failed"); retry_later(log,now); return;
            }
            menu_session::current_link=hosting?menu_session::Link::listening:menu_session::Link::connecting;
            if(hosting) retry.connected();
            char started[192];
            if(menu_control)
                bounded_format(started,"OXRMP: native menu host control bound 127.0.0.1:%u; checkpoint service configured port=%u (not yet open)",
                    unsigned(endpoint->native_menu_control_port()),unsigned(port));
            else bounded_format(started,"OXRMP: level-scoped local transport started mode=%s address=%s port=%u",hosting?"host":"client",address.c_str(),unsigned(port));
            log(started);
        }
        const double t=time_now();
        if(probe_published_notice){
            probe_published_notice=false;
            log("OXRMP: verified local preflight offer published (no guest actor admission)");
        }
        const auto messages=endpoint->poll();
        if(std::any_of(messages.begin(),messages.end(),[](const Message& m){return m.kind==Kind::reject;})) {
            if(!hosting && arrival_level && arrival_level==campaign_level_id(profile.adapter) && now<=arrival_until) {
                log("OXRMP: party host may still be unloading the previous level; bounded retry");
                retry_later(log,now);return;
            }
            log("OXRMP: session rejected; retries stopped until level reload");
            clear_connection(); retry.reject(); menu_session::current_link=menu_session::Link::rejected; return;
        }
        if(!endpoint->active()) { log("OXRMP: session closed"); retry_later(log,now); return; }
        align_dialogue_world();
        for(const auto& m:messages) {
            if(!hosting && m.kind==Kind::dialogue_offer && m.offer.npc)
                guest_wait.offered(m.offer.level,m.offer.npc);
            if(m.kind==Kind::rescue_command || m.kind==Kind::rescue_reply) {
                if(rescue_inbox.size()<128)rescue_inbox.emplace_back(m.id,m.rescue);
                continue;
            }
            if(m.kind==Kind::sync_command || m.kind==Kind::sync_reply) {
                if(sync_inbox.size()<64)sync_inbox.emplace_back(m.id,m.sync);
                continue;
            }
            if(m.kind==Kind::welcome) {
                if(!endpoint->ready()) { log("OXRMP: ready failed"); retry_later(log,now); return; }
                retry.connected();
                menu_session::current_link=menu_session::Link::connected;
                arrival_level=0;
                log("OXRMP: session admitted");
            }
            else if(m.kind==Kind::handoff_event){handoff_observe(m.handoff);}
            else if(m.kind==Kind::dialogue_invite && hosting) {
                talk_invited=TalkInvite{m.id,m.invite};invite_received=Clock::now();
            }
            else if(m.kind==Kind::dialogue_invite_reply && !hosting) {
                const auto code=m.invite_reply.result;
                if(shared_campaign())guest_wait.reply(code==DialogueResult::accepted,now);
                if(code==DialogueResult::accepted)talk_local(shared_campaign()?"Request delivered. Waiting for the host game.":"Invitation delivered. Waiting for the host to accept.");
                else if(code==DialogueResult::too_far)talk_local("Invite refused: move closer to the host's NPC.");
                else if(code==DialogueResult::busy)talk_local("Host already has an invitation or a conversation.");
                else if(code==DialogueResult::rate_limited)talk_local("Please wait before inviting again.");
                else talk_local("This shared conversation is unavailable.");
            }
            else if(m.kind==Kind::dialogue_request) {
                if(hosting)talk_requested=TalkRequest{m.id,m.choice};
            }
            else if(m.kind==Kind::dialogue_event) {
                const auto& e=m.event;
                spoken_line(e.speaker,e.npc_label,e.label,false);
                if(e.card.change!=TaskChange::none && shared_campaign()){
                    if(task_cards.size()>=8)task_cards.erase(task_cards.begin());
                    task_cards.emplace_back(peer_name(e.speaker),e.card);
                }else if(e.task && !shared_campaign())talk_local("P"+std::to_string(e.speaker)+" | New shared task in host journal.");
            } else if(m.kind==Kind::dialogue_observation) {
                spoken_line(m.id,m.observation.npc_label,m.observation.label,true);
            } else if(m.kind==Kind::dialogue_reply && m.reply.result!=DialogueResult::accepted) {
                const char* why=m.reply.result==DialogueResult::too_far?"Move closer to the host's NPC.":
                    m.reply.result==DialogueResult::busy?"Another player is choosing.":
                    m.reply.result==DialogueResult::rate_limited?"Please wait.":
                    m.reply.result==DialogueResult::stale?"That dialogue choice has expired.":
                    shared_campaign()&&m.reply.result==DialogueResult::denied?"The host game did not confirm this reply. Check the quest conditions in the host game.":
                    "Choice is not available.";
                talk_local(why);
            }
            else if(m.kind==Kind::contents_snapshot) {
                char message[192];
                bounded_format(message,"OXRMP: container contents id=%llu revision=%u sections=%u",
                    static_cast<unsigned long long>(m.contents.container),static_cast<unsigned>(m.contents.revision),
                    static_cast<unsigned>(m.contents.sections.size()));
                log(message);
            }
            else if(m.kind==Kind::native_item) {
                char message[192];
                bounded_format(message,"OXRMP: native item token=%llu revision=%u location=%u condition=%u",
                    static_cast<unsigned long long>(m.native.token),static_cast<unsigned>(m.native.revision),
                    static_cast<unsigned>(m.native.location),static_cast<unsigned>(m.native.condition));
                log(message);
            }
            else if(m.kind==Kind::item_snapshot) {
                // Synthetic ledger entries are not native game objects.
            }
            else if(m.kind==Kind::world_snapshot) {
                char message[192];
                bounded_format(message,"OXRMP: world snapshot id=%llu revision=%u kind=%u open=%d locked=%d",
                    static_cast<unsigned long long>(m.world.object),static_cast<unsigned>(m.world.state.revision),
                    static_cast<unsigned>(m.world.state.kind),int(m.world.state.open),int(m.world.state.locked));
                log(message);
            }
            else if(m.id!=endpoint->id()) {
                if(m.kind==Kind::joined) log("OXRMP: participant joined");
                if(m.kind==Kind::left) log("OXRMP: participant left");
                if(m.kind==Kind::ready) log("OXRMP: participant ready");
                const bool applied=replicas.apply(m,t);
                if(m.kind==Kind::pose) {
                    ++rx_poses;
                    if(applied) ++accepted_poses;
                    if(rx_poses==1 || now-last_log>=std::chrono::seconds(1)) {
                        char buf[256];
                        bounded_format(buf,"OXRMP: pose RX peer=%llu seq=%u accepted=%d xyz=%.2f %.2f %.2f",
                            static_cast<unsigned long long>(m.id),unsigned(m.pose.sequence),int(applied),
                            m.pose.position[0]/100.0,m.pose.position[1]/100.0,m.pose.position[2]/100.0);
                        log(buf); last_log=now;
                    }
                }
            }
        }
        if(!endpoint->active()) { log("OXRMP: session closed"); retry_later(log,now); return; }
        // A separate, explicitly selected same-PC resident movement experiment.
        // Sample only stock local locomotion/look as intent; never send a guest
        // position or use action into the resident body. The normal local SP
        // actor/view is unchanged and is not an authoritative guest game actor.
        if(!hosting&&shared_campaign()&&resident_guest_enabled()&&address=="127.0.0.1"&&endpoint->ground_generation()){
            if(!resident_guest_requested&&now>=resident_guest_retry){
                resident_guest_retry=now+std::chrono::milliseconds(300);
                resident_guest_requested=endpoint->request_control();
            }
            if(has_pose&&health>0.f&&endpoint->has_control()&&valid_motion(motion,direction)&&
               std::isfinite(look[0])&&std::isfinite(look[1])&&std::isfinite(look[2])){
                const auto horizontal=std::hypot(double(look[0]),double(look[2]));
                if(horizontal>0.0001||std::abs(look[1])>0.0001f){
                    companion_input::Move intent;
                    intent.yaw=static_cast<std::int16_t>(std::lround(std::atan2(double(look[0]),double(look[2]))*18000/pi));
                    intent.pitch=static_cast<std::int16_t>(std::clamp(std::lround(std::atan2(double(look[1]),horizontal)*18000/pi),-8900l,8900l));
                    if(motion==Motion::walk||motion==Motion::run||motion==Motion::sprint||motion==Motion::crouch_walk){
                        switch(direction){case Direction::forward:intent.forward=100;break;case Direction::backward:intent.forward=-100;break;
                            case Direction::left:intent.side=-100;break;case Direction::right:intent.side=100;break;}
                    }
                    (void)endpoint->submit_control(intent);
                }
            }
        }
        if(!hosting&&shared_campaign()&&guest_wait.timeout(now))
            talk_local("No shared replies yet. Ask the host to stand within 2 m of the NPC, then interact again.");
        if(now-last_report>=std::chrono::seconds(2)) {
            char buf[256];
            const auto stats=endpoint->link_stats();
            bounded_format(buf,"OXRMP: network heartbeat role=%s id=%llu ready=%d tx_seq=%u rx=%u accepted=%u visible=%u link_estimate=%d rtt_ms=%u jitter_ms=%u",
                hosting?"host":"client",static_cast<unsigned long long>(endpoint->id()),int(endpoint->is_ready()),
                unsigned(sequence),rx_poses,accepted_poses,unsigned(replicas.visible(t).size()),int(stats.available),unsigned(stats.rtt_ms),unsigned(stats.jitter_ms));
            log(buf); last_report=now;
        }
        if(!has_pose) {
            pending.clear(); motion_initialized=false;
            blocked(log,now,"local actor temporarily unavailable; transport serviced");
            return;
        }
        // Capture discrete transitions every game frame, independently of pose cadence.
        if(endpoint->id() && valid_motion(motion,direction)) {
            if(motion_initialized && previous_motion!=motion && (motion==Motion::jump || motion==Motion::landing)) {
                if(pending.size()<8) pending.push_back({motion,now});
                else log("OXRMP: action queue full");
            }
            previous_motion=motion; motion_initialized=true;
            while(!pending.empty() && now-pending.front().at>std::chrono::seconds(1)) pending.pop_front();
            while(!pending.empty() && action_sequence!=0xffffffffu) {
                if(!endpoint->publish_action({action_sequence+1,pending.front().motion})) break;
                ++action_sequence; pending.pop_front();
            }
        }
        if(!endpoint->is_ready()) { blocked(log,now,"endpoint not ready"); return; }
        if(now-last_send<std::chrono::milliseconds(50) || sequence==0xffffffffu) return;
        Pose pose; pose.sequence=sequence+1;
        double norm=0;
        for(unsigned i=0;i<3;++i) {
            if(!std::isfinite(position[i]) || std::abs(position[i])>1000000.f || !std::isfinite(look[i])) { blocked(log,now,"invalid position/look"); return; }
            norm+=double(look[i])*look[i];
            pose.position[i]=static_cast<std::int32_t>(std::lround(double(position[i])*100));
        }
        if(norm<0.0001 || !std::isfinite(norm)) { blocked(log,now,"invalid look norm"); return; }
        for(unsigned i=0;i<3;++i) pose.look[i]=static_cast<std::int32_t>(std::lround(look[i]/std::sqrt(norm)*1000));
        if(!std::isfinite(body_x) || !std::isfinite(body_z) || !valid_motion(motion,direction)) { blocked(log,now,"invalid body/motion"); return; }
        const double yaw=std::abs(body_x)+std::abs(body_z)>0.0001f
            ? std::atan2(double(body_x),double(body_z)) : last.body_yaw*pi/18000.0;
        pose.body_yaw=static_cast<std::int16_t>(std::lround(yaw*18000.0/pi));
        pose.motion=motion; pose.direction=direction; pose.moving=moving?1:0;
        pose.appearance=model?model_id(model):0;
        pose.equipment=equipment;pose.detail=detail;
        if(!std::isfinite(health)) { blocked(log,now,"invalid health"); return; }
        pose.health=static_cast<std::uint16_t>(std::lround((health<0.f?0.f:health>1.f?1.f:health)*1000.f));
        if(health>0.f && !pose.health)pose.health=1; // a living actor cannot round down to a death transition
        if(!valid_pose(pose)) { blocked(log,now,"protocol pose validation"); return; }
        if(endpoint->publish(pose)) {
            last=pose; sequence=pose.sequence; last_send=now;
            if(sequence==1) log("OXRMP: first local pose published");
        } else blocked(log,now,"Endpoint::publish rejected pose");
    } catch(...) { clear_connection(); retry.reject(); menu_session::current_link=menu_session::Link::failed; log("OXRMP: bridge stopped after error; reload level to retry"); }
}
std::uint64_t connection_epoch() noexcept { return epoch; }
bool connection_present() noexcept{return bool(endpoint);}
void require_host_connection_epoch(bool required) noexcept{host_epoch_required=required;if(!required)host_epoch_reserved=0;}
bool prepare_host_connection_epoch(std::uint64_t next) noexcept{
    if(endpoint||!menu_session::native_menu_host_requested()||!host_epoch_required||next<=epoch||next>=UINT64_MAX-1024)return false;
    epoch=next-1;host_epoch_reserved=next;return true;
}
bool witness_initial_host_connection_epoch(std::uint64_t actual) noexcept{
    if(!endpoint||!hosting||!menu_session::native_menu_host_requested()||!actual||actual!=epoch||actual>=UINT64_MAX-1024)return false;
    host_epoch_required=true;host_epoch_reserved=actual;return true;
}
bool session_ready() noexcept { return endpoint && endpoint->is_ready(); }
bool shared_campaign() noexcept { return session_ready() && party_profile::is_campaign(profile); }
const std::string& campaign_manifest() noexcept { static const std::string empty; return shared_campaign()?profile.manifest:empty; }
bool is_host() noexcept { return hosting && session_ready(); }
namespace {
[[maybe_unused]] bool remote_host_scope(std::uint64_t expected,const Profile& target,const bootstrap::BaselineId& base)noexcept{
    return expected&&expected==epoch&&endpoint&&is_host()&&shared_campaign()&&address=="127.0.0.1"&&
        host_load==LoadStage::idle&&base.epoch==epoch&&bootstrap::valid_base(target,base)&&target.game==profile.game&&
        target.adapter==profile.adapter&&target.manifest==profile.manifest&&target.protocol==profile.protocol;
}
}
bool attach_remote_checkpoint_listener(std::uint64_t expected,std::uint16_t service,const Profile& target,
    party_profile::Guid campaign,const bootstrap::BaselineId& base,std::uint64_t session,const char* ip,
    const std::vector<remote_member_auth::CredentialPtr>& approved,const lifetime::Mark& listener,bool consent)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    try{
        if(!consent||!listener.alive()||!remote_host_scope(expected,target,base)||remote_checkpoint_attachment)return false;
        if(!endpoint->attach_checkpoint_transfer_listener(service,target,campaign,base,session,ip,approved,listener,true))return false;
        remote_checkpoint_attachment=listener;return true;
    }catch(...){return false;}
#else
    (void)expected;(void)service;(void)target;(void)campaign;(void)base;(void)session;(void)ip;(void)approved;(void)listener;(void)consent;return false;
#endif
}
bool remote_checkpoint_listener_current(std::uint64_t expected,const lifetime::Mark& listener)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    return expected&&expected==epoch&&is_host()&&shared_campaign()&&host_load==LoadStage::idle&&
        remote_checkpoint_attachment&&remote_checkpoint_attachment->same(listener)&&endpoint->attached_checkpoint_transfer_listener(listener);
#else
    (void)expected;(void)listener;return false;
#endif
}
bool publish_remote_checkpoint_listener(std::uint64_t expected,const lifetime::Mark& listener,const Profile& target,
    party_profile::Guid campaign,const bootstrap::BaselineId& base,const checkpoint_transfer::Digest& content,
    std::shared_ptr<const Bytes> image,const lifetime::Mark& source)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    try{
        if(!remote_checkpoint_listener_current(expected,listener)||!remote_host_scope(expected,target,base)||!source.alive()||
           source.same(listener)||!endpoint->publish_attached_checkpoint_transfer(listener,target,campaign,base,content,std::move(image),source))return false;
        remote_checkpoint_source=source;return true;
    }catch(...){return false;}
#else
    (void)expected;(void)listener;(void)target;(void)campaign;(void)base;(void)content;(void)image;(void)source;return false;
#endif
}
bool append_remote_checkpoint_member(std::uint64_t expected,const lifetime::Mark& listener,const lifetime::Mark& writer_source,
        const remote_member_auth::CredentialPtr& approved,bool consent,std::uint64_t pending_pair)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    try{
        if(!consent||!remote_checkpoint_listener_current(expected,listener)||!remote_checkpoint_source||
           !writer_source.alive()||!writer_source.same(*remote_checkpoint_source)||!approved)return false;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        // The native Registry already owns a locally verified fixed roster.
        // An exact user-authorized append must update BOTH this existing
        // borrow and the same attached Endpoint. Otherwise the next real
        // third guest is rejected by remote_paired_preparations() and closes
        // all the established siblings. Never reload an arbitrary vault
        // roster or replace existing identities while live.
        std::optional<managed_guest_party::Roster> expanded;
        if(remote_prepared_scope){
            const auto& held=*remote_prepared_scope;
            if(!prepared_party||!held.ticket||!held.registry_owner.alive()||!held.listener.same(listener)||
               !held.writer.same(writer_source)||held.campaign!=approved->binding().campaign()||
               !prepared_transport.current(*held.ticket,held.registry_owner,endpoint.get(),epoch))return false;
            expanded=managed_guest_party::append_preserving(*prepared_party,approved->binding());
            if(!expanded)return false;
        }else if(!prepared_transport.idle())return false; // a legacy or faulted borrow cannot acquire an appended remote identity
#endif
        // This is the actual protected vault readback, route/source, absence
        // of a pending load/sleep/vote/trial and complete active role cohort
        // validation. No source owner is changed on rejection.
        if(!endpoint->append_attached_checkpoint_member(listener,writer_source,approved,true,pending_pair))return false;
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
        // Only a successful exact Endpoint append commits our preallocated
        // value roster. No throw/second allocation, nominations/leases,
        // primary identity, listener/source or the Registry itself change.
        if(expanded)prepared_party->members.swap(expanded->members);
#endif
        return true;
    }catch(...){return false;}
#else
    (void)expected;(void)listener;(void)writer_source;(void)approved;(void)consent;(void)pending_pair;return false;
#endif
}
std::vector<remote_member_auth::PairingRequest> pending_remote_checkpoint_ip_pairings(std::uint64_t expected,const lifetime::Mark& listener)noexcept{
    try{return remote_checkpoint_listener_current(expected,listener)?endpoint->pending_checkpoint_ip_pairings(listener):
        std::vector<remote_member_auth::PairingRequest>{};}catch(...){return {};}
}
bool approve_remote_checkpoint_ip_pairing(std::uint64_t expected,const lifetime::Mark& listener,std::uint64_t id,
        const remote_member_auth::CredentialPtr& member,bool consent)noexcept{
    try{return consent&&remote_checkpoint_listener_current(expected,listener)&&endpoint->approve_checkpoint_ip_pairing(listener,id,member,true);}
    catch(...){return false;}
}
bool decline_remote_checkpoint_ip_pairing(std::uint64_t expected,const lifetime::Mark& listener,std::uint64_t id,bool consent)noexcept{
    try{return consent&&remote_checkpoint_listener_current(expected,listener)&&endpoint->decline_checkpoint_ip_pairing(listener,id,true);}
    catch(...){return false;}
}
bool pump_remote_checkpoint_listener(std::uint64_t expected,const lifetime::Mark& listener)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    return remote_checkpoint_listener_current(expected,listener)&&endpoint->pump_attached_checkpoint_transfer_listener(listener);
#else
    (void)expected;(void)listener;return false;
#endif
}
unsigned remote_checkpoint_authenticated_readers(std::uint64_t expected,const lifetime::Mark& listener)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    if(!remote_checkpoint_listener_current(expected,listener))return 0;
    return static_cast<unsigned>(std::min<std::size_t>(endpoint->attached_checkpoint_transfer_peer_count(listener),bootstrap::max_managed_guests));
#else
    (void)expected;(void)listener;return 0;
#endif
}
unsigned remote_checkpoint_native_active_count(std::uint64_t expected,const lifetime::Mark& listener)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    if(!remote_checkpoint_listener_current(expected,listener))return 0;
    return static_cast<unsigned>(std::min<std::size_t>(endpoint->attached_checkpoint_native_active_count(listener),bootstrap::max_managed_guests));
#else
    (void)expected;(void)listener;return 0;
#endif
}
unsigned remote_checkpoint_native_waiting(std::uint64_t expected,const lifetime::Mark& listener)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    try{
        if(!remote_checkpoint_listener_current(expected,listener))return 0;
        unsigned waiting=0;
        for(const auto& row:endpoint->checkpoint_native_guest_requests())if(row.live())++waiting;
        return std::min(waiting,bootstrap::max_managed_guests);
    }catch(...){return 0;}
#else
    (void)expected;(void)listener;return 0;
#endif
}
bool visit_remote_checkpoint_native_requests(std::uint64_t expected,const lifetime::Mark& listener,
    const RemoteCheckpointRequestVisitor& visit)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    try{
        if(!visit||!remote_checkpoint_listener_current(expected,listener))return false;
        const auto* actual=endpoint.get();
        const auto requests=actual->checkpoint_native_guest_requests();
        if(requests.size()>bootstrap::max_managed_guests)return false;
        for(const auto& row:requests){
            if(!row.live()||endpoint.get()!=actual||!remote_checkpoint_listener_current(expected,listener)||
               !visit(*actual,row))return false;
            if(endpoint.get()!=actual||!row.live()||!remote_checkpoint_listener_current(expected,listener))return false;
        }
        return true;
    }catch(...){return false;}
#else
    (void)expected;(void)listener;(void)visit;return false;
#endif
}
bool visit_remote_native_owner(std::uint64_t expected,const lifetime::Mark& listener,
    const lifetime::Mark& writer_source,const RemoteNativeOwnerVisitor& visit)noexcept{
#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
    try{
        const auto current=[&]{return remote_checkpoint_listener_current(expected,listener)&&remote_checkpoint_source&&
            remote_checkpoint_source->same(writer_source)&&!writer_source.same(listener);};
        if(!visit||!current())return false;
        auto* const actual=endpoint.get();
        return visit(*actual)&&endpoint.get()==actual&&current();
    }catch(...){return false;}
#else
    (void)expected;(void)listener;(void)writer_source;(void)visit;return false;
#endif
}
bool remote_load_no_guests()noexcept{
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    try{return endpoint&&epoch&&is_host()&&shared_campaign()&&address=="127.0.0.1"&&host_load==LoadStage::idle&&endpoint->checkpoint_native_no_guests();}
    catch(...){return false;}
#else
    return false;
#endif
}
bool begin_remote_load_vote(const bootstrap::BaselineId& target,std::uint64_t ticket,const lifetime::Mark& pin)noexcept{
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    try{return pin.alive()&&remote_checkpoint_attachment&&remote_checkpoint_source&&remote_checkpoint_source->alive()&&
        remote_checkpoint_listener_current(epoch,*remote_checkpoint_attachment)&&endpoint->begin_checkpoint_native_load_vote(target,ticket,pin);}
    catch(...){return false;}
#else
    (void)target;(void)ticket;(void)pin;return false;
#endif
}
RemoteLoadVote remote_load_vote_progress(const bootstrap::BaselineId& target,std::uint64_t ticket)noexcept{
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    try{
        if(!remote_checkpoint_attachment||!remote_checkpoint_source||!remote_checkpoint_source->alive()||
           !remote_checkpoint_listener_current(epoch,*remote_checkpoint_attachment))return RemoteLoadVote::unavailable;
        const auto vote=endpoint->checkpoint_native_load_vote_state(ticket);
        if(!vote||vote->ticket!=ticket||!(vote->target==target)||!vote->required||vote->required>bootstrap::max_managed_guests)return RemoteLoadVote::unavailable;
        using Phase=remote_native_load_vote::Phase;
        switch(vote->phase){
        case Phase::voting:return RemoteLoadVote::voting;
        case Phase::unanimous:return vote->accepted==vote->required?RemoteLoadVote::unanimous:RemoteLoadVote::unavailable;
        case Phase::declined:return RemoteLoadVote::declined;
        case Phase::cancelled:return RemoteLoadVote::cancelled;
        }
    }catch(...){}
#else
    (void)target;(void)ticket;
#endif
    return RemoteLoadVote::unavailable;
}
bool consume_remote_load_vote(const bootstrap::BaselineId& target,std::uint64_t ticket)noexcept{
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    try{return remote_load_vote_progress(target,ticket)==RemoteLoadVote::unanimous&&endpoint->commit_checkpoint_native_load_vote(ticket);}
    catch(...){return false;}
#else
    (void)target;(void)ticket;return false;
#endif
}
void cancel_remote_load_vote(std::uint64_t ticket)noexcept{
#if defined(OXRMP_CHECKPOINT_NATIVE_LOAD_VOTE_PRESENT)
    try{if(remote_checkpoint_attachment&&remote_checkpoint_listener_current(epoch,*remote_checkpoint_attachment))endpoint->cancel_checkpoint_native_load_vote(ticket);}catch(...){}
#else
    (void)ticket;
#endif
}
void stop_remote_checkpoint_listener(std::uint64_t expected,const lifetime::Mark& listener)noexcept{
    if(expected&&expected==epoch&&remote_checkpoint_attachment&&remote_checkpoint_attachment->same_retirement_origin(listener))
        retire_remote_checkpoint_attachment();
}
bool companion_member_matches(const companion::Lease& lease,std::uint64_t peer,const companion::Evidence& actor,const personal::Binding& member) {
    return is_host()&&shared_campaign()&&endpoint->companion_matches(lease,peer,actor,member);
}
resident::Links resident_links() noexcept { return is_host()&&shared_campaign()?endpoint->resident_links():resident::Links{}; }
std::optional<companion_input::Move> resident_control(const resident::ControlLease& lease){
    if(!is_host()||!shared_campaign()||!resident_host_enabled()||lease.session()!=epoch)return {};
    if(!resident_host_open)resident_host_open=endpoint->enable_control_host(new_probe_session());
    if(!resident_host_open||!endpoint->arm_resident_control(lease))return {};
    return endpoint->read_resident_control(lease);
}
bool resident_control_active(const resident::ControlLease& lease){
    return is_host()&&shared_campaign()&&resident_host_enabled()&&lease.session()==epoch&&endpoint->resident_control_active(lease);
}
bool resident_stop_control(const resident::ControlLease& lease){
    return is_host()&&shared_campaign()&&lease.session()==epoch&&endpoint->retire_resident_control(lease);
}
bool resident_feedback(const resident::ControlLease& lease,const companion_input::BodyPose& body){
    return resident_control_active(lease)&&endpoint->publish_resident_feedback(lease,body);
}
std::optional<companion_input::BodyPose> resident_control_view(){
    return !hosting&&shared_campaign()&&resident_guest_enabled()?endpoint->resident_control_view():std::nullopt;
}
namespace {
bool observer_native_enabled(){return host_probe&&flag_enabled("OXRMP_HOST_OBSERVER_WALK")&&is_host()&&shared_campaign();}
}
observer_control::Links observer_control_links(){
    return observer_native_enabled()&&endpoint->enable_observer_control_host()?endpoint->observer_control_links():observer_control::Links{};
}
std::optional<companion_input::Move> observer_control(const observer_control::Lease& lease){
    if(!observer_native_enabled()||lease.session()!=epoch||!endpoint->arm_observer_control(lease))return {};
    return endpoint->read_observer_control(lease);
}
bool observer_control_active(const observer_control::Lease& lease){
    return observer_native_enabled()&&lease.session()==epoch&&endpoint->observer_control_active(lease);
}
std::string native_managed_player_name(const observer_control::Lease& lease){
    return observer_control_active(lease)&&hosting?endpoint->native_managed_player_name(lease):std::string{};
}
bool observer_stop_control(const observer_control::Lease& lease){
    return is_host()&&shared_campaign()&&lease.session()==epoch&&endpoint->retire_observer_control(lease);
}
bool observer_feedback(const observer_control::Lease& lease,const companion_input::BodyPose& body,std::int16_t pitch){
    return observer_control_active(lease)&&endpoint->publish_observer_feedback(lease,body,pitch);
}
void publish_observer_scene(const std::vector<observer_scene::Observation>& rows){if(endpoint&&is_host()&&shared_campaign())endpoint->publish_observer_scene(rows);}
bool capture_native_npc_perception() noexcept{return endpoint&&is_host()&&shared_campaign()&&
    (endpoint->capture_native_npc_perception()||endpoint->capture_checkpoint_native_scene_details());}
void publish_native_npc_perception(std::uint32_t world,const native_npc_perception::HostRows& rows){
    if(endpoint&&is_host()&&shared_campaign()){
        endpoint->observe_native_npc_perception(world,rows);
        endpoint->observe_checkpoint_native_npc_cycles(world,rows);
    }
}
bool capture_native_combat() noexcept{return endpoint&&is_host()&&shared_campaign()&&endpoint->capture_native_combat();}
void publish_native_managed_combat(const std::vector<native_combat::ManagedSample>& rows){if(endpoint&&is_host()&&shared_campaign())endpoint->publish_native_managed_combat(rows);}
bool capture_native_combat_shots() noexcept{return endpoint&&is_host()&&shared_campaign()&&endpoint->capture_native_combat_shots();}
bool record_native_combat_shot(std::uint32_t world,const native_combat::Row& actual){return endpoint&&is_host()&&shared_campaign()&&endpoint->record_native_combat_shot(world,actual);}

namespace {
bool local_observer_actions(const observer_control::Lease& lease){
    if(!observer_native_enabled()||!flag_enabled("OXRMP_HOST_OBSERVER_ACTIONS")||
       lease.session()!=epoch||!endpoint->observer_control_active(lease))return false;
    const auto local=dropin_member::configured_party_bindings(profile,lease.offer().campaign);
    if(!local){endpoint->disable_observer_actions_host();return false;}
    return endpoint->enable_observer_party_actions_host(*local);
}
}
std::optional<personal::Binding> observer_action_binding(const observer_control::Lease& lease){
    return local_observer_actions(lease)?endpoint->observer_action_binding(lease):std::nullopt;
}
bool handle_observer_action(const observer_control::Lease& lease,
    const std::function<observer_action::Outcome(const personal::Binding&,observer_action::Kind)>& handle){
    return local_observer_actions(lease)&&endpoint->handle_observer_action(lease,handle);
}
#if defined(OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE)
namespace {
bool prepared_transport_allowed(){
    return flag_enabled("OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE")&&observer_native_enabled()&&
        flag_enabled("OXRMP_HOST_OBSERVER_ACTIONS")&&dropin_local::opt_in()&&address=="127.0.0.1"&&
        endpoint&&epoch&&!ordinary_host_pending()&&sync_members().empty();
}
// Read the launcher-owned primary and full roster, independent of remotely
// claimed names or the order in which the pending sockets arrive. Recheck
// primary against a second read rather than mixing two mutable config views.
std::optional<managed_guest_party::Roster> prepared_local_party(const observer_control::Lease& lease){
    if(!observer_native_enabled()||!flag_enabled("OXRMP_HOST_OBSERVER_ACTIONS")||
       lease.session()!=epoch||!endpoint->observer_control_active(lease))return {};
    const auto dir=dropin_local::configured();
    const auto first=dropin_member::binding(dir,profile,lease.offer().campaign);
    auto members=dropin_member::party_bindings(dir,profile,lease.offer().campaign);
    const auto checked=dropin_member::binding(dir,profile,lease.offer().campaign);
    if(!first||!members||!checked||!observer_action::same(*first,*checked))return {};
    managed_guest_party::Roster roster{*first,std::move(*members)};
    return managed_guest_party::valid(roster)?std::optional<managed_guest_party::Roster>(std::move(roster)):std::nullopt;
}
struct PreparedSet{std::vector<PreparedParticipant> rows;std::optional<managed_guest_party::Roster> party;};
// Build exact current candidate set under ONE configured protected party.
// A changed primary or member set cannot adopt a surviving native role.
std::optional<PreparedSet> paired_preparations(const std::vector<observer_control::Lease>& candidates,
        const managed_guest_party::Roster* sealed=nullptr){
    if(candidates.size()>bootstrap::max_guests)return {};
    PreparedSet result;auto& rows=result.rows;
    if(sealed)result.party=*sealed;
    for(const auto& l:candidates){
        if(!endpoint->observer_control_active(l))continue;
        auto local=prepared_local_party(l);
        if(!local||(result.party&&!managed_guest_party::same(*result.party,*local)))return {};
        if(!endpoint->enable_observer_party_actions_host(local->members)||!endpoint->enable_native_guest_actor_host())continue;
        const auto m=endpoint->native_guest_actor_binding(l);if(!m)continue;
        if(!managed_guest_party::contains(*local,*m))return {};
        // Legacy observer candidates are filtered above; only actual paired
        // native owners consume the bounded managed party capacity.
        if(rows.size()>=bootstrap::max_managed_guests)return {};
        for(const auto& old:rows)if(old.lease.same_lifetime(l)||old.lease.peer()==l.peer()||
                old.member.player()==m->player())return {};
        if(!result.party)result.party=std::move(local);
        rows.push_back({l,*m});
    }
    return result;
}

#if defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
bool prepared_remote_current(const RemotePreparedScope& scope)noexcept{
    return menu_session::native_menu_host_requested()&&is_host()&&shared_campaign()&&address=="127.0.0.1"&&
        !ordinary_host_pending()&&sync_members().empty()&&remote_checkpoint_source&&
        remote_checkpoint_source->same(scope.writer)&&remote_checkpoint_listener_current(epoch,scope.listener);
}
std::optional<managed_guest_party::Roster> prepared_remote_party(party_profile::Guid campaign){
    const auto ids=remote_member_auth::members(remote_member_auth::Role::host,profile,campaign,true);
    if(!ids||ids->empty()||ids->size()>bootstrap::max_managed_guests)return {};
    std::vector<personal::Binding> members;members.reserve(ids->size());
    for(const auto& id:*ids){
        auto member=personal::bind_guest(profile,campaign,id);if(!member)return {};
        members.push_back(std::move(*member));
    }
    managed_guest_party::Roster roster{members.front(),std::move(members)};
    return managed_guest_party::valid(roster)?std::optional<managed_guest_party::Roster>(std::move(roster)):std::nullopt;
}
std::optional<std::vector<PreparedParticipant>> remote_paired_preparations(const std::vector<observer_control::Lease>& candidates){
    if(!remote_prepared_scope||!prepared_party||!prepared_remote_current(*remote_prepared_scope)||
       candidates.size()>bootstrap::max_managed_guests)return {};
    std::vector<PreparedParticipant> rows;
    for(const auto& lease:candidates){
        if(!lease.alive())continue;
        const auto member=endpoint->checkpoint_native_member_binding(lease,remote_prepared_scope->writer);
        if(!member)continue;
        if(!managed_guest_party::contains(*prepared_party,*member))return {};
        for(const auto& old:rows)if(old.lease.same_lifetime(lease)||old.lease.peer()==lease.peer()||
                old.member.player()==member->player())return {};
        rows.push_back({lease,*member});
    }
    return rows;
}
#endif
}
std::optional<PreparedTransportBorrow> acquire_prepared_guest_transport(const std::vector<observer_control::Lease>& candidates,
    lifetime::Mark owner,void* context,native_guest_transport::Fence::Retire retire) noexcept{
    try{
        if(remote_prepared_scope||!prepared_transport_allowed()||!prepared_transport.idle()||!owner.alive()||!context||!retire||
           candidates.empty()||candidates.size()>bootstrap::max_guests)return {};
        auto selected=paired_preparations(candidates);
        if(!selected||!selected->party||selected->rows.empty()){endpoint->disable_native_guest_actor_host();return {};}
        // Preserve the first nomination only as the initial source-compatible
        // witness. The independent borrow owns the entire protected Registry.
        auto result_lease=selected->rows.front().lease;auto result_member=selected->rows.front().member;
        prepared_party=std::move(selected->party);prepared_nominations=std::move(selected->rows);
        auto ticket=prepared_transport.attach(endpoint.get(),epoch,owner,context,retire);
        if(!ticket){prepared_nominations.clear();prepared_party.reset();endpoint->disable_native_guest_actor_host();return {};}
        static_assert(std::is_nothrow_move_constructible_v<PreparedTransportBorrow>);
        return PreparedTransportBorrow{endpoint.get(),epoch,std::move(result_lease),std::move(result_member),*ticket};
    }catch(...){
        if(endpoint&&prepared_transport.idle()){prepared_nominations.clear();prepared_party.reset();endpoint->disable_native_guest_actor_host();}
        return {};
    }
}
std::optional<PreparedTransportBorrow> acquire_remote_prepared_guest_transport(const checkpoint_transfer::NativeRequest& request,
    const observer_control::Lease& lease,const lifetime::Mark& writer_source,lifetime::Mark owner,
    void* context,native_guest_transport::Fence::Retire retire) noexcept{
#if defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
    try{
        if(remote_prepared_scope||!prepared_transport.idle()||!owner.alive()||!context||!retire||
           !request.live()||!lease.alive()||!remote_checkpoint_attachment||!remote_checkpoint_source||
           !remote_checkpoint_source->same(writer_source))return {};
        RemotePreparedScope scope{*remote_checkpoint_attachment,writer_source,request.member().campaign(),owner,{}};
        if(!prepared_remote_current(scope)||
           !endpoint->checkpoint_native_pending_control_current(request,lease,writer_source))return {};
        const auto member=endpoint->checkpoint_native_member_binding(lease,writer_source);
        auto roster=prepared_remote_party(scope.campaign);
        if(!member||!roster||!observer_action::same(*member,request.member())||
           !managed_guest_party::contains(*roster,*member)||
           !prepared_remote_current(scope)||!endpoint->checkpoint_native_pending_control_current(request,lease,writer_source))return {};
        // Copy the actual Book lease and approved stable roster before the
        // exclusive Fence permits the real native Registry to retain Endpoint.
        auto result_lease=lease;auto result_member=*member;
        prepared_party=std::move(*roster);prepared_nominations={{lease,*member}};
        auto ticket=prepared_transport.attach(endpoint.get(),epoch,owner,context,retire);
        if(!ticket){prepared_nominations.clear();prepared_party.reset();remote_prepared_scope.reset();return {};}
        // Keep only nonowning exact Fence evidence for the later explicit
        // invitation append; no individual guest lease owns this borrow.
        scope.ticket=*ticket;remote_prepared_scope=scope;
        return PreparedTransportBorrow{endpoint.get(),epoch,std::move(result_lease),std::move(result_member),*ticket};
    }catch(...){
        if(prepared_transport.idle()){prepared_nominations.clear();prepared_party.reset();remote_prepared_scope.reset();}
        return {};
    }
#else
    (void)request;(void)lease;(void)writer_source;(void)owner;(void)context;(void)retire;return {};
#endif
}
std::optional<std::vector<PreparedParticipant>> sync_prepared_guest_transport(const native_guest_transport::Fence::Ticket& ticket,
    const lifetime::Mark& owner,const std::vector<observer_control::Lease>& candidates) noexcept{
    try{
#if defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
        if(remote_prepared_scope){
            if(!prepared_transport.current(ticket,owner,endpoint.get(),epoch)||!prepared_party)return {};
            auto selected=remote_paired_preparations(candidates);
            if(!selected){prepared_nominations.clear();return {};}
            prepared_nominations=*selected;return std::move(*selected);
        }
#endif
        if(!prepared_transport_allowed()||!prepared_transport.current(ticket,owner,endpoint.get(),epoch)||!prepared_party)return {};
        auto selected=paired_preparations(candidates,&*prepared_party);
        if(!selected){prepared_nominations.clear();endpoint->disable_native_guest_actor_host();return {};}
        prepared_nominations=selected->rows;return std::move(selected->rows);
    }catch(...){return {};}
}
bool release_prepared_guest_transport(const native_guest_transport::Fence::Ticket& ticket,const lifetime::Mark& owner) noexcept{
    if(!prepared_transport.release(ticket,owner,endpoint.get(),epoch))return false;
    const bool remote=remote_prepared_scope.has_value();remote_prepared_scope.reset();
    prepared_nominations.clear();prepared_party.reset();if(endpoint&&!remote)endpoint->disable_native_guest_actor_host();
    return true;
}
std::optional<personal::Binding> current_prepared_guest_transport(const native_guest_transport::Fence::Ticket& ticket,
    const lifetime::Mark& owner,const observer_control::Lease& lease) noexcept{
    try{
#if defined(OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT)
        if(remote_prepared_scope){
            if(!prepared_transport.current(ticket,owner,endpoint.get(),epoch)||!prepared_party||
               !prepared_remote_current(*remote_prepared_scope))return {};
            for(const auto& row:prepared_nominations)if(row.lease.same_lifetime(lease)){
                const auto member=endpoint->checkpoint_native_member_binding(lease,remote_prepared_scope->writer);
                return member&&managed_guest_party::contains(*prepared_party,*member)&&observer_action::same(*member,row.member)?member:std::nullopt;
            }
            return {};
        }
#endif
        if(!prepared_transport_allowed()||!prepared_transport.current(ticket,owner,endpoint.get(),epoch)||!prepared_party)return {};
        const auto local=prepared_local_party(lease);
        if(!local||!managed_guest_party::same(*prepared_party,*local)||
           !endpoint->enable_observer_party_actions_host(local->members))return {};
        for(const auto& row:prepared_nominations)if(row.lease.same_lifetime(lease)){
            const auto member=endpoint->native_guest_actor_binding(lease);
            return member&&managed_guest_party::contains(*prepared_party,*member)&&observer_action::same(*member,row.member)?member:std::nullopt;
        }
        return {};
    }catch(...){return {};}
}
std::optional<PreparedPartyMember> current_prepared_guest_party(const native_guest_transport::Fence::Ticket& ticket,
    const lifetime::Mark& owner,const observer_control::Lease& lease) noexcept{
    try{
        const auto member=current_prepared_guest_transport(ticket,owner,lease);
        if(!member||!prepared_party||!prepared_transport.current(ticket,owner,endpoint.get(),epoch))return {};
        return PreparedPartyMember{*prepared_party,*member};
    }catch(...){return {};}
}
bool cancel_native_sleep_vote(const observer_control::Lease& lease,std::uint64_t session,std::uint64_t ticket) noexcept{
    try{
        if(!session||!ticket||lease.session()!=session)return false;
        // A replaced/destroyed Endpoint cannot retain this old ballot. Do
        // not touch a successor, and never require fresh ACK/pose proof to
        // cancel an already executing vote after an ordinary observation gap.
        if(!lease.alive()||!endpoint||epoch!=session)return true;
        if(!hosting)return false;
        return endpoint->finish_native_party_sleep(lease,ticket,false)||!endpoint->native_party_sleep_blocked(lease);
    }catch(...){return false;}
}
std::optional<native_party_sleep::Vote> observe_native_sleep_vote(const observer_control::Lease& lease,std::uint64_t session,std::uint64_t ticket) noexcept{
    try{
        if(!session||!ticket||lease.session()!=session||!lease.alive()||!hosting||!endpoint||epoch!=session)return {};
        return endpoint->native_party_sleep_vote(lease,ticket);
    }catch(...){return {};}
}
#endif
companion::Authority companion_authority() noexcept {
    return is_host()&&shared_campaign()?companion::Authority{endpoint.get(),epoch,endpoint->ground_generation()}:companion::Authority{};
}
bool register_world_object(std::uint64_t id,ObjectKind kind,const std::array<std::int32_t,3>& position,bool open,bool locked,bool requestable) {
    return hosting && endpoint && endpoint->register_world_object(id,kind,position,open,locked,requestable);
}
bool observe_world_object(std::uint64_t id,bool open,bool locked) {
    return hosting && endpoint && endpoint->observe_world_object(id,open,locked);
}
std::optional<WorldObject> world_object(std::uint64_t id) {
    return endpoint?endpoint->world_object(id):std::nullopt;
}
bool request_world(std::uint64_t id,ObjectAction action) {
    if(!endpoint || interaction_sequence==0xffffffffu) return false;
    auto state=endpoint->world_object(id);
    if(!state || !endpoint->interact({interaction_sequence+1,id,state->revision,action})) return false;
    ++interaction_sequence; return true;
}
bool observe_contents(std::uint64_t id,const std::vector<SectionCount>& sections) {
    return hosting && endpoint && endpoint->observe_contents(id,sections);
}
std::optional<ContentsSnapshot> container_contents(std::uint64_t id) {
    return endpoint?endpoint->container_contents(id):std::nullopt;
}
std::uint32_t ground_generation() noexcept {return endpoint?endpoint->ground_generation():0;}
bool ground_publish(const ground_loot::List& drops){return endpoint && endpoint->ground_publish(drops);}
std::vector<std::array<std::int32_t,3>> native_ground_interests(){return endpoint&&hosting?endpoint->native_ground_interests():std::vector<std::array<std::int32_t,3>>{};}
bool publish_native_ground_scene(const native_ground_scene::Rows& actual){return endpoint&&hosting&&endpoint->observe_native_ground_scene(actual);}
std::vector<ground_loot::OwnedDrop> ground_peers(){return endpoint?endpoint->ground_peers():std::vector<ground_loot::OwnedDrop>{};}
bool native_inventory_enabled() noexcept {
    const char* value=std::getenv("OXRMP_NATIVE_INVENTORY");
    return session_ready() && value && std::strcmp(value,"1")==0;
}
void note_ownership(std::uint16_t local) noexcept {
    try {
        if(native_inventory_enabled() && hosting && local!=0xffffu && ownership_candidates.size()<128)
            ownership_candidates.insert(local);
    } catch(...) {}
}
bool publish_reserve(reserve::Counts c){return is_host()&&endpoint&&endpoint->observe_reserve(c);}
std::optional<reserve::Counts> party_reserve(){return endpoint?endpoint->party_reserve():std::nullopt;}
void lost_reserve_item(std::uint16_t local) noexcept {
    reserve::local_store().erase(local); // Even a same-ID, same-type repick loses the old mark.
    if(is_host() && party_profile::is_campaign(profile))handoff_retire(local);
}
void retire_native_item(std::uint16_t local) noexcept {
    reserve::local_store().erase(local);
    handoff_retire(local);
    try {
        ownership_candidates.erase(local);
        if(!hosting || !endpoint || !endpoint->active()) return;
        if(auto item=native_registry.retire(local)) endpoint->observe_native_item(*item);
    } catch(...) {}
}
std::vector<std::uint16_t> native_item_candidates() {
    auto result=native_registry.active_ids();
    result.insert(result.end(),ownership_candidates.begin(),ownership_candidates.end());
    ownership_candidates.clear(); return result;
}
void observe_native_item(std::uint16_t local,std::uint64_t identity,std::uint64_t section,NativeLocation location,std::uint16_t condition,const std::array<std::int32_t,3>& position) {
    if(!native_inventory_enabled() || !hosting) return;
    if(auto old=native_registry.current(local))
        if(old->identity!=identity || old->section!=section) retire_native_item(local);
    if(auto item=native_registry.observe(local,identity,section,location,condition,position)) endpoint->observe_native_item(*item);
}
std::vector<NativeItem> native_item_snapshots() { return endpoint?endpoint->native_item_snapshots():std::vector<NativeItem>{}; }
std::optional<NativeItem> native_item(std::uint64_t token) { return endpoint?endpoint->native_item(token):std::nullopt; }
std::vector<RemoteView> visible() {
    std::vector<RemoteView> result;
    for(const auto& entry:replicas.visible(time_now()))
        result.push_back({entry.first,entry.second.position,entry.second.look,entry.second.moving,entry.second.body_yaw,entry.second.motion,entry.second.direction,entry.second.appearance,entry.second.equipment,entry.second.health,entry.second.action,entry.second.pose_age_s,entry.second.detail});
    return result;
}
std::uint64_t campaign_level() noexcept { return session_ready()?campaign_level_id(profile.adapter):0; }
bool capture_checkpoint_native_scene() noexcept{return endpoint&&is_host()&&shared_campaign()&&endpoint->capture_checkpoint_native_scene();}
void publish_checkpoint_native_scene(bool complete,const std::map<std::uint64_t,std::uint64_t>& models,
    const std::optional<npc_scene::HostActor>& host,const std::vector<visual_overlay::Row>& actions,
    const remote_live_scene::NativeDeathSamples& dying,const corpse_pose::Rows& corpses,const party_gait::HostAnimation& host_animation,const party_gadget::Host& host_gadgets,
    const native_npc_identity::Communities& communities){
    if(endpoint&&is_host()&&shared_campaign())endpoint->publish_checkpoint_native_scene(complete,models,host,actions,dying,corpses,host_animation,host_gadgets,communities);}
bool capture_checkpoint_native_death() noexcept{return endpoint&&is_host()&&shared_campaign()&&endpoint->capture_checkpoint_native_death();}
std::vector<corpse_pose::Position> checkpoint_native_death_interests(){return endpoint&&is_host()&&shared_campaign()?endpoint->checkpoint_native_death_interests():std::vector<corpse_pose::Position>{};}
bool capture_checkpoint_native_scene_details() noexcept{return endpoint&&is_host()&&shared_campaign()&&endpoint->capture_checkpoint_native_scene_details();}
std::vector<corpse_pose::Position> checkpoint_native_scene_interests(){return endpoint&&is_host()&&shared_campaign()?endpoint->checkpoint_native_scene_interests():std::vector<corpse_pose::Position>{};}
bool capture_npc_models() noexcept{return endpoint&&endpoint->capture_npc_models();}
void publish_npc_models(const std::map<std::uint64_t,std::uint64_t>& models){if(endpoint)endpoint->observe_npc_models(models);}
void publish_npc_camera(std::optional<npc_scene::Camera> shot){if(endpoint)endpoint->observe_npc_camera(std::move(shot));}
bool capture_npc_host() noexcept{return endpoint&&endpoint->capture_npc_host();}
void publish_npc_host(std::optional<npc_scene::HostActor> shot){if(endpoint)endpoint->observe_npc_host(std::move(shot));}
bool capture_visual_overlay() noexcept{return endpoint&&endpoint->capture_visual_overlay();}
void publish_visual_overlay(std::vector<visual_overlay::Row> rows){if(endpoint)endpoint->publish_visual_overlay(std::move(rows));}
bool capture_corpse_scene() noexcept{return endpoint&&endpoint->capture_corpse_scene();}
std::vector<corpse_pose::Position> corpse_scene_interests(){return endpoint&&hosting?endpoint->corpse_scene_interests():std::vector<corpse_pose::Position>{};}
void publish_corpse_scene(corpse_pose::Rows rows){if(endpoint)endpoint->publish_corpse_scene(std::move(rows));}
bool capture_checkpoint_native_artifacts() noexcept{return endpoint&&is_host()&&shared_campaign()&&endpoint->capture_checkpoint_native_artifacts();}
std::vector<corpse_pose::Position> checkpoint_native_artifact_interests(){return endpoint&&is_host()&&shared_campaign()?endpoint->checkpoint_native_artifact_interests():std::vector<corpse_pose::Position>{};}
void publish_checkpoint_native_artifacts(bool complete,const native_world_props::Rows& rows,const native_world_props::VisibleIds& visible){
    if(endpoint&&is_host()&&shared_campaign())endpoint->publish_checkpoint_native_artifacts(complete,rows,visible);
}
bool capture_native_world_props() noexcept{return endpoint&&hosting&&endpoint->capture_native_world_props();}
std::vector<corpse_pose::Position> world_props_interests(){return endpoint&&hosting?endpoint->native_world_props_interests():std::vector<corpse_pose::Position>{};}
void publish_native_world_props(bool complete,native_world_props::Rows rows,native_world_props::VisibleIds visible){if(endpoint&&hosting)endpoint->observe_native_world_props(endpoint->ground_generation(),std::move(rows),complete,std::move(visible));}
bool publish_agent_scan(bool complete,agent_roster::List rows){return endpoint&&endpoint->publish_agent_scan(complete,std::move(rows));}
bool agent_scan_verified(){return endpoint&&endpoint->agent_scan_verified();}
bool observe_agent(const AgentState& state) { return is_host() && endpoint->observe_agent(state); }
bool observe_quest(const QuestState& state) { return is_host() && endpoint->observe_quest(state); }
bool observe_journal(JournalBook b){ return is_host() && endpoint->observe_journal(std::move(b)); }
JournalPtr journal(){return session_ready()?endpoint->journal():JournalPtr{};}
std::vector<AgentState> agent_snapshots() { return session_ready()?endpoint->agent_snapshots():std::vector<AgentState>{}; }
std::vector<AgentState> agent_presentations() { return session_ready()?endpoint->agent_presentations():std::vector<AgentState>{}; }
std::vector<QuestState> quest_snapshots() { return session_ready()?endpoint->quest_snapshots():std::vector<QuestState>{}; }
void submit_stock_probe(const std::optional<stock_probe::Sample>& s) noexcept {
    if(!host_probe||!shared_campaign()||!is_host()||!endpoint)return;
    try{
        if(last_stock&&(!s||!entity_probe::same(s->source,last_stock->source))){
            (void)endpoint->retire_entity(last_stock->source,last_stock->row.entity,last_stock->row.ordinal);last_stock.reset();
        }
        if(s&&endpoint->observe_entity(s->source,s->row)&&!last_stock)last_stock=s;
    }catch(...){fence_dropin_base();}
}
void fence_dropin_base() noexcept {
    retire_remote_checkpoint_attachment();
    last_stock.reset();
    pending_probe.reset();next_probe_capture={};probe_published_notice=false;
    if(probe_stage_stamp!=UINT64_MAX)++probe_stage_stamp;
    invalidate_journal_observation();
    try{if(host_probe&&endpoint)endpoint->fence_dropin();}catch(...){clear_connection();}
}
void stage_dropin_base(const Profile& target,party_profile::Guid campaign,const bootstrap::BaselineId& base) noexcept {
    try{
        fence_dropin_base();
        if(!host_probe||!shared_campaign()||!is_host()||host_load!=LoadStage::idle||probe_stage_stamp==UINT64_MAX||base.epoch!=epoch||
            campaign==party_profile::Guid{}||target.adapter!=profile.adapter||!bootstrap::compatible_world(target,profile)||
            !bootstrap::valid_base(target,base))return;
        pending_probe=PendingProbe{target,campaign,base};
    }catch(...){fence_dropin_base();}
}
void invalidate_journal_observation() noexcept {
    if(endpoint&&is_host()&&shared_campaign())endpoint->invalidate_journal_observation();
}
std::optional<CanonicalJournalScope> canonical_journal_scope() noexcept {
    if(!endpoint||!is_host()||!shared_campaign()||host_load!=LoadStage::idle)return {};
    const auto generation=endpoint->ground_generation();const auto level=campaign_level_id(profile.adapter);
    if(!generation||!level||!epoch)return {};
    return CanonicalJournalScope{epoch,level,probe_stage_stamp,generation};
}
bool canonical_journal_due() noexcept {
    return host_probe&&pending_probe&&Clock::now()>=next_probe_capture;
}
bool observe_canonical_journal(const CanonicalJournalScope& witnessed,JournalBook book) noexcept {
    try{
        const auto current=canonical_journal_scope();
        if(!current||!(*current==witnessed)||book.revision||book.epoch||!valid_journal(book)){
            invalidate_journal_observation();return false;
        }
        const auto previous=endpoint->journal();
        const bool same=previous&&previous->epoch==witnessed.generation&&previous->omitted==book.omitted&&previous->rows==book.rows;
        // Observe unchanged rows too: this refreshes the host publication
        // witness without replacing the displayed edition or its revision.
        if(!endpoint->observe_journal(std::move(book))&&!same){invalidate_journal_observation();return false;}
        if(canonical_journal_due()){
            next_probe_capture=Clock::now()+std::chrono::milliseconds(300);
            const auto& base=*pending_probe;
            if(base.base.epoch!=epoch)pending_probe.reset();
            else if(endpoint->publish_dropin(base.target,base.campaign,base.base)){
                pending_probe.reset();probe_published_notice=true;
            }
        }
        return true;
    }catch(...){
        // If publication itself failed after starting a probe, revoke that
        // pending offer too rather than leaving a partial ready claim.
        fence_dropin_base();return false;
    }
}
void observe_canonical_quest_markers(const CanonicalJournalScope& witnessed,const std::optional<native_quest_markers::Source>& source) noexcept {
    try{
        const auto current=canonical_journal_scope();
        if(!current||!(*current==witnessed))return;
        (void)endpoint->observe_native_quest_markers(endpoint->journal(),source);
    }catch(...){ /* Journal observation remains independent of optional marker capture. */ }
}
bool ordinary_host_pending() noexcept {return host_load!=LoadStage::idle;}
void ordinary_load_begin() noexcept {
    if(!shared_campaign())return;
    if(!is_host()){
        // May outlive CLevel, native::stop(), a map or world change. Only menu selection clears it.
        menu_session::guest_load_quarantine=true;stop();return;
    }
    fence_dropin_base();host_load=LoadStage::reading;
    try {talk_barrier(true,false);endpoint->flush_world_fence();}
    catch(...) {menu_session::guest_load_quarantine=true;stop();} // no authority after a failed pre-load fence
}
void ordinary_load_verified() noexcept {
    if(host_load==LoadStage::reading)host_load=LoadStage::verified;
}
void ordinary_load_actor(bool matching) noexcept {
    if(matching && host_load==LoadStage::verified)host_load=LoadStage::idle;
}
void stop() noexcept { menu_session::current_link=menu_session::guest_load_quarantine?menu_session::Link::local_load:menu_session::Link::waiting; clear_connection(); retry.reset(); configured=false; enabled=false; hosting=false; host_probe=false; port=29860; map.clear(); address.clear(); }
}

#include "dialogue_transport.inc"

#include "checkpoint_transport.inc"
#include "rescue_transport.inc"

#include "handoff_transport.inc"

#include "peer_identity_transport.inc"

#include "environment_transport.hpp"
#include "environment_transport.inc"
