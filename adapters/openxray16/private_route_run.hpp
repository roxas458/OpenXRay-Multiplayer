#pragma once
#include "personal_route_carry.hpp"
#include "native_arrival_writer.hpp"
#include <memory>
#include <thread>
namespace oxrmp::private_route_run {
namespace route=personal_route_carry;
namespace native_write=native_arrival_writer;
using CaptureState=personal_checkpoint_native::CaptureState;
struct Source {
    route::Capture capture;
    std::optional<route::Owner> owner;
    personal::CheckpointKey baseline;
    std::filesystem::path root;
};
inline bool same_capture(const route::Capture& a,const route::Capture& b){
    if(a.state!=b.state||!route::same_profile(a.profile,b.profile)||a.campaign!=b.campaign||a.members.size()!=b.members.size()||a.members.size()>7)return false;
    std::array<bool,7> matched{};
    for(const auto& row:a.members){
        bool found=false;for(std::size_t n=0;n<b.members.size();++n)if(!matched[n]&&route::member_equal(row,b.members[n])){matched[n]=true;found=true;break;}
        if(!found)return false;
    }
    return true;
}
inline bool same_source(const Source& a,const Source& b){return a.owner&&b.owner&&route::same_owner(*a.owner,*b.owner)&&route::same_key(a.baseline,b.baseline)&&a.root==b.root&&same_capture(a.capture,b.capture);}
inline bool matches(const route::Route& r,const native_write::Proof& p){
    const save_world_witness::Scope old{r.source.world,r.source.session,campaign_level_id(r.source.profile.adapter),r.source.actor,{1}};
    auto target=old;target.level=campaign_level_id(r.target.profile.adapter);
    if(!(p.source_scope==old)||!(p.scope==target)||p.source_generation!=r.source.generation||p.campaign!=r.source.campaign||
       p.nonce!=r.nonce||p.changer!=r.changer||p.transaction!=r.transaction||p.slot!=route::slot_name(r)||
       p.target.actor!=r.source.actor||!p.target.section||p.target.graph!=r.target.graph||p.target.node!=r.target.node||
       p.target.position!=r.target.position||p.target.angle!=r.target.angle||!p.image||!p.world||!(p.world->party==target)||
       !p.world->object_digest||!p.world->journal.digest||!p.world->journal.bytes)return false;
    unsigned actors=0;for(const auto& row:p.world->objects)if(row.id==p.target.actor){if(row.parent!=UINT16_MAX||row.section!=p.target.section)return false;++actors;}
    return actors==1;
}
// Native net_Stop and ~CLevel both retire the SAME source. Track birth as
// well as opaque address; a new CLevel may reuse that address. Routine
// not-ready frames are not actual retirement of the destination scene.
class SceneLife final{
    struct Mark{const void* address{};std::uint64_t birth{};};
    static bool equal(Mark a,Mark b){return a.address==b.address&&a.birth==b.birth;}
    Mark current_{};
    std::uint64_t next_{};
    std::optional<Mark> source_,target_;
    bool departed_=false,retired_=false;
public:
    bool birth(const void* scene)noexcept{
        if(!scene||next_==UINT64_MAX)return false;
        current_={scene,++next_};
        if(!source_)return true;
        if(!departed_||!retired_||target_)return false;
        target_=current_;return true;
    }
    bool capture_source(const void* scene)noexcept{
        if(source_||!scene||current_.address!=scene||!current_.birth)return false;
        source_=current_;return true;
    }
    bool departed(const void* scene)noexcept{
        if(!source_||departed_||!equal(*source_,current_)||scene!=current_.address)return false;
        departed_=true;return true;
    }
    bool teardown(const void* scene,bool retiring)noexcept{
        if(!source_)return true;
        if(!departed_||!scene)return false;
        if(scene==source_->address&&(equal(current_,*source_)||(retired_&&current_.address!=source_->address))){
            if(retiring)retired_=true;
            return true;
        }
        // Actual native destruction of a different (even pointer-reused)
        // destination invalidates this one-shot. A startup frame is not it.
        return !retiring&&destination(scene);
    }
    bool destination(const void* scene)const noexcept{
        return scene&&departed_&&retired_&&target_&&equal(current_,*target_)&&scene==current_.address;
    }
    // Current native CLevel birth identity only; no borrowed scene pointer
    // is carried into a different manual-load transaction.
    std::uint64_t serial(const void* scene)const noexcept{return scene&&current_.address==scene?current_.birth:0;}
    void clear()noexcept{source_.reset();target_.reset();departed_=retired_=false;}
};
// A post-arrival writer may be opened only by the already consumed Run that
// validated the actual loaded stock image and frozen independent group. Both
// the capture and the actual generated exclusive writer enter exactly once.
class ArrivalExport final {
    friend class Run;
    route::Owner owner_;
    personal::CheckpointKey loaded_;
    route::Capture capture_;
    std::filesystem::path root_;
    std::string slot_;
    std::thread::id thread_=std::this_thread::get_id();
    bool captured_{},attempted_{},entered_{};
    ArrivalExport(route::Owner owner,personal::CheckpointKey key,route::Capture capture,std::filesystem::path root,std::string slot)
        :owner_(std::move(owner)),loaded_(key),capture_(std::move(capture)),root_(std::move(root)),slot_(std::move(slot)){}
public:
    ArrivalExport(ArrivalExport&&)=default;ArrivalExport& operator=(ArrivalExport&&)=default;
    ArrivalExport(const ArrivalExport&)=delete;ArrivalExport& operator=(const ArrivalExport&)=delete;
    const std::string& slot()const noexcept{return slot_;}
    bool current(const route::Owner& live,personal::CheckpointKey key)const noexcept{
        try{
            if(thread_!=std::this_thread::get_id()||!route::same_owner(owner_,live)||!route::same_key(loaded_,key)||!route::owner_valid(live))return false;
            const personal::Store store(root_);const auto group=store.load_checkpoint(live.profile,live.campaign,key);
            return group.status==personal::Status::restored&&route::exact_members(group.members,capture_.members);
        }catch(...){return false;}
    }
    std::optional<route::Capture> take(const route::Owner& live,personal::CheckpointKey key)noexcept{
        try{if(captured_||attempted_||!current(live,key))return {};captured_=true;return capture_;}catch(...){return {};}
    }
    bool enter(const char* slot,const route::Owner& live,personal::CheckpointKey key)noexcept{
        if(thread_!=std::this_thread::get_id()||!captured_||attempted_||!slot||slot_!=slot)return false;
        attempted_=true;return entered_=current(live,key);
    }
    bool entered()const noexcept{return entered_;}
};
// Coordinator owns only immutable data and the exact native Gate ticket, not
// the existing private CSE Book. The caller separately freezes/thaws/retires
// that Book only against verified owner state. This contract does not grant
// Ready, load a slot, or publish a shared baseline.
class Run final{
public:
    enum class Phase{empty,prepared,sealed,departing,read,loaded,finished,failed};
    using Witness=std::function<bool(const Source&)>;
private:
    const std::thread::id thread_=std::this_thread::get_id();
    Phase phase_=Phase::empty;
    std::optional<Source> source_;
    std::optional<route::Route> route_;
    std::unique_ptr<route::Gate> gate_;
    std::optional<route::Gate::Ticket> ticket_;
    personal::CheckpointKey arrival_{};
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    bool allowed(Phase p)const{return owner()&&phase_==p&&source_&&route_&&gate_&&ticket_;}
    void burn(){if(gate_)gate_->invalidate();ticket_.reset();gate_.reset();route_.reset();source_.reset();arrival_={};phase_=Phase::failed;}
public:
    bool owner_thread()const noexcept{return owner();}
    Phase phase()const noexcept{return owner()?phase_:Phase::failed;}
    const Source* source()const noexcept{return owner()&&source_?&*source_:nullptr;}
    const route::Route* description()const noexcept{return owner()&&route_?&*route_:nullptr;}
    personal::CheckpointKey arrival_key()const noexcept{return owner()?arrival_:personal::CheckpointKey{};}
    Run()=default;Run(const Run&)=delete;Run& operator=(const Run&)=delete;
    bool prepare(Source source,const route::Target& target,std::uint64_t nonce,std::uint64_t changer,std::uint32_t tx,
        const std::filesystem::path& stock_saves,const Witness& frozen_current)noexcept{
        if(!owner()||phase_!=Phase::empty||source.capture.state!=CaptureState::captured||!source.owner||!frozen_current)return false;
        try{
            route::Route r{*source.owner,source.baseline,target,nonce,changer,tx};
            auto gate=std::make_unique<route::Gate>(source.root,stock_saves);
            auto ticket=gate->prepare(r,source.capture,[&](const auto&,const auto& rows){return same_capture(source.capture,rows)&&frozen_current(source);});
            if(!ticket)return false;
            source_=std::move(source);route_=std::move(r);gate_=std::move(gate);ticket_=std::move(ticket);phase_=Phase::prepared;return true;
        }catch(...){burn();return false;}
    }
    bool cancel_before_writer(const Witness& unchanged)noexcept{
        if(!allowed(Phase::prepared)||!unchanged)return false;
        try{if(gate_->cancel_before_writer(*ticket_,[&](const auto&,const auto& rows){return same_capture(source_->capture,rows)&&unchanged(*source_);})){
            burn();return true;
        }}catch(...){}burn();return false;
    }
    // Proof must have just returned from the actual successful stock writer,
    // before native story actor restoration. It cannot itself thaw custody.
    bool seal(const native_write::Proof& proof,const Witness& still_frozen)noexcept{
        if(!allowed(Phase::prepared))return false;
        try{
            if(!still_frozen||!matches(*route_,proof)){burn();return false;}
            route::Arrival arrival{*route_,proof.slot,proof.image};
            if(!gate_->seal_arrival(*ticket_,arrival,[&](const auto& r,const auto&){return matches(r,proof)&&still_frozen(*source_);})){
                burn();return false;
            }
            arrival_={proof.scope.level,proof.image->receipt,proof.image->bytes.size()};phase_=Phase::sealed;return true;
        }catch(...){burn();return false;}
    }
    bool departed(bool stock_ok)noexcept{
        if(!owner())return false;
        if(!stock_ok||!allowed(Phase::sealed)){burn();return false;}phase_=Phase::departing;return true;
    }
    bool expected_slot(const char* slot)const noexcept{
        try{return owner()&&slot&&route_&&std::string_view(slot)==route::slot_name(*route_);}catch(...){return false;}
    }
    // Only the unconsumed exact private arrival is a required pinned
    // reader. After the genuine native stock loaded+group receipt, this Run
    // is waiting for its optional next writer, not for another input.
    // A foreign loader thread still cannot borrow our ordinary fallback.
    bool requires_reader(const char* slot)const noexcept{
        return !owner()||(phase_!=Phase::loaded&&expected_slot(slot));
    }
    bool completed_reader()const noexcept{return allowed(Phase::loaded);}
    party_disk::Pinned pin_input(const char* slot)noexcept{
        try{
            if(!allowed(Phase::departing)||!expected_slot(slot))return {};
            return gate_->pin_input(*ticket_,slot);
        }catch(...){return {};}
    }
    bool load_input(const char* slot,const void* bytes,std::size_t n)noexcept{
        if(!owner())return false;
        if(!allowed(Phase::departing)||!slot){burn();return false;}
        try{if(gate_->load_input(*ticket_,slot,bytes,n)){phase_=Phase::read;return true;}}catch(...){}
        burn();return false;
    }
    bool loaded(const route::Loaded& facts,const route::LoadedWitness& witness)noexcept{
        if(!owner())return false;
        if(!allowed(Phase::read)){burn();return false;}
        if(!gate_->stock_loaded(*ticket_,facts,witness)){burn();return false;}phase_=Phase::loaded;return true;
    }
    std::optional<route::Capture> writer(const route::Owner& fresh,personal::CheckpointKey loaded_key,const route::SceneWitness& witness)noexcept{
        if(!owner())return {};
        if(!allowed(Phase::loaded)||!route::same_key(loaded_key,arrival_)){burn();return {};}
        auto capture=gate_->capture_for_writer(*ticket_,fresh,witness);
        if(!capture){burn();return {};}
        // data ONLY for the actual newer native writer's existing checkpoint Gate.
        burn();phase_=Phase::finished;return capture;
    }
    std::optional<ArrivalExport> follow_writer(const route::Owner& fresh,personal::CheckpointKey loaded_key,
        std::uint32_t generation,const route::SceneWitness& witness)noexcept{
        if(!allowed(Phase::loaded)||!generation||!route::same_key(loaded_key,arrival_))return {};
        try{
            // Same reserved exclusive writer namespace as same-Level
            // recovery. The host's new native session and writer sequence
            // are included; do not overwrite an existing player save.
            const auto slot="oxrmp_cp_153_"+std::to_string(fresh.session)+"_"+std::to_string(generation)+"_"+std::to_string(loaded_key.receipt);
            if(!checkpoint_file::valid_slot(slot))return {};
            const auto root=source_->root;
            auto capture=writer(fresh,loaded_key,witness);if(!capture)return {};
            return ArrivalExport(fresh,loaded_key,std::move(*capture),root,slot);
        }catch(...){burn();return {};}
    }
    void invalidate()noexcept{if(owner())burn();}
};
}
