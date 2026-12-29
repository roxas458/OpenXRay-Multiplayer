#pragma once
#include "pending_inventory_activation.hpp"
#include "personal_checkpoint_native.hpp"
#include "dropin_lineage.hpp"
#include "checkpoint_file.hpp"
#include "oxrmp/checkpoint_digest.hpp"
#include "stock_save_request.hpp"
#include <cstring>
#include <string_view>
namespace oxrmp::pending_inventory {
// Only the trusted native load callbacks feed these facts. Header and digest
// identify the exact stock bytes; the proof is not exposed as a network token.
// Read identity is tied to actual CLevel birth and the completed stock
// ALife load serial, never to the replaceable Endpoint generation or a
// borrowed old CActor pointer. The first loader may start at serial zero.
struct ReaderWorld {
    std::uint64_t scene{},load{};
    bool operator==(const ReaderWorld& b)const noexcept{return scene==b.scene&&load==b.load;}
};
// Only enrolled, already-read party worlds cross an in-process level change.
// The endpoint may be replaced; the stock load serial is process-wide. The
// genuine next map needs a new CLevel birth and exactly one completed read.
constexpr bool follows_group_departure(ReaderWorld before,ReaderWorld after) noexcept{
    return before.scene&&before.scene!=UINT64_MAX&&after.scene==before.scene+1&&
        before.load&&before.load!=UINT64_MAX&&after.load==before.load+1&&after.load!=UINT64_MAX;
}
// A voted restore may stay in its actual CLevel (QuickLoad) or retire
// that scene for one new CLevel (stock M_LOAD_GAME reconnect). Neither
// route can be resumed on a later reader of coincidentally identical bytes.
constexpr bool follows_stock_restore(ReaderWorld before,ReaderWorld after,bool crosses) noexcept{
    return crosses?follows_group_departure(before,after):
        before.scene&&after.scene==before.scene&&before.load&&
        before.load!=UINT64_MAX&&after.load==before.load+1&&after.load!=UINT64_MAX;
}
struct LoadedCheckpoint {personal::CheckpointKey key;personal::Guid campaign{};party_profile::World world{};std::uint16_t actor=UINT16_MAX;ReaderWorld reader{};checkpoint_digest::Digest stock_image{};};
class LoadedWitness final{
    struct Pending{std::string slot;std::uint64_t receipt{},size{};ReaderWorld before;checkpoint_digest::Digest stock_image{};};
    std::optional<Pending> pending_;std::optional<LoadedCheckpoint> complete_;
public:
    void clear()noexcept{pending_.reset();complete_.reset();}
    bool begin(const char* slot,const void* bytes,std::size_t n,ReaderWorld before)noexcept{
        clear();
        try{
            if(!slot||!bytes||!checkpoint_size::valid_image(n)||!before.scene||before.load==UINT64_MAX)return false;
            const std::string_view name(slot);if(name.empty()||name.size()>stock_save_request::max_basename)return false;
            checkpoint_file::Header h{};std::memcpy(h.data(),bytes,sizeof(h));
            if(h[0]!=UINT32_MAX||h[1]!=7||!h[2]||h[2]>512u*1024u*1024u)return false;
            const auto receipt=checkpoint_file::fingerprint(bytes,n);if(!receipt)return false;
            const auto stock=checkpoint_digest::sha256(bytes,n);if(!checkpoint_digest::valid(stock))return false;
            pending_=Pending{std::string(name),receipt,n,before,stock};return true;
        }catch(...){clear();return false;}
    }
    bool finish(const char* slot,const dropin_lineage::State& lineage,const party_profile::World& world,
                std::uint64_t level,std::uint16_t actor,ReaderWorld after)noexcept{
        auto pending=std::move(pending_);clear();
        if(!pending||!slot||pending->slot!=slot||lineage.kind!=dropin_lineage::Kind::marked||lineage.id==personal::Guid{}||
           !world.valid()||!level||actor==UINT16_MAX||!after.load||after.load==UINT64_MAX||
           pending->before.scene!=after.scene||after.load!=pending->before.load+1)return false;
        complete_=LoadedCheckpoint{{level,pending->receipt,pending->size},lineage.id,world,actor,after,pending->stock_image};return true;
    }
    std::optional<LoadedCheckpoint> current(const dropin_lineage::State& lineage,const party_profile::World& world,
                                             std::uint64_t level,std::uint16_t actor,ReaderWorld live)const noexcept{
        if(!complete_||lineage.kind!=dropin_lineage::Kind::marked||lineage.id!=complete_->campaign||!(world==complete_->world)||
           level!=complete_->key.level||actor!=complete_->actor||!(complete_->reader==live))return {};
        return complete_;
    }
};
struct StartupSource {Profile profile;personal::Guid campaign;personal::CheckpointKey key;personal::Binding binding;std::filesystem::path root;Roster party{};};
// A known returning session MUST have an exact group. If an exact source was
// found but its group is missing or wrong, never try an earlier loaded source
// instead. Only an explicit first launch with entirely absent private storage
// can publish a native save before the first private member is enrolled.
inline personal_checkpoint_native::Capture capture_startup(Approval mode,bool pristine,const std::optional<StartupSource>& source,
    const std::optional<personal::Binding>& known,bool managed=false){
    using namespace personal_checkpoint_native;
    if(mode==Approval::off)return {CaptureState::unused,{},{},{}};
    if(source){
        if(known&&!same(*known,source->binding))return {CaptureState::blocked,{},{},{}};
        personal::Store store(source->root);
        auto group=store.load_checkpoint(source->profile,source->campaign,source->key);
        const auto party=source->party.empty()?Roster{source->binding}:source->party;
        if(exact_group(group,party,managed)&&select_member(group.members,source->binding))return {CaptureState::captured,source->profile,source->campaign,std::move(group.members)};
        // Missing group only safe BEFORE any private profile storage exists.
        if(group.status!=personal::Status::missing)return {CaptureState::blocked,{},{},{}};
    }
    if(mode==Approval::first&&pristine&&!known)return {CaptureState::unused,{},{},{}};
    return {CaptureState::blocked,{},{},{}};
}
}
