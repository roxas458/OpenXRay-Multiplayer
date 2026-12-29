#pragma once
#include "save_world_witness.hpp"
#include "dropin_local_files.hpp"
#include <array>
#include <cmath>
#include <limits>
#include <thread>
namespace oxrmp::native_arrival_writer {
// Local, read-only witness of the pinned stock exclusive arrival writer. It
// grants no departure/admission/inventory privilege, and holds no live pointer
// beyond the actual change_level owner stack. Never consume a network claim.
using Point=std::array<float,3>;
struct Place{std::uint16_t actor=UINT16_MAX;std::uint64_t section{};std::uint16_t graph=UINT16_MAX;std::uint32_t node=UINT32_MAX;Point position{},angle{};};
inline bool operator==(const Place& a,const Place& b){return a.actor==b.actor&&a.section==b.section&&a.graph==b.graph&&a.node==b.node&&a.position==b.position&&a.angle==b.angle;}
inline bool operator!=(const Place& a,const Place& b){return !(a==b);}
// Current canonical actor-0 roots and phases, without calling the task manager,
// invoking Lua or generating a journal publication while the story CSE is staged.
struct Objective{const void* identity{};std::uint32_t phase{};std::uint64_t received{},finished{};};
inline bool operator==(const Objective& a,const Objective& b){return a.identity==b.identity&&a.phase==b.phase&&a.received==b.received&&a.finished==b.finished;}
struct Task{const void* root{};std::string id;std::uint16_t active{};std::vector<Objective> objectives;};
inline bool operator==(const Task& a,const Task& b){return a.root==b.root&&a.id==b.id&&a.active==b.active&&a.objectives==b.objectives;}
enum class ActorStateKind : std::uint8_t {direct,retail_script};
struct Owner{
    save_world_witness::Scope party;party_profile::Guid campaign{};std::uint32_t generation{};
    const void* scene{};const void* server{};const void* actor{};const void* story{};const void* registry{};const void* manager{};const void* rows{};
    std::vector<Task> tasks;
    ActorStateKind actor_state_kind=ActorStateKind::direct;
};
inline bool same_owner(const Owner& a,const Owner& b){return a.party==b.party&&a.campaign==b.campaign&&a.generation==b.generation&&
    a.scene==b.scene&&a.server==b.server&&a.actor==b.actor&&a.story==b.story&&a.registry==b.registry&&a.manager==b.manager&&a.rows==b.rows&&a.tasks==b.tasks&&a.actor_state_kind==b.actor_state_kind;}
struct Route{Owner source;std::uint64_t target{},changer{},nonce{};std::uint32_t transaction{};Place actor_target;};
struct Live{Owner owner;std::uint64_t actor_level{};Place place;};
struct Proof{save_world_witness::Scope scope,source_scope;std::uint32_t source_generation{};Place target;
    std::uint64_t changer{};std::uint64_t nonce{};std::uint32_t transaction{};std::string slot;
    party_profile::Guid campaign{};party_disk::Pinned image;save_world_witness::Frozen world;};
inline std::string slot_name(const Route& r){return "oxrmp_tr_"+std::to_string(r.nonce)+"_"+std::to_string(r.transaction)+"_1";}
inline bool finite(const Point& p){return std::all_of(p.begin(),p.end(),[](float v){return std::isfinite(v)&&std::abs(v)<=1000000.f;});}
inline bool valid(const Place& p){return p.actor==0&&p.section&&p.graph!=UINT16_MAX&&p.node!=UINT32_MAX&&finite(p.position)&&finite(p.angle);}
inline bool valid(const Owner& o){
    if(!o.party.valid()||o.party.actor!=0||o.party.members.size()!=1||o.party.members.front()!=1||o.campaign==party_profile::Guid{}||!(o.generation&1u)||
       !o.scene||!o.server||!o.actor||!o.story||!o.registry||!o.manager||(!o.rows&&!o.tasks.empty())||o.tasks.size()>256||
       (o.actor_state_kind!=ActorStateKind::direct&&o.actor_state_kind!=ActorStateKind::retail_script))return false;
    std::size_t n=0;for(const auto& task:o.tasks){
        if(!task.root||task.id.empty()||task.id.size()>256||task.objectives.empty()||task.objectives.size()>512-n||task.active>=task.objectives.size())return false;
        n+=task.objectives.size();for(const auto& row:task.objectives)if(!row.identity||row.phase>2)return false;
    }
    return true;
}
inline bool valid(const Route& r){return valid(r.source)&&r.target&&r.target!=r.source.party.level&&r.changer&&r.nonce&&r.transaction&&valid(r.actor_target)&&
    checkpoint_file::valid_slot(slot_name(r));}
namespace detail {
using View=host_save_baseline::detail::View;
inline float real(View& v){static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559);std::uint32_t bits=static_cast<std::uint32_t>(v.le(4));
    v.skip(4);float f;std::memcpy(&f,&bits,4);return f;}
struct Read{Place place;std::uint64_t digest{};};
// Only the already verified live stock actor (ID 0, exact actor section) may be
// described. Pinned Spawn_Write v128 writes position and angle in the generic
// prefix. CSE_ALifeCreatureActor inherits CSE_ALifeCreatureAbstract ->
// CSE_ALifeDynamicObjectVisual -> CSE_ALifeDynamicObject -> CSE_ALifeObject:
// STATE_Write first writes graph (u16), distance (f32), direct (u32), node (u32).
// Never reconstruct an object, execute a script, interpret other species or
// read a save supplied by a client. Bounds/length/version checked throughout.
inline std::optional<Read> serialized(const void* ptr,std::size_t size,std::uint16_t actor,std::uint64_t section,
        ActorStateKind encoding,const save_world_witness::ActorStateBoundary& bound)noexcept{
    if(!ptr||!size||size>512u*1024u*1024u||actor!=0||!section)return {};
    View stream{static_cast<const std::uint8_t*>(ptr),size};std::optional<Read> found;bool object_chunk=false;
    for(unsigned chunks=0;stream.n;++chunks){
        std::uint32_t tag{};View objects{};if(chunks>=64||!stream.next(tag,objects))return {};
        if(tag!=2)continue;
        if(object_chunk||objects.n<4)return {};
        object_chunk=true;
        const auto count=objects.le(4),digest=checkpoint_file::fingerprint(objects.p,objects.n);objects.skip(4);
        if(!count||count>65535)return {};
        for(std::uint32_t i=0;i<count;++i){
            View s{},update{};std::uint64_t kind{};
            if(!save_world_witness::detail::packet(objects,1,s)||!save_world_witness::detail::packet(objects,0,update))return {};
            // Packet View excludes the two-byte M_SPAWN header, while the
            // actual base writer's w_tell includes it.
            const auto* payload=s.p;const auto packet_size=s.n+2;
            if(!save_world_witness::detail::string0(s,63,true,&kind)||!save_world_witness::detail::string0(s,255,false)||s.n<46)return {};
            Place p;p.section=kind;s.skip(2);for(auto& x:p.position)x=real(s);for(auto& x:p.angle)x=real(s);
            s.skip(2);p.actor=static_cast<std::uint16_t>(s.le(2));s.skip(2);
            if(p.actor!=actor)continue;
            if(found||kind!=section||s.le(2)!=UINT16_MAX)return {};
            s.skip(2);
            if(s.le(2)!=UINT16_MAX)return {};
            s.skip(2);
            if((s.le(2)&57u)!=41u)return {};
            s.skip(2); // local, asplayer, version; NEVER phantom
            if(s.le(2)!=128)return {};
            s.skip(6); // version, gameType, script version
            const auto custom=static_cast<std::size_t>(s.le(2));s.skip(2);
            if(custom>s.n||s.n-custom<20)return {};
            s.skip(custom+2); // skip the actual client_data and spawn ID
            if(s.le(2)!=s.n)return {};
            const auto state_start=static_cast<std::size_t>(s.p-payload)+2; // actual u16 STATE length offset
            if(bound.packet_size!=packet_size||bound.native_end>packet_size||bound.native_end<state_start+18||
               bound.holder!=UINT16_MAX)return {};
            const auto* native_end=payload+bound.native_end-2;
            const View holder{native_end-2,2}; // actual native CSE field, not the wrapper's final bytes
            if(holder.le(2)!=bound.holder)return {};
            const auto trailer=packet_size-bound.native_end;
            if(encoding==ActorStateKind::direct){
                if(trailer)return {}; // direct O_ACTOR has no script tail
            }else if(encoding==ActorStateKind::retail_script){
                // Pinned CoP se_actor::STATE_Write calls the native base,
                // writes a bool, then _g set_save_marker writes u16 count=1.
                // Neither the bool nor the marker is the native holder.
                if(trailer!=3||native_end[0]>1||native_end[1]!=1||native_end[2]!=0)return {};
            }else return {};
            s.skip(2);
            p.graph=static_cast<std::uint16_t>(s.le(2));s.skip(10);p.node=static_cast<std::uint32_t>(s.le(4));
            if(!valid(p)||update.n<40)return {};
            // Stock creature UPDATE_Read overrides o_Position from its own
            // packet. Direct inherited ALife UPDATE prefix is empty. Verify
            // that second position and route-assigned yaw/pitch/roll too, not
            // merely the generic SPAWN fields that loading could overwrite.
            const auto health=real(update);update.skip(5);Point position{};for(auto& x:position)x=real(update);
            (void)real(update); // model yaw is not set by the stock route
            const auto yaw=real(update),pitch=real(update),roll=real(update);
            if(!std::isfinite(health)||health<=0.f||position!=p.position||yaw!=p.angle[1]||pitch!=p.angle[0]||roll!=0.f)return {};
            found=Read{p,digest};
        }
        if(objects.n)return {};
    }
    return found;
}
}
inline std::optional<Place> serialized_place(const void* ptr,std::size_t n,std::uint16_t actor,std::uint64_t section,
        ActorStateKind encoding,const save_world_witness::ActorStateBoundary& bound)noexcept{
    const auto p=detail::serialized(ptr,n,actor,section,encoding,bound);return p?std::optional<Place>{p->place}:std::nullopt;
}
class Pass final{
    enum class Phase{prepared,opened,writing,serialized,written,done,failed};
    const Route route_;
    const std::thread::id thread_=std::this_thread::get_id();
    Phase phase_=Phase::failed;
    std::optional<host_save_baseline::SourceFacts> source_;
    party_disk::Pinned image_;
    std::filesystem::path file_;
    bool thread()const noexcept{return thread_==std::this_thread::get_id();}
    bool same_live(const Live& l)const{return same_owner(route_.source,l.owner)&&l.actor_level==route_.target&&l.place==route_.actor_target;}
    save_world_witness::Scope target_scope()const{auto s=route_.source.party;s.level=route_.target;return s;}
    bool disk_still_exact()const{
        if(!image_||image_->bytes.size()<=sizeof(checkpoint_file::Header)||file_.empty()||!dropin_local::io::safe_dir(file_.parent_path())||!dropin_local::io::ordinary(file_,false)||std::filesystem::hard_link_count(file_)!=1)return false;
        checkpoint_file::Header h{};std::memcpy(h.data(),image_->bytes.data(),sizeof(h));
        return checkpoint_file::verify(file_,h,image_->bytes.data()+sizeof(h),image_->bytes.size()-sizeof(h));
    }
    bool fail()noexcept{phase_=Phase::failed;source_.reset();image_.reset();file_.clear();return false;}
public:
    Pass(Route r,const Live& before):route_(std::move(r)){
        if(valid(route_)&&same_owner(route_.source,before.owner)&&before.actor_level==route_.source.party.level&&
           valid(before.place)&&before.place.actor==route_.actor_target.actor&&before.place.section==route_.actor_target.section)phase_=Phase::prepared;
    }
    Pass(const Pass&)=delete;Pass& operator=(const Pass&)=delete;
    // Entire pass is tethered to one explicit stock oxrmp_checkpoint call, on
    // the game owner thread, while the actual story CSE is temporarily at the
    // target graph. Actual source scene remains loaded and protected by travel.
    bool begin(const std::string& slot,const Live& live)noexcept{
        if(!thread()||phase_!=Phase::prepared)return false;
        try{if(slot!=slot_name(route_)||!same_live(live))return fail();phase_=Phase::opened;return true;}catch(...){return fail();}
    }
    save_world_witness::Scope enter(const std::string& slot,const Live& live)noexcept{
        if(!thread()||phase_==Phase::prepared||phase_==Phase::failed||phase_==Phase::done)return {};
        try{if(phase_!=Phase::opened||slot!=slot_name(route_)||!same_live(live)){fail();return {};}
            phase_=Phase::writing;return target_scope();}catch(...){fail();return {};}
    }
    // Actual same writer uncompressed source and its real stock journal range.
    // No decompression of arbitrary or independently supplied checkpoint files.
    bool serialized(const std::string& slot,const Live& live,const void* bytes,std::size_t n,const host_save_baseline::SourceFacts& facts)noexcept{
        if(!thread()||phase_!=Phase::writing)return false;
        try{
            if(slot!=slot_name(route_)||!same_live(live)||facts.source_size!=n||facts.spawn!=route_.source.party.world.spawn||facts.lineage!=route_.source.campaign||
               (facts.attribution_world&&!(route_.source.party.world==*facts.attribution_world))||
               !facts.world_sample||!(facts.world_sample->party==target_scope())||!facts.objects||facts.objects!=facts.world_sample->objects.size()||
               !facts.world_sample->object_digest||!facts.world_sample->journal.bytes||!facts.world_sample->journal.digest||
               !facts.world_sample->actor_state)return fail();
            const auto exact=detail::serialized(bytes,n,route_.actor_target.actor,route_.actor_target.section,
                route_.source.actor_state_kind,*facts.world_sample->actor_state);
            if(!exact||exact->place!=route_.actor_target||exact->digest!=facts.world_sample->object_digest)return fail();
            source_=facts;phase_=Phase::serialized;return true;
        }catch(...){return fail();}
    }
    // Only the verified exclusive stock writer callback supplies bytes. Check
    // local disk again and capture one immutable allocation, never touch a save.
    bool written(const std::string& slot,const Live& live,const std::filesystem::path& saves,const std::uint32_t* header,const void* compressed,std::size_t count)noexcept{
        if(!thread()||phase_!=Phase::serialized)return false;
        try{
            if(slot!=slot_name(route_)||!same_live(live)||!source_||!header||header[0]!=UINT32_MAX||header[1]!=7||header[2]!=source_->source_size||
               !dropin_local::io::safe_dir(saves))return fail();
            const auto file=saves/(slot+".scop");checkpoint_file::Header h{};std::memcpy(h.data(),header,sizeof(h));
            if(!dropin_local::io::ordinary(file,false)||std::filesystem::hard_link_count(file)!=1||!checkpoint_file::verify(file,h,compressed,count))return fail();
            image_=party_disk::capture(header,compressed,count);if(!image_)return fail();file_=file;phase_=Phase::written;return true;
        }catch(...){return fail();}
    }
    // Must run before restoring the source story CSE. A stock callback that
    // changed task phase, graph, owner, roster or result invalidates the proof.
    std::optional<Proof> finish(bool ok,const Live& live)noexcept{
        if(!thread()||phase_==Phase::done||phase_==Phase::failed)return {};
        try{
            if(!ok||phase_!=Phase::written||!same_live(live)||!source_||!image_||!disk_still_exact()){fail();return {};}
            auto proof=Proof{target_scope(),route_.source.party,route_.source.generation,route_.actor_target,route_.changer,route_.nonce,route_.transaction,
                slot_name(route_),route_.source.campaign,std::move(image_),source_->world_sample};
            phase_=Phase::done;source_.reset();file_.clear();return proof;
        }catch(...){fail();return {};}
    }
};
}
