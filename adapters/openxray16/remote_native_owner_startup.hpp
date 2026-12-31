#pragma once
#include "remote_native_owner_group.hpp"
#include "remote_member_continuity.hpp"
#include "bridge.hpp"
#include "join_trace.hpp"
#include <array>
#include <thread>

#if defined(OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT)
// Explicit launcherless native host's pre-body owner preparation. The actual
// primary Endpoint is visited only on its native owner thread. A remote
// authenticated install request can retrieve a read-only private custody
// source; it cannot grant a role, create an actor or initialize equipment.
namespace oxrmp::remote_native_owner_startup {
namespace ct=checkpoint_transfer;
namespace fs=std::filesystem;
inline bool same_request(const ct::NativeRequest& a,const ct::NativeRequest& b)noexcept{
    return a.live()&&b.live()&&a.request_serial()==b.request_serial()&&
        a.link_lifetime().same(b.link_lifetime())&&bootstrap::same(a.offer(),b.offer())&&
        observer_action::same(a.member(),b.member())&&a.digest()==b.digest()&&a.content_digest()==b.content_digest();
}
namespace detail {
struct Scope {
    dropin_local::Manifest package;
    save_world_witness::Proof proof;
    fs::path directory;
};
inline std::optional<Scope> capture_scope(const Endpoint& endpoint,const lifetime::Mark& listener,
    const ct::NativeRequest& request,const ct::Digest& installed_content)noexcept{
    try{
        if(!listener.alive()||!request.live()||!endpoint.is_ready()||
           !endpoint.attached_checkpoint_transfer_listener(listener)||
           !native::is_host()||!native::shared_campaign()||!party_rollback::menu_host_package_requested()||
           dropin_local::opt_in()||party_rollback::actions_blocked()||!party_rollback::native_custody_clear()||
           !checkpoint_digest::valid(installed_content)||request.content_digest()!=installed_content||
           !ct::offer_ok(request.offer()))return {};
        const auto actual=endpoint.checkpoint_native_guest_requests();
        if(actual.empty()||actual.size()>bootstrap::max_managed_guests||
           std::count_if(actual.begin(),actual.end(),[&](const auto& row){return same_request(row,request);})!=1||
           std::count_if(actual.begin(),actual.end(),[&](const auto& row){return observer_action::same(row.member(),request.member());})!=1)return {};
        const auto both=party_rollback::host_package_proof();
        if(!both)return {};
        const auto* package=&both->package;
        const auto* proof=&both->proof;
        const auto directory=party_rollback::host_package_directory();
        const auto writer=party_rollback::host_writer_scope();
        if(!package||!proof||!proof->data||directory.empty()||!writer.valid()||writer.members!=std::vector<std::uint64_t>{1}||
           writer.epoch!=native::connection_epoch()||writer.epoch!=package->base.epoch||
           writer.level!=package->base.level||!(writer.world==package->world)||!(proof->data->party==writer)||
           !(proof->base==package->base)||proof->campaign!=package->campaign||
           !(request.offer().base==package->base)||request.offer().campaign!=package->campaign||
           !remote_member_continuity::same_profile(request.offer().target,package->target)||
           request.member().campaign()!=package->campaign||request.member().manifest()!=package->target.manifest||
           request.member().player()==personal::Guid{}||request.member().player()==package->campaign||
           !remote_checkpoint::cache_detail::private_directory(directory,true)||
           !remote_checkpoint::cache_detail::private_directory(directory.parent_path(),true))return {};
        return Scope{*package,*proof,directory};
    }catch(...){return {};}
}
inline bool same_scope(const Scope& a,const Scope& b)noexcept{
    return dropin_local::same(a.package,b.package)&&a.directory==b.directory&&a.proof.data==b.proof.data&&
        a.proof.journal_revision==b.proof.journal_revision&&a.proof.base==b.proof.base&&a.proof.campaign==b.proof.campaign;
}
inline bool pristine_namespace(const fs::path& directory)noexcept{
    try{
        if(!remote_checkpoint::cache_detail::private_directory(directory.parent_path(),true))return false;
        std::error_code ec;
        const auto status=fs::symlink_status(directory.parent_path()/"oxrmp-personal-v1",ec);
        return status.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory);
    }catch(...){return false;}
}
}
class Source final {
    ct::NativeRequest request_;
    lifetime::Mark listener_;
    detail::Scope scope_;
    Custody custody_;
    personal::CheckpointResult exact_group_;
    std::vector<personal::Guid> approved_;
    std::chrono::steady_clock::time_point image_verified_at_;
    std::thread::id thread_;
    Source(const ct::NativeRequest& request,lifetime::Mark listener,detail::Scope scope,Custody custody,
        personal::CheckpointResult exact_group,std::vector<personal::Guid> approved,std::chrono::steady_clock::time_point verified_at)
        :request_(request),listener_(std::move(listener)),scope_(std::move(scope)),custody_(std::move(custody)),
         exact_group_(std::move(exact_group)),approved_(std::move(approved)),image_verified_at_(verified_at),thread_(std::this_thread::get_id()){}
    friend std::optional<Source> inspect(const Endpoint&,const lifetime::Mark&,const ct::NativeRequest&,const ct::Digest&,bool,bool*,const Source*)noexcept;
public:
    const ct::NativeRequest& request()const noexcept{return request_;}
    const personal::Binding& member()const noexcept{return request_.member();}
    const Custody& custody()const noexcept{return custody_;}
    const save_world_witness::Scope& writer()const noexcept{return scope_.proof.data->party;}
    const dropin_local::Manifest& package()const noexcept{return scope_.package;}
    bool same_native_writer(const detail::Scope& now)const noexcept{return detail::same_scope(scope_,now);}
    const fs::path& transfer_directory()const noexcept{return scope_.directory;} // native protected namespace, never provided by peer
    const std::vector<personal::Guid>& approved()const noexcept{return approved_;}
    // Lightweight exact native-request lifetime comparison for retention
    // ONLY. Does not authorize creation, and cannot keep a socket alive.
    // Before even excluded-body staging a full independent read is required;
    // if its network pose expired, only that read's short immutable proof
    // may survive a frame, with newly verified exact group and credential.
    // Every actual native role/first enrollment still does a full inspect.
    bool image_read_fresh(std::chrono::steady_clock::time_point now)const noexcept{
        return excluded_image_read_fresh(image_verified_at_,now);
    }
    bool current(const ct::NativeRequest& request)const noexcept{
        return thread_==std::this_thread::get_id()&&listener_.alive()&&same_request(request_,request);
    }
};
// Called once per newly observed authenticated native install request, not
// from arbitrary peer packet dispatch. All I/O is stock package/custody read.
// The caller supplies its independently verified current mounted digest.
inline std::optional<Source> inspect(const Endpoint& endpoint,const lifetime::Mark& listener,
    const ct::NativeRequest& request,const ct::Digest& installed_content,bool consent,bool* retry_unavailable=nullptr,
    const Source* earlier_excluded_read=nullptr)noexcept{
    if(retry_unavailable)*retry_unavailable=false;
    // These local APIs report unavailable, not a new identity. A transient
    // lock/read failure may be rechecked within the SAME request, but every
    // retry must prove actual existing credentials and complete custody.
    const auto unavailable=[&]()->std::optional<Source>{if(retry_unavailable)*retry_unavailable=true;return {};};
    try{
        if(!consent)return {};
        const auto scope=detail::capture_scope(endpoint,listener,request,installed_content);
        if(!scope){join_trace::note("host: guest request does not match the current checkpoint");return {};}
        if(earlier_excluded_read&&(!earlier_excluded_read->current(request)||!earlier_excluded_read->listener_.same(listener)||
           !earlier_excluded_read->same_native_writer(*scope)))return {};
        const auto& package=scope->package;
        const auto credential=remote_member_auth::load(remote_member_auth::Role::host,package.target,package.campaign,
            request.member().player(),consent);
        if(!credential){join_trace::note("host: guest credential is unavailable");return unavailable();} // absent/revoked also never confers authority
        if(!credential->durable()||!observer_action::same(credential->binding(),request.member()))return {};
        const auto approved=remote_member_auth::members(remote_member_auth::Role::host,package.target,package.campaign,consent);
        if(!approved)return unavailable();
        const bool pristine=detail::pristine_namespace(scope->directory);
        const personal::Store store(scope->directory.parent_path());
        const personal::CheckpointKey key{package.base.level,package.base.receipt,package.base.byte_count};
        const auto group=store.load_checkpoint(package.target,package.campaign,key);
        if(group.status==personal::Status::unavailable){join_trace::note("host: party archive cannot be read");return unavailable();}
        bool closed_absence=false;
#if defined(OXRMP_CHECKPOINT_NATIVE_LATE_FIRST_PRESENT)
        if(!pristine&&group.status==personal::Status::restored&&!pending_inventory::select_member(group.members,request.member())){
            const auto closed=store.load_closed_checkpoint(package.target,package.campaign,key,*approved);
            if(closed.status==personal::Status::unavailable)return unavailable();
            // All existing independent records (including absent players)
            // exactly match the old immutable group. An approved member whose
            // profile already exists outside it is never a first trial.
            closed_absence=closed.status==personal::Status::restored&&pending_inventory::same_members(closed.members,group.members);
        }
#endif
        const auto selected=group_custody(package.target,package.campaign,request.member(),*approved,group,pristine,closed_absence);
        if(!selected){join_trace::note("host: party archive does not admit this guest");return {};} // corrupt/missing/wrong-campaign or mismatching group is not transient
        // Read/hash the actual immutable image only once the cheap local
        // group and roster proof succeeded. A locked store does not force
        // repeated multi-megabyte SHA reads on the engine owner thread.
        auto verified_at=std::chrono::steady_clock::now();
        if(earlier_excluded_read){
            // No expensive image scan on the fresh network-ACK frame. This
            // is not a durable activation permission: actual original SHA
            // was independently verified for THIS same request and writer.
            // Re-read the current protected complete group and local
            // credential, exact committed manifest and ordinary save file.
            const auto& old=*earlier_excluded_read;
            if(old.approved_!=*approved||old.exact_group_.status!=group.status||
               (!(old.exact_group_.members.empty()&&group.members.empty())&&
                !pending_inventory::same_members(old.exact_group_.members,group.members))||
               old.custody_.origin!=selected->origin)return {};
            if(old.image_read_fresh(verified_at)){
                const auto declared=dropin_local::read(scope->directory,package.target,package.base);
                const auto file=scope->directory/(dropin_local::name(package.base)+".scop");
                if(!declared||!dropin_local::same(*declared,package)||!dropin_local::detail::single_cache_file(file)||
                   fs::file_size(file)!=package.base.byte_count)return {};
                verified_at=old.image_verified_at_; // cheap reads must NEVER renew full-image freshness
            }else earlier_excluded_read=nullptr;
        }
        if(!earlier_excluded_read){
            const auto bytes=dropin_local::detail::load_image(scope->directory,package);
            if(!bytes||!checkpoint_transfer::verify_image(request.offer(),bytes->bytes,request.digest())){
                join_trace::note("host: checkpoint file failed verification");return {};}
            verified_at=std::chrono::steady_clock::now();
        }
        const auto fresh=detail::capture_scope(endpoint,listener,request,installed_content);
        if(!fresh||!detail::same_scope(*scope,*fresh)||!request.live()||
           (selected->origin==Origin::pristine_first&&!detail::pristine_namespace(scope->directory)))return {};
        return Source(request,listener,*scope,*selected,group,*approved,verified_at);
    }catch(...){return {};}
}
// Bounded per-member preflight bank. A structurally refused source stays
// refused; only a transient local credential/roster/store read can retry.
// No repeated SHA or vault read every UI frame. Changed listener/source/
// request or departed peer retires the retry and its exact read proof.
class Bank final {
    struct Entry {ct::NativeRequest request;std::optional<Source> source;bool seen{};CustodyReadRetry retry;};
    std::array<std::optional<Entry>,bootstrap::max_managed_guests> entries_{};
    lifetime::Mark listener_;ct::Digest content_{};
    const std::thread::id thread_=std::this_thread::get_id();
    bool active_{};
    void inspect_entry(Entry& entry,const Endpoint& endpoint,const ct::NativeRequest& request){
        const auto now=std::chrono::steady_clock::now();
        if(!entry.retry.due(now)||!same_request(entry.request,request))return;
        bool unavailable=false;
        entry.source=inspect(endpoint,listener_,request,content_,true,&unavailable);
        entry.retry.finish(std::chrono::steady_clock::now(),!entry.source&&unavailable);
    }
public:
    void clear()noexcept{for(auto& cell:entries_)cell.reset();listener_={};content_={};active_=false;}
    bool begin(const lifetime::Mark& listener,const ct::Digest& content,bool consent)noexcept{
        if(thread_!=std::this_thread::get_id())return false;
        if(!consent||!listener.alive()||!checkpoint_digest::valid(content)){clear();return false;}
        if(!listener_.same(listener)||content_!=content)clear();
        listener_=listener;content_=content;active_=true;
        for(auto& entry:entries_)if(entry){if(!entry->request.live())entry.reset();else entry->seen=false;}
        return true;
    }
    void observe(const Endpoint& endpoint,const ct::NativeRequest& request)noexcept{
        try{
            if(thread_!=std::this_thread::get_id()||!active_||!listener_.alive()||!request.live()||
               request.content_digest()!=content_||!endpoint.attached_checkpoint_transfer_listener(listener_))return;
            for(auto& entry:entries_)if(entry&&observer_action::same(entry->request.member(),request.member())){
                if(!same_request(entry->request,request)){entry->source.reset();entry->retry.stop();entry->seen=true;return;} // duplicate identity is not a second candidate
                entry->seen=true;
                inspect_entry(*entry,endpoint,request);return; // retry only the same exact unavailable request
            }
            for(auto& entry:entries_)if(!entry){entry=Entry{request,{},true,{}};inspect_entry(*entry,endpoint,request);return;}
        }catch(...){}
    }
    void finish()noexcept{
        if(thread_!=std::this_thread::get_id())return;
        if(!active_||!listener_.alive()){clear();return;}
        active_=false;for(auto& entry:entries_)if(entry&&(!entry->seen||!entry->request.live()))entry.reset();
    }
    unsigned count()const noexcept{
        if(thread_!=std::this_thread::get_id()||active_||!listener_.alive())return 0;
        unsigned n=0;
        for(const auto& entry:entries_)if(entry&&entry->source&&entry->source->current(entry->request))++n;
        return n;
    }
    // Observer-free source lookup; still no native owner/body/provisioning.
    const Source* source(const ct::NativeRequest& request)const noexcept{
        if(thread_!=std::this_thread::get_id()||active_||!listener_.alive())return nullptr;
        for(const auto& entry:entries_)if(entry&&entry->source&&entry->source->current(request))return &*entry->source;
        return nullptr;
    }
};
}
#endif
