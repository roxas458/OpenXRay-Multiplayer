#pragma once
#include "menu_host_loaded_group.hpp"
#include "managed_rejoin_timing.hpp"
#include "stock_save_request.hpp"
#include "remote_common_archive.hpp"
#include "oxrmp/remote_native_load_vote.hpp"
#include <thread>

namespace oxrmp::remote_manual_load {
// This object is created only from the host's *local stock save selector*.
// A guest receives only the exact existing baseline value, never a basename,
// filesystem path, save bytes, console command, or actual load capability.
inline bool local_slot_ok(std::string_view slot){
    // Ordinary stock names accepted by the verified save path also fit
    // its original load string256. The generated recovery slot validator
    // keeps its separate narrower 95-byte canonical namespace.
    return stock_save_request::valid_slot(slot)||(slot.size()<=95&&checkpoint_file::valid_slot(std::string(slot)));
}
// Local byte evidence only. This is not a Target and cannot authorize
// a vote, install an image or admit a player: the actual complete approved
// personal group and native writer/reader must still be verified.
struct SelectedImage{
    dropin_local::Manifest package;
    party_disk::Pinned image;
    checkpoint_digest::Digest digest;
    std::optional<remote_common_archive::Receipt> archive;
};
inline std::optional<SelectedImage> select_saved_image(const dropin_local::Manifest& live,
    const std::filesystem::path& transfer,dropin_local::Bytes stock)noexcept{
    try{
        if(!dropin_local::valid(live)||!remote_native_load_vote::campaign_target(live.target,live.base)||
           dropin_local::marker(transfer)!=live.campaign||!checkpoint_size::valid_image(stock.size()))return {};
        const auto receipt=checkpoint_file::fingerprint(stock.data(),stock.size());if(!receipt)return {};
        auto lookup=remote_common_archive::inspect_selected(transfer,live,stock);
        // A present but malformed/interrupted/foreign receipt is never legacy.
        if(!lookup.absent&&!lookup.receipt)return {};
        if(lookup.receipt){
            if(!remote_native_load_vote::campaign_target(live.target,lookup.receipt->package.base))return {};
            // This verified actual writer receipt is independent of disposable
            // export pairs. Do not first lock or enumerate that cache: stale
            // metadata, a concurrent reclaimer or preserved abandoned stages
            // cannot defeat an otherwise exact archived common save.
            auto pinned=std::make_shared<party_disk::Image>();pinned->receipt=receipt;pinned->bytes=std::move(stock);
            return SelectedImage{lookup.receipt->package,std::move(pinned),lookup.image,std::move(lookup.receipt)};
        }
        // True legacy absence only. Require an exact immutable export pair
        // from the bounded transfer cache for an older unarchived stock save.
        std::optional<dropin_local::Manifest> exact;party_disk::Pinned image;
        {
            dropin_local::io::CacheUseLock lock(transfer,false);if(!lock)return {};
            unsigned visited{},labels{};
            for(const auto& item:std::filesystem::directory_iterator(transfer)){
                // A valid transfer root can contain bounded abandoned
                // write stages as well as export pairs and retirement
                // markers. Use the same entry budget as the publisher.
                if(++visited>dropin_local::max_cache_entries)return {};
                if(item.path().extension()!=".baseline"||!dropin_local::owned_stem(item.path().stem().string())||
                   !dropin_local::detail::single_cache_file(item.path()))continue;
                if(++labels>dropin_local::max_exports)return {};
                const auto label=dropin_local::io::read(item.path(),dropin_local::format::max_bytes);
                const auto m=label?dropin_local::format::decode(*label):std::nullopt;
                if(!m||m->campaign!=live.campaign||!(m->world==live.world)||m->target.game!=live.target.game||
                   m->target.protocol!=live.target.protocol||m->target.manifest!=live.target.manifest||
                   !remote_native_load_vote::campaign_target(live.target,m->base)||m->base.receipt!=receipt||m->base.byte_count!=stock.size())continue;
                const auto candidate=dropin_local::detail::load_image_unlocked(transfer,*m);
                if(!candidate||candidate->bytes!=stock)continue;
                // Multiple byte-identical verified editions are still one
                // exact stock image; expose the newest recorded identity.
                if(!exact||bootstrap::newer(m->base,exact->base)){exact=*m;image=candidate;}
            }
        }
        if(!exact||!image)return {};
        return SelectedImage{std::move(*exact),std::move(image),lookup.image,{}};
    }catch(...){return {};}
}
class Target final {
    dropin_local::Manifest package_;
    std::filesystem::path transfer_,stock_;
    std::string slot_;
    party_disk::Pinned image_;
    std::vector<personal::Guid> approved_;
    pending_inventory::Members group_;
    checkpoint_digest::Digest selected_digest_;
    std::optional<remote_common_archive::Receipt> archive_receipt_;
    Target(dropin_local::Manifest m,std::filesystem::path transfer,std::filesystem::path stock,std::string slot,
        party_disk::Pinned image,std::vector<personal::Guid> approved,pending_inventory::Members group,
        checkpoint_digest::Digest digest,std::optional<remote_common_archive::Receipt> archive):
        package_(std::move(m)),transfer_(std::move(transfer)),stock_(std::move(stock)),slot_(std::move(slot)),
        image_(std::move(image)),approved_(std::move(approved)),group_(std::move(group)),
        selected_digest_(digest),archive_receipt_(std::move(archive)){}
public:
    static std::optional<Target> select(const dropin_local::Manifest& live,const std::filesystem::path& transfer,
        const std::filesystem::path& stock_root,const std::filesystem::path& selected,std::string slot)noexcept{
        try{
            if(!dropin_local::valid(live)||!remote_native_load_vote::campaign_target(live.target,live.base)||!dropin_local::io::separate(transfer,stock_root)||selected.parent_path()!=stock_root||
               !local_slot_ok(slot)||
               !dropin_local::detail::single_cache_file(selected)||dropin_local::marker(transfer)!=live.campaign)return {};
            auto stock=dropin_local::io::read(selected,checkpoint_size::compressed_max+checkpoint_size::header_bytes);
            if(!stock||!checkpoint_size::valid_image(stock->size()))return {};
            auto chosen=select_saved_image(live,transfer,std::move(*stock));if(!chosen)return {};
            const auto& exact=chosen->package;
            const auto approved=remote_member_auth::members(remote_member_auth::Role::host,exact.target,exact.campaign,true);
            if(!approved)return {};
            const personal::CheckpointKey key{exact.base.level,exact.base.receipt,exact.base.byte_count};
            const auto group=personal::Store(transfer.parent_path()).load_closed_checkpoint(exact.target,exact.campaign,key,*approved);
            pending_inventory::Roster roster;for(const auto& row:group.members)roster.push_back(row.key);
            if(!pending_inventory::exact_group(group,roster,true)||(chosen->archive&&!remote_common_archive::matches_group(*chosen->archive,group.members)))return {};
            Target out(exact,transfer,selected,std::move(slot),std::move(chosen->image),*approved,group.members,
                chosen->digest,std::move(chosen->archive));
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
            if(saved.status!=personal::Status::restored||!pending_inventory::same_members(saved.members,group_))return false;
            const auto lookup=remote_common_archive::inspect_digest(transfer_,selected_digest_);
            if(!lookup.receipt)return lookup.absent&&!archive_receipt_;
            return remote_common_archive::same_group_key(lookup.receipt->package,package_)&&
                remote_common_archive::matches_group(*lookup.receipt,saved.members)&&
                (!archive_receipt_||remote_common_archive::same_image(*archive_receipt_,*lookup.receipt));
        }catch(...){return false;}
    }
    bool matches(const pending_inventory::LoadedCheckpoint& actual)const noexcept{
        return actual.actor==0&&actual.campaign==package_.campaign&&actual.world==package_.world&&
            actual.stock_image==selected_digest_&&resident_inventory::same_checkpoint(actual.key,key())&&current();
    }
};
// One native owner transaction: selecting and voting do not take down a
// role, freeze a bag, or execute a loader. A one-use exact final vote queues
// the existing stock QuickLoad or the local stock M_LOAD_GAME reconnect.
// The actual loader and new actor readback
// then independently prove the selected immutable personal group.
class Run final {
public:enum class Phase{voting,queued,authorized,dispatching,accepted,dispatched,departing,retired,destination,reader,returning,loaded,writer,entered,failed};
private:
    Phase phase_=Phase::voting;
    const std::thread::id thread_=std::this_thread::get_id();
    Target target_;
    lifetime::Owner pin_life_; // independent actual selected local immutable byte/group custody
    dropin_local::Manifest source_;
    save_world_witness::Scope owner_;
    pending_inventory::ReaderWorld read_before_;
    std::uint64_t ticket_,deadline_;
    std::string writer_,server_before_,server_target_;
    std::uint64_t new_scene_{};
    const bool sole_host_; // explicit sole active host, never a transport vote
    bool transition_sealed_{},stock_sent_{},response_seen_{};
    pending_inventory::ReaderWorld read_complete_{};
    bool on_thread()const noexcept{return thread_==std::this_thread::get_id()&&pin_life_.mark().alive();}
public:
    Run(Target target,dropin_local::Manifest source,save_world_witness::Scope owner,pending_inventory::ReaderWorld before,std::uint64_t ticket,std::uint64_t now,bool sole_host):
      target_(std::move(target)),source_(std::move(source)),owner_(std::move(owner)),read_before_(before),ticket_(ticket),deadline_(now+30000),sole_host_(sole_host){}
    const Target& target()const noexcept{return target_;}
    lifetime::Mark pin()const noexcept{return pin_life_.mark();}
    const dropin_local::Manifest& source()const noexcept{return source_;}
    pending_inventory::ReaderWorld prior_reader()const noexcept{return read_before_;}
    std::uint64_t ticket()const noexcept{return ticket_;}
    Phase phase()const noexcept{return phase_;}
    bool voting()const noexcept{return phase_==Phase::voting;}
    bool sole_host()const noexcept{return sole_host_;}
    bool crosses()const noexcept{return source_.base.level!=target_.package().base.level;}
    bool pinned()const noexcept{return crosses()?
        transition_sealed_&&(phase_==Phase::departing||phase_==Phase::retired||phase_==Phase::destination||phase_==Phase::reader||phase_==Phase::returning||phase_==Phase::failed):
        phase_==Phase::authorized||phase_==Phase::reader;}
    bool carry_reset()const noexcept{return crosses()&&transition_sealed_&&phase_==Phase::retired;}
    bool input_ok()const noexcept{return !pinned()||phase_==Phase::reader;}
    bool expired(std::uint64_t now)const noexcept{return !on_thread()||now>=deadline_;}
    bool same_source(const dropin_local::Manifest& source,const save_world_witness::Scope& owner,pending_inventory::ReaderWorld actual)const noexcept{
        return on_thread()&&dropin_local::same(source_,source)&&owner==owner_&&actual==read_before_;
    }
    bool queue(std::uint64_t now){if(!voting()||expired(now)||!target_.current(true))return false;phase_=Phase::queued;deadline_=now+5000;return true;}
    bool authorize(const char* slot,std::uint64_t ticket,std::uint64_t now){
        if(phase_!=Phase::queued||expired(now)||!slot||slot!=target_.slot()||ticket!=ticket_||!target_.current(true))return false;
        phase_=crosses()?Phase::dispatching:Phase::authorized;
        deadline_=now+(crosses()?5000:managed_rejoin_timing::native_load_ms);return true;
    }
    bool dispatch_options(const char* options)noexcept{
        try{
            if(phase_!=Phase::dispatching||!options||!*options)return false;
            server_before_=options;const auto slash=server_before_.find('/');
            if(slash==std::string::npos||server_before_.size()>=512)return false;
            server_target_=target_.slot()+server_before_.substr(slash);
            return server_target_.size()<512;
        }catch(...){return false;}
    }
    void sending()noexcept{if(phase_==Phase::dispatching)stock_sent_=true;}
    bool pending_reply(pending_inventory::ReaderWorld actual)const noexcept{
        return crosses()&&stock_sent_&&!response_seen_&&!transition_sealed_&&actual==read_before_;
    }
    void note_response(const char* slot)noexcept{if(stock_sent_&&slot&&slot==target_.slot())response_seen_=true;}
    const char* restore_options(pending_inventory::ReaderWorld actual,const char* options)const noexcept{
        return !transition_sealed_&&!server_before_.empty()&&!server_target_.empty()&&actual==read_before_&&options&&
            server_target_==options?server_before_.c_str():nullptr;
    }
    bool server_expected(const char* slot,std::uint64_t now)const noexcept{
        return crosses()&&phase_==Phase::dispatching&&!expired(now)&&slot&&slot==target_.slot()&&!server_target_.empty();
    }
    bool server_accepted(const char* slot,const char* options,std::uint64_t now)noexcept{
        if(!server_expected(slot,now)||!options||server_target_!=options)return false;phase_=Phase::accepted;return true;
    }
    bool dispatched(std::uint64_t now)noexcept{
        if(phase_!=Phase::accepted||expired(now))return false;
        phase_=Phase::dispatched;return true;
    }
    bool client_expected(const char* slot,std::uint64_t now)const noexcept{
        return crosses()&&phase_==Phase::dispatched&&!expired(now)&&slot&&slot==target_.slot()&&target_.current(true);
    }
    bool depart(const char* slot,const char* level,const char* options,std::uint64_t now)noexcept{
        try{
            const std::string_view server=options?options:"";const auto slash=server.find('/');
            const auto* map=remote_native_load_vote::stock_map(target_.key().level);
            if(!client_expected(slot,now)||!map||!level||std::string_view(level)!=map||
               slash==std::string_view::npos||server.substr(0,slash)!=target_.slot()||server!=server_target_)return false;
            phase_=Phase::departing;transition_sealed_=true;deadline_=now+managed_rejoin_timing::native_load_ms;return true;
        }catch(...){return false;}
    }
    bool retire(std::uint64_t scene,bool retiring)noexcept{
        if(!crosses()||!transition_sealed_)return !retiring;
        if(!retiring)return phase_==Phase::retired;
        if(scene!=read_before_.scene||(phase_!=Phase::departing&&phase_!=Phase::retired))return false;
        phase_=Phase::retired;return true;
    }
    bool birth(std::uint64_t scene,std::uint64_t now)noexcept{
        if(!carry_reset()||expired(now)||!read_before_.scene||read_before_.scene==UINT64_MAX||
           scene!=read_before_.scene+1)return false;
        new_scene_=scene;phase_=Phase::destination;return true;
    }
    party_disk::Pinned loading(const char* slot,pending_inventory::ReaderWorld actual,std::uint64_t now)const noexcept{
        return (crosses()?phase_==Phase::destination&&actual.scene==new_scene_&&actual.load==read_before_.load:
            phase_==Phase::authorized&&actual==read_before_)&&!expired(now)&&slot&&slot==target_.slot()&&target_.current()?target_.image():party_disk::Pinned{};
    }
    bool input(const char* slot,const void* bytes,std::size_t n,bool pin,pending_inventory::ReaderWorld actual,std::uint64_t now)noexcept{
        const auto image=loading(slot,actual,now);
        if(!pin||!image||!bytes||image->bytes.size()!=n||std::memcmp(bytes,image->bytes.data(),n)!=0)return false;
        phase_=Phase::reader;return true;
    }
    bool read_complete(const char* slot,const party_disk::Pinned& image,const pending_inventory::LoadedCheckpoint& loaded,std::uint64_t now){
        if(phase_!=Phase::reader||!slot||slot!=target_.slot()||image!=target_.image()||!target_.matches(loaded)||
           !pending_inventory::follows_stock_restore(read_before_,loaded.reader,crosses())||
           (crosses()&&loaded.reader.scene!=new_scene_)||expired(now))return false;
        read_complete_=loaded.reader;phase_=crosses()?Phase::returning:Phase::loaded;
        deadline_=now+managed_rejoin_timing::host_export_ms;return true;
    }
    bool returned(std::uint64_t scene,std::uint64_t now)noexcept{
        if(!crosses()||phase_!=Phase::returning||scene!=new_scene_||expired(now))return false;
        phase_=Phase::loaded;return true;
    }
    bool writer_owner(const save_world_witness::Scope& owner,const pending_inventory::LoadedCheckpoint& loaded)const noexcept{
        return owner.valid()&&owner.world==owner_.world&&owner.actor==owner_.actor&&owner.level==target_.key().level&&
            owner.members==owner_.members&&(crosses()?owner.epoch>owner_.epoch:owner.epoch>=owner_.epoch)&&loaded.reader==read_complete_;
    }
    std::optional<std::string> prepare_writer(const pending_inventory::LoadedCheckpoint& loaded,std::uint32_t generation,std::uint64_t now){
        if(phase_!=Phase::loaded||expired(now)||!generation||!(loaded.reader==read_complete_)||!target_.matches(loaded))return {};
        writer_="oxrmp_cp_154_"+std::to_string(owner_.epoch)+"_"+std::to_string(generation)+"_"+std::to_string(target_.key().receipt);
        if(!checkpoint_file::valid_slot(writer_))return {};
        phase_=Phase::writer;return writer_;
    }
    bool enter_writer(const char* slot,const pending_inventory::LoadedCheckpoint& loaded,std::uint64_t now){
        if(phase_!=Phase::writer||expired(now)||!slot||slot!=writer_||!(loaded.reader==read_complete_)||!target_.matches(loaded))return false;
        phase_=Phase::entered;return true;
    }
    void fail()noexcept{phase_=Phase::failed;pin_life_.retire();}
};
}
