#pragma once
#include "dropin_local_package.hpp"
#include "remote_checkpoint_cache.hpp"
#include "host_save_baseline.hpp"
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include <functional>
#include <chrono>
#include <memory>
#include <thread>
#include <random>
#include <optional>
#include <string_view>
#if defined(__linux__)
#include <dlfcn.h>
#endif

// Remote import is private byte custody, NOT a stock save, native load,
// gameplay grant, host trust discovery, or installation of remote scripts.
// A trusted owner supplies the exact current authenticated transport proof
// and independently observed local installed content. No remote path/API
// may choose a destination. The actual native stock loader stays gated.
namespace oxrmp::remote_checkpoint {
namespace fs=std::filesystem;
namespace io=dropin_local::io;
using Bytes=dropin_local::Bytes;
using Digest=checkpoint_transfer::Digest;
using Witness=std::function<bool(const bootstrap::Offer&,const personal::Binding&)>;
enum class ImportError{none,invalid,changed,decoder_unavailable,source_mismatch,quota,disk};
// Fixed local log text only: no paths, identities or remote strings.
inline const char* describe(ImportError error)noexcept{
    switch(error){
    case ImportError::none:return "none";
    case ImportError::invalid:return "private cache, offer, member or save header check";
    case ImportError::changed:return "authorization expired or changed";
    case ImportError::decoder_unavailable:return "xrCore.dll has no safe decoder, use the matched full kit";
    case ImportError::source_mismatch:return "save does not match the installed world or campaign";
    case ImportError::quota:return "private cache is full or disk space is low";
    case ImportError::disk:return "private cache write or readback";
    }
    return "unknown";
}
inline bool same_profile(const Profile& a,const Profile& b)noexcept{
    return a.game==b.game&&a.adapter==b.adapter&&a.manifest==b.manifest&&a.protocol==b.protocol;
}
inline bool same_member(const personal::Binding& a,const personal::Binding& b)noexcept{
    return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();
}
inline bool selected_current(const checkpoint_transfer::Completed& completed,const bootstrap::Offer& selected,
        const personal::Binding& member,const Digest& installed_content,const Witness& still_current){
    return still_current&&completed.live()&&bootstrap::same(completed.offer(),selected)&&same_member(completed.member(),member)&&
        installed_content!=Digest{}&&completed.content_digest()==installed_content&&still_current(selected,member)&&completed.live();
}
namespace detail {
// Reuse the optional existing pinned xrCore safe reader, not the stock
// assert-on-error RTC decompressor. The one-DLL kit without this export must
// refuse remote bytes. Resolve only the already loaded runtime module.
using Decoder=bool(*)(const void*,std::uint32_t,void*,std::uint32_t);
inline Decoder native_decoder()noexcept{
#if defined(_WIN32)
    auto module=GetModuleHandleW(L"xrCore.dll");
    return module?reinterpret_cast<Decoder>(GetProcAddress(module,"oxrmp_local_lzo_exact_v1")):nullptr;
#elif defined(__linux__)
    auto* module=dlopen("xrCore.so",RTLD_NOLOAD|RTLD_NOW);
    if(!module)return nullptr;
    auto fn=reinterpret_cast<Decoder>(dlsym(module,"oxrmp_local_lzo_exact_v1"));dlclose(module);
    return fn; // normal xrGame dependency retains module lifetime
#else
    return nullptr;
#endif
}
inline constexpr std::uint64_t packed_max=32ull*1024*1024,expanded_max=64ull*1024*1024,ratio_max=128;
inline bool header_ok(const Bytes& bytes,checkpoint_file::Header& h)noexcept{
    if(!checkpoint_size::valid_image(bytes.size()))return false;
    std::memcpy(h.data(),bytes.data(),sizeof(h));
    const auto packed=bytes.size()-sizeof(h);
    return h[0]==UINT32_MAX&&h[1]==7&&h[2]&&packed<h[2]&&packed<=packed_max&&h[2]<=expanded_max&&
        std::uint64_t(h[2])<=std::uint64_t(packed)*ratio_max;
}
// Inspect inert bounded stock root chunks, not native object deserialization.
// Stock CoP records the spawn GUID and marked lineage; graph identity is
// independently checked against the installed exact content witness. The
// optional historical attribution world must also agree when it is present.
inline bool source_matches(const Bytes& raw,const party_profile::World& world,personal::Guid campaign,std::uint32_t size)noexcept{
    if(!world.valid()||campaign==personal::Guid{}||raw.size()!=size)return false;
    const auto facts=host_save_baseline::inspect(raw.data(),raw.size());
    return facts&&facts->source_size==size&&facts->objects&&facts->spawn==world.spawn&&facts->lineage==campaign&&
        (!facts->attribution_world||*facts->attribution_world==world);
}
inline bool verify_source(const Bytes& image,const party_profile::World& world,personal::Guid campaign,Decoder decode){
    checkpoint_file::Header h{};
    if(!decode||!header_ok(image,h))return false;
    Bytes raw(h[2]);
    return decode(image.data()+sizeof(h),static_cast<std::uint32_t>(image.size()-sizeof(h)),raw.data(),h[2])&&
        source_matches(raw,world,campaign,h[2]);
}
inline bool exact_image(const fs::path& directory,const dropin_local::Manifest& manifest,const party_disk::Pinned& image){
    if(!image||image->receipt!=manifest.base.receipt||image->bytes.size()!=manifest.base.byte_count)return false;
    const auto file=directory/(manifest.slot+".scop");
    return dropin_local::detail::single_cache_file(file)&&io::equal_bytes(file,image->bytes);
}
inline constexpr std::uintmax_t root_capacity=512ull*1024*1024,free_reserve=32ull*1024*1024;
inline constexpr unsigned max_sessions=16;
inline bool session_name(std::string_view name)noexcept{
    constexpr std::string_view prefix="session-";
    if(name.size()!=prefix.size()+32||name.substr(0,prefix.size())!=prefix)return false;
    for(auto c:name.substr(prefix.size()))if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
    return true;
}
inline std::string new_session_name(){
    std::random_device random;std::string value="session-";constexpr char hex[]="0123456789abcdef";
    for(unsigned i=0;i<4;++i){const auto word=static_cast<std::uint32_t>(random());for(int n=28;n>=0;n-=4)value+=hex[(word>>n)&15u];}
    return value;
}
inline bool import_child(const fs::path& file){
    if(!dropin_local::detail::single_cache_file(file))return false;
    const auto name=file.filename().string();
    if(name=="campaign.id"||name=="lineage.claim")return fs::file_size(file)==24;
    if(name=="candidate.bin")return fs::file_size(file)>0&&fs::file_size(file)<=dropin_local::format::max_bytes;
    if(name=="cache-use.lock"||name=="publish.lock")return !fs::file_size(file);
    const auto ext=file.extension().string();
    if(!dropin_local::owned_stem(file.stem().string()))return false;
    if(ext==".scop")return checkpoint_size::valid_image(fs::file_size(file));
    return ext==".baseline"&&fs::file_size(file)>0&&fs::file_size(file)<=dropin_local::format::max_bytes;
}
// A crash inside io::write_staged can leave its private leaf and a
// partially written payload. This is *usage*, never permission to trust,
// finish or erase an old session. Only the five real Attempt destinations
// can have a stage. Require its verified owner and private ACL, whether
// explicitly protected or inherited from an older protected session.
inline std::optional<std::uintmax_t> interrupted_import_bytes(const fs::path& stage){
    if(stage.extension()!=".writing"||!cache_detail::private_directory(stage,false))return {};
    const auto base=stage.stem();std::uintmax_t cap{};
    if(base=="campaign.id"||base=="lineage.claim")cap=24;
    else if(base=="candidate.bin")cap=dropin_local::format::max_bytes;
    else if(dropin_local::owned_stem(base.stem().string())){
        if(base.extension()==".scop")cap=packed_max+sizeof(checkpoint_file::Header);
        else if(base.extension()==".baseline")cap=dropin_local::format::max_bytes;
    }
    if(!cap)return {};
    bool has_payload=false;std::uintmax_t size=0;
    for(const auto& item:fs::directory_iterator(stage)){
        if(has_payload||item.path().filename()!="payload"||!dropin_local::detail::single_cache_file(item.path()))return {};
        has_payload=true;size=item.file_size();
        if(size>cap)return {};
    }
    return size; // crash before opening the stream or after renaming it: zero
}
inline bool room(const fs::path& root,std::uint64_t image_bytes){
    unsigned sessions=0,scanned=0;std::uintmax_t used=0;
    for(const auto& e:fs::directory_iterator(root)){
        if(++scanned>max_sessions+1)return false;
        if(e.path().filename()=="publish.lock"){
            if(!dropin_local::detail::single_cache_file(e.path())||e.file_size()!=0)return false;
            continue;
        }
        if(++sessions>=max_sessions||!session_name(e.path().filename().string())||!io::private_dir(e.path()))return false;
        unsigned entries=0,stages=0;
        for(const auto& entry:fs::directory_iterator(e.path())){
            std::uintmax_t size{};
            if(entry.path().extension()==".writing"){
                // Attempt has one synchronous writer. A second stage, a
                // foreign subtree, a link or an oversized partial is not ours.
                if(++stages>1)return false;
                const auto partial=interrupted_import_bytes(entry.path());
                if(!partial)return false;
                size=*partial;
            }else{
                if(++entries>7||!import_child(entry.path()))return false;
                size=entry.file_size();
            }
            if(size>root_capacity-used)return false;
            used+=size;
        }
    }
    constexpr std::uintmax_t overhead=2*dropin_local::format::max_bytes+48;
    const auto need=image_bytes+overhead;
    return checkpoint_size::valid_image(image_bytes)&&need<=root_capacity-used&&fs::space(root).available>=need+free_reserve;
}
// Multiple local guest installs under one OS user share this protected
// cache, not the host's transfer directory or another guest's profile.
// Publication must serialize across processes. A genuine concurrent writer
// is not a failed save import; wait briefly on the disk worker only, using
// the existing exact owner/receipt proof on every attempt. Never acquire
// another lock after cancellation or on a malformed path/lock file.
inline constexpr auto publish_wait=std::chrono::seconds(10);
inline constexpr auto publish_poll=std::chrono::milliseconds(50);
template<class Current>inline std::unique_ptr<io::PublishLock> wait_publish(
        const fs::path& root,const fs::path& stock_saves,Current&& current,ImportError* why){
    const auto deadline=checkpoint_transfer::Clock::now()+publish_wait;
    for(;;){
        if(!current()){if(why)*why=ImportError::changed;return {};}
        if(checkpoint_transfer::Clock::now()>=deadline||!io::private_dir(root)||
           !cache_detail::private_directory(root.parent_path(),true)||!cache_detail::private_directory(root,true)||
           !io::separate(root.parent_path(),stock_saves)||!io::separate(root,stock_saves)){
            if(why)*why=ImportError::disk;return {};
        }
        const auto lockfile=root/"publish.lock";
        if(fs::exists(fs::symlink_status(lockfile))&&
           (!dropin_local::detail::single_cache_file(lockfile)||fs::file_size(lockfile)!=0)){
            if(why)*why=ImportError::disk;return {};
        }
        auto lock=std::make_unique<io::PublishLock>(root);
        if(*lock){
            if(!current()){if(why)*why=ImportError::changed;return {};}
            return lock;
        }
        lock.reset(); // no handle is retained while waiting on another writer
        std::this_thread::sleep_for(publish_poll);
    }
}
// Exact cleanup of only the artifacts installed by THIS uniquely allocated
// private leaf. Never recursively delete an unknown path or prior import.
class Attempt final{
    struct File {std::string name;std::uint64_t bytes,receipt;};
    fs::path directory_;
    std::array<std::optional<File>,5> files_{};
    std::size_t count_{};bool keep_{};
public:
    explicit Attempt(fs::path directory):directory_(std::move(directory)){}
    Attempt(const Attempt&)=delete;
    bool write(const std::string& generated,const Bytes& bytes){
        const fs::path file(generated);const auto ext=file.extension().string();
        if(file.has_root_path()||file.filename().string()!=generated||
           (generated!="campaign.id"&&generated!="lineage.claim"&&generated!="candidate.bin"&&
            !((ext==".scop"||ext==".baseline")&&dropin_local::owned_stem(file.stem().string())))||
           count_==files_.size()||bytes.empty())return false;
        File exact{generated,bytes.size(),checkpoint_file::fingerprint(bytes.data(),bytes.size())};
        if(!exact.receipt||!io::write_staged(directory_,generated,directory_/(generated+".writing"),bytes,false,cache_detail::make_private_directory))return false;
        files_[count_++].emplace(std::move(exact));return true;
    }
    void keep()noexcept{keep_=true;}
    ~Attempt(){
        if(keep_)return;
        try{
            if(!io::private_dir(directory_))return;
            while(count_){const auto& file=*files_[--count_];
                // remove_cache_file independently opens the exact single-link
                // generated artifact and rechecks its recorded bytes receipt.
                (void)io::remove_cache_file(directory_/file.name,file.bytes,file.receipt);
            }
            std::error_code ec;fs::remove(directory_,ec); // only our now-empty leaf
        }catch(...){}
    }
};
}
// Locally retained value, not authorization. Consumers must recheck the
// exact retained authenticated transfer and private disk bytes before use.
class VerifiedImport final{
    fs::path directory_,cache_root_,stock_saves_;dropin_local::Manifest manifest_;party_disk::Pinned image_;
    bootstrap::Offer offer_;personal::Binding member_;Digest digest_,content_digest_;
    VerifiedImport(fs::path d,fs::path cache_root,fs::path stock_saves,dropin_local::Manifest manifest,party_disk::Pinned image,bootstrap::Offer offer,
        personal::Binding member,Digest digest,Digest content):directory_(std::move(d)),cache_root_(std::move(cache_root)),stock_saves_(std::move(stock_saves)),manifest_(std::move(manifest)),image_(std::move(image)),
        offer_(std::move(offer)),member_(std::move(member)),digest_(digest),content_digest_(content){}
    friend std::optional<VerifiedImport> stage(const fs::path&,const fs::path&,const Profile&,const party_profile::World&,
        const Digest&,const bootstrap::Offer&,const personal::Binding&,const checkpoint_transfer::Completed&,const Witness&,ImportError*)noexcept;
public:
    VerifiedImport(VerifiedImport&&)noexcept=default;
    VerifiedImport(const VerifiedImport&)=delete;
    const fs::path& directory()const noexcept{return directory_;}
    const dropin_local::Manifest& manifest()const noexcept{return manifest_;}
    const party_disk::Pinned& image()const noexcept{return image_;}
    const bootstrap::Offer& offer()const noexcept{return offer_;}
    const personal::Binding& member()const noexcept{return member_;}
    const Digest& digest()const noexcept{return digest_;}
    const Digest& content_digest()const noexcept{return content_digest_;}
    // Native owner independently resolves the actual current $game_saves$
    // directory. Never regard an old cache location as a stock load slot or
    // accept a moved/replaced tree from a remote filename or menu text.
    bool isolated_from(const fs::path& stock_saves)const noexcept{
        try{
            const auto root=cache_root_/"oxrmp-remote-checkpoints-v1";
            return !stock_saves.empty()&&stock_saves==stock_saves_&&directory_.parent_path()==root&&
                detail::session_name(directory_.filename().string())&&cache_detail::private_directory(cache_root_,true)&&
                cache_detail::private_directory(root,true)&&cache_detail::private_directory(directory_,true)&&
                io::separate(cache_root_,stock_saves)&&io::separate(directory_,stock_saves);
        }catch(...){return false;}
    }
    bool receipt_current(const checkpoint_transfer::Completed& completed)const noexcept{
        return completed.live()&&bootstrap::same(completed.offer(),offer_)&&same_member(completed.member(),member_)&&
            completed.digest()==digest_&&completed.content_digest()==content_digest_&&completed.image()&&image_&&
            image_->receipt==offer_.base.receipt&&image_->bytes.size()==offer_.base.byte_count;
    }
    bool receipt_bytes_current(const checkpoint_transfer::Completed& completed)const noexcept{
        return receipt_current(completed)&&*completed.image()==image_->bytes&&completed.live();
    }
    // A bounded loading reservation permits only acquisition of trusted
    // mounted local map resources during the expected owner-thread stall.
    // This method proves private disk custody, NOT a renewed network receipt.
    bool private_source_current(const fs::path& stock_saves)const noexcept{
        try{
            if(!isolated_from(stock_saves)||!image_)return false;
            const auto record=dropin_local::discover(directory_);
            return record&&dropin_local::same(*record,manifest_)&&detail::exact_image(directory_,manifest_,image_)&&isolated_from(stock_saves);
        }catch(...){return false;}
    }
    bool current(const checkpoint_transfer::Completed& completed,const Witness& still_current)const noexcept{
        try{
            if(!selected_current(completed,offer_,member_,content_digest_,still_current)||completed.digest()!=digest_||
               !completed.image()||!image_||*completed.image()!=image_->bytes||!cache_detail::private_directory(directory_,true))return false;
            const auto record=dropin_local::discover(directory_);
            return record&&dropin_local::same(*record,manifest_)&&detail::exact_image(directory_,manifest_,image_)&&
                selected_current(completed,offer_,member_,content_digest_,still_current);
        }catch(...){return false;}
    }
};
inline std::optional<VerifiedImport> stage(const fs::path& trusted_cache_root,const fs::path& stock_saves,
        const Profile& expected_local,const party_profile::World& local_world,const Digest& installed_content,
        const bootstrap::Offer& selected,const personal::Binding& exact_member,const checkpoint_transfer::Completed& completed,
        const Witness& still_current,ImportError* why=nullptr)noexcept{
    if(why)*why=ImportError::invalid;
    try{
        if(!io::private_dir(trusted_cache_root)||!cache_detail::private_directory(trusted_cache_root,true)||!io::separate(trusted_cache_root,stock_saves)||
           !checkpoint_transfer::offer_ok(selected)||!same_profile(expected_local,selected.target)||
           exact_member.manifest()!=expected_local.manifest||exact_member.campaign()!=selected.campaign||
           exact_member.player()==selected.campaign||!selected_current(completed,selected,exact_member,installed_content,still_current))return {};
        const auto manifest=dropin_local::describe(expected_local,local_world,selected.campaign,selected.base);
        const auto bytes=completed.image();checkpoint_file::Header header{};
        if(!manifest||!bytes||!detail::header_ok(*bytes,header)||!checkpoint_transfer::verify_image(selected,*bytes,completed.digest()))return {};
        const auto decode=detail::native_decoder();if(!decode){if(why)*why=ImportError::decoder_unavailable;return {};}
        if(!detail::verify_source(*bytes,local_world,selected.campaign,decode)){if(why)*why=ImportError::source_mismatch;return {};}
        auto image=std::make_shared<party_disk::Image>();image->bytes=*bytes;image->receipt=selected.base.receipt;
        // Bounded immutable copy, before writing any file; no editable
        // image or peer-provided data path reaches the native owner later.
        if(!selected_current(completed,selected,exact_member,installed_content,still_current)){if(why)*why=ImportError::changed;return {};}
        const auto root=trusted_cache_root/"oxrmp-remote-checkpoints-v1";
        // Creation may have raced an equally authenticated local guest.
        // Its successful creation still demands the same protected ACL.
        if(!fs::exists(fs::symlink_status(root)))(void)cache_detail::make_private_directory(root);
        auto lock=detail::wait_publish(root,stock_saves,[&]{
            return selected_current(completed,selected,exact_member,installed_content,still_current);
        },why);
        if(!lock)return {}; // worker wait never extends or recreates the receipt
        if(!detail::room(root,selected.base.byte_count)){if(why)*why=ImportError::quota;return {};}
        if(!selected_current(completed,selected,exact_member,installed_content,still_current)){if(why)*why=ImportError::changed;return {};}
        const auto session=root/detail::new_session_name();
        if(!cache_detail::make_private_directory(session)||!cache_detail::private_directory(session,true)){if(why)*why=ImportError::disk;return {};}
        detail::Attempt cleanup(session);const auto marker=dropin_local::format::id(manifest->campaign);
        const auto metadata=dropin_local::format::encode(*manifest);
        if(!cleanup.write("campaign.id",marker)||!cleanup.write("lineage.claim",marker)||!dropin_local::seeded(session)||
           !cleanup.write(manifest->slot+".scop",image->bytes)||!detail::exact_image(session,*manifest,image)||
           !cleanup.write(manifest->slot+".baseline",metadata)){if(why)*why=ImportError::disk;return {};}
        const auto prior=dropin_local::detail::read_unlocked(session,expected_local,selected.base);
        if(!prior||!dropin_local::same(*prior,*manifest)){if(why)*why=ImportError::disk;return {};}
        if(!selected_current(completed,selected,exact_member,installed_content,still_current)){if(why)*why=ImportError::changed;return {};}
        // Single commit marker LAST. No existing candidate or user file is
        // replaced. A partially imported session is never a discoverable
        // verified package, and is never handed to a stock loader.
        if(!cleanup.write("candidate.bin",metadata)){if(why)*why=ImportError::disk;return {};}
        const auto record=dropin_local::detail::discover_unlocked(session);
        if(!record||!dropin_local::same(*record,*manifest)||!detail::exact_image(session,*manifest,image)){if(why)*why=ImportError::disk;return {};}
        if(!selected_current(completed,selected,exact_member,installed_content,still_current)){if(why)*why=ImportError::changed;return {};}
        VerifiedImport result(session,trusted_cache_root,stock_saves,*manifest,std::move(image),selected,exact_member,completed.digest(),installed_content);
        cleanup.keep();if(why)*why=ImportError::none;return std::optional<VerifiedImport>(std::move(result));
    }catch(...){if(why)*why=ImportError::disk;return {};}
}
}
