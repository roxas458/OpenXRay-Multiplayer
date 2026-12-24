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
    void clear()noexcept{source_.reset();target_.reset();departed_=retired_=false;}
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
    void invalidate()noexcept{if(owner())burn();}
};
}
