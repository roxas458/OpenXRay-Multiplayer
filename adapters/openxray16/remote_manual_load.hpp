#pragma once
#include "menu_host_loaded_group.hpp"
#include "managed_rejoin_timing.hpp"
#include <thread>

namespace oxrmp::remote_manual_load {
// This object is created only from the host's *local stock save selector*.
// A guest receives only the exact existing baseline value, never a basename,
// filesystem path, save bytes, console command, or actual load capability.
class Target final {
    dropin_local::Manifest package_;
    std::filesystem::path transfer_,stock_;
    std::string slot_;
    party_disk::Pinned image_;
    std::vector<personal::Guid> approved_;
    pending_inventory::Members group_;
    Target(dropin_local::Manifest m,std::filesystem::path transfer,std::filesystem::path stock,std::string slot,
        party_disk::Pinned image,std::vector<personal::Guid> approved,pending_inventory::Members group):
        package_(std::move(m)),transfer_(std::move(transfer)),stock_(std::move(stock)),slot_(std::move(slot)),
        image_(std::move(image)),approved_(std::move(approved)),group_(std::move(group)){}
public:
    static std::optional<Target> select(const dropin_local::Manifest& live,const std::filesystem::path& transfer,
        const std::filesystem::path& stock_root,const std::filesystem::path& selected,std::string slot)noexcept{
        try{
            if(!dropin_local::valid(live)||!dropin_local::io::separate(transfer,stock_root)||selected.parent_path()!=stock_root||
               slot.empty()||slot.size()>95||slot.find_first_of("/\\:\r\n")!=std::string::npos||
               !dropin_local::detail::single_cache_file(selected)||dropin_local::marker(transfer)!=live.campaign)return {};
            const auto stock=dropin_local::io::read(selected,checkpoint_size::compressed_max+checkpoint_size::header_bytes);
            if(!stock||!checkpoint_size::valid_image(stock->size()))return {};
            const auto receipt=checkpoint_file::fingerprint(stock->data(),stock->size());if(!receipt)return {};
            // Locate only exact immutable already published shared saves in
            // our bounded local transfer store. Same-level only for this
            // first manual restore lane; do not guess a cross-map target.
            std::optional<dropin_local::Manifest> exact;party_disk::Pinned image;
            {
                dropin_local::io::CacheUseLock lock(transfer,false);if(!lock)return {};
                unsigned visited{};
                for(const auto& item:std::filesystem::directory_iterator(transfer)){
                    if(++visited>dropin_local::max_exports*4+16)return {};
                    if(item.path().extension()!=".baseline"||!dropin_local::owned_stem(item.path().stem().string())||
                       !dropin_local::detail::single_cache_file(item.path()))continue;
                    const auto label=dropin_local::io::read(item.path(),dropin_local::format::max_bytes);
                    const auto m=label?dropin_local::format::decode(*label):std::nullopt;
                    if(!m||m->campaign!=live.campaign||!(m->world==live.world)||m->target.adapter!=live.target.adapter||
                       m->target.manifest!=live.target.manifest||m->base.level!=live.base.level||m->base.receipt!=receipt||m->base.byte_count!=stock->size())continue;
                    const auto candidate=dropin_local::detail::load_image_unlocked(transfer,*m);
                    if(!candidate||candidate->bytes!=*stock)continue;
                    // Multiple byte-identical verified editions are still one
                    // exact stock image; expose the newest recorded identity.
                    if(!exact||bootstrap::newer(m->base,exact->base)){exact=*m;image=candidate;}
                }
            }
            if(!exact||!image)return {};
            const auto approved=remote_member_auth::members(remote_member_auth::Role::host,exact->target,exact->campaign,true);
            if(!approved)return {};
            const personal::CheckpointKey key{exact->base.level,exact->base.receipt,exact->base.byte_count};
            const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(exact->target,exact->campaign,key,*approved);
            pending_inventory::Roster roster;for(const auto& row:group.members)roster.push_back(row.key);
            if(!pending_inventory::exact_group(group,roster,true))return {};
            Target out(*exact,transfer,selected,std::move(slot),std::move(image),*approved,group.members);
            return out.current(true)?std::optional<Target>(std::move(out)):std::nullopt;
        }catch(...){return {};}
    }
    const dropin_local::Manifest& package()const noexcept{return package_;}
    const std::filesystem::path& transfer()const noexcept{return transfer_;}
    const std::string& slot()const noexcept{return slot_;}
    const party_disk::Pinned& image()const noexcept{return image_;}
    personal::CheckpointKey key()const noexcept{return {package_.base.level,package_.base.receipt,package_.base.byte_count};}
    bool current(bool disk=false)const noexcept{
        try{
            if(dropin_local::marker(transfer_)!=package_.campaign||!image_||image_->receipt!=package_.base.receipt||
               image_->bytes.size()!=package_.base.byte_count||!dropin_local::seeded(transfer_)||
               (disk&&(!dropin_local::detail::single_cache_file(stock_)||!dropin_local::io::equal_bytes(stock_,image_->bytes))))return false;
            const auto approved=remote_member_auth::members(remote_member_auth::Role::host,package_.target,package_.campaign,true);
            // The old listener may revoke its never-exported unused invite
            // slots during the actual load. This cannot remove an enrolled
            // profile or add a new credential to the selected historical group.
            if(!approved||!std::includes(approved_.begin(),approved_.end(),approved->begin(),approved->end()))return false;
            const auto saved=personal::Store(transfer_.parent_path()).load_closed_checkpoint(package_.target,package_.campaign,key(),*approved);
            return saved.status==personal::Status::restored&&pending_inventory::same_members(saved.members,group_);
        }catch(...){return false;}
    }
    bool matches(const pending_inventory::LoadedCheckpoint& actual)const noexcept{
        return actual.actor==0&&actual.campaign==package_.campaign&&actual.world==package_.world&&resident_inventory::same_checkpoint(actual.key,key())&&current();
    }
};
// One native owner transaction: selecting and voting do not take down a
// role, freeze a bag, or execute a loader. A one-use exact final vote queues
// the existing stock QuickLoad. The actual loader and new actor readback
// then independently prove the selected immutable personal group.
class Run final {
public:enum class Phase{voting,queued,authorized,reader,loaded,writer,entered,failed};
private:
    Phase phase_=Phase::voting;
    const std::thread::id thread_=std::this_thread::get_id();
    Target target_;
    lifetime::Owner pin_life_; // independent actual selected local immutable byte/group custody
    dropin_local::Manifest source_;
    save_world_witness::Scope owner_;
    pending_inventory::ReaderWorld read_before_;
    std::uint64_t ticket_,deadline_;
    std::string writer_;
    bool on_thread()const noexcept{return thread_==std::this_thread::get_id()&&pin_life_.mark().alive();}
public:
    Run(Target target,dropin_local::Manifest source,save_world_witness::Scope owner,pending_inventory::ReaderWorld before,std::uint64_t ticket,std::uint64_t now):
      target_(std::move(target)),source_(std::move(source)),owner_(std::move(owner)),read_before_(before),ticket_(ticket),deadline_(now+30000){}
    const Target& target()const noexcept{return target_;}
    lifetime::Mark pin()const noexcept{return pin_life_.mark();}
    const dropin_local::Manifest& source()const noexcept{return source_;}
    std::uint64_t ticket()const noexcept{return ticket_;}
    Phase phase()const noexcept{return phase_;}
    bool voting()const noexcept{return phase_==Phase::voting;}
    bool pinned()const noexcept{return phase_==Phase::authorized||phase_==Phase::reader;}
    bool expired(std::uint64_t now)const noexcept{return !on_thread()||now>=deadline_;}
    bool same_source(const dropin_local::Manifest& source,const save_world_witness::Scope& owner,pending_inventory::ReaderWorld actual)const noexcept{
        return on_thread()&&dropin_local::same(source_,source)&&owner==owner_&&actual==read_before_;
    }
    bool queue(std::uint64_t now){if(!voting()||expired(now)||!target_.current(true))return false;phase_=Phase::queued;deadline_=now+5000;return true;}
    bool authorize(const char* slot,std::uint64_t ticket,std::uint64_t now){
        if(phase_!=Phase::queued||expired(now)||!slot||slot!=target_.slot()||ticket!=ticket_||!target_.current(true))return false;
        phase_=Phase::authorized;deadline_=now+managed_rejoin_timing::native_load_ms;return true;
    }
    party_disk::Pinned loading(const char* slot)const noexcept{return pinned()&&on_thread()&&slot&&slot==target_.slot()?target_.image():party_disk::Pinned{};}
    bool input(const char* slot,const void* bytes,std::size_t n,bool pin)noexcept{
        const auto image=loading(slot);
        if(phase_!=Phase::authorized||!pin||!image||!bytes||image->bytes.size()!=n||std::memcmp(bytes,image->bytes.data(),n)!=0)return false;
        phase_=Phase::reader;return true;
    }
    bool read_complete(const char* slot,const party_disk::Pinned& image,const pending_inventory::LoadedCheckpoint& loaded,std::uint64_t now){
        if(phase_!=Phase::reader||!slot||slot!=target_.slot()||image!=target_.image()||!target_.matches(loaded)||
           loaded.reader.scene!=read_before_.scene||loaded.reader.load<=read_before_.load)return false;
        phase_=Phase::loaded;deadline_=now+managed_rejoin_timing::host_export_ms;return true;
    }
    std::optional<std::string> prepare_writer(const pending_inventory::LoadedCheckpoint& loaded,std::uint32_t generation,std::uint64_t now){
        if(phase_!=Phase::loaded||expired(now)||!generation||!target_.matches(loaded))return {};
        writer_="oxrmp_cp_154_"+std::to_string(owner_.epoch)+"_"+std::to_string(generation)+"_"+std::to_string(target_.key().receipt);
        if(!checkpoint_file::valid_slot(writer_))return {};
        phase_=Phase::writer;return writer_;
    }
    bool enter_writer(const char* slot,const pending_inventory::LoadedCheckpoint& loaded,std::uint64_t now){
        if(phase_!=Phase::writer||expired(now)||!slot||slot!=writer_||!target_.matches(loaded))return false;
        phase_=Phase::entered;return true;
    }
    void fail()noexcept{phase_=Phase::failed;pin_life_.retire();}
};
}
