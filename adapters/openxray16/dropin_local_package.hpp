#pragma once
#include "dropin_local_files.hpp"
#include "party_rollback_file.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include <algorithm>
#include <array>
#include <tuple>
namespace oxrmp::dropin_local {
using Guid=party_profile::Guid;
struct Manifest {
    Profile target{};
    party_profile::World world{};
    Guid campaign{};
    bootstrap::BaselineId base{};
    std::string slot; // a redundant, checked, GENERATED basename; never taken as a path from another process
};
struct Staged {Manifest manifest;std::string slot;party_disk::Pinned image;std::uint64_t local_nonce{};};
inline std::string name(const bootstrap::BaselineId& b){
    return "oxrmp_cp_150_"+std::to_string(b.epoch)+"_"+std::to_string(b.generation)+"_"+std::to_string(b.receipt);
}
inline bool same(const Manifest& a,const Manifest& b){
    return a.base==b.base&&a.world==b.world&&a.campaign==b.campaign&&a.slot==b.slot&&a.target.game==b.target.game&&
        a.target.adapter==b.target.adapter&&a.target.manifest==b.target.manifest&&a.target.protocol==b.target.protocol;
}
inline bool valid(const Manifest& m){
    if(!bootstrap::valid_base(m.target,m.base)||!m.world.valid()||m.campaign==Guid{}||m.slot!=name(m.base))return false;
    const auto label=m.target.manifest.substr(m.target.manifest.rfind(':')+1);
    return m.target.manifest==party_profile::manifest(m.world,label);
}
inline std::optional<Manifest> describe(const Profile& p,const party_profile::World& w,Guid campaign,const bootstrap::BaselineId& b){
    Manifest m{p,w,campaign,b,name(b)};if(!valid(m))return {};return m;
}
namespace format {
inline constexpr std::size_t max_bytes=640;
inline Bytes id(const Guid& id){Bytes b{'O','X','L','C',1,0,0,0};for(auto w:id)io::put(b,w,8);return b;}
inline std::optional<Guid> id(const Bytes& b){
    if(b.size()!=24)return {};
    std::size_t p=8;Guid x{io::get(b,p,8),io::get(b,p,8)};
    return x!=Guid{}&&id(x)==b?std::optional<Guid>{x}:std::nullopt;
}
inline Bytes encode(const Manifest& m){
    if(!valid(m))return {};
    Bytes b{'O','X','L','P',1,0,0,0};
    for(auto id:{m.world.spawn,m.world.graph,m.campaign})for(auto v:id)io::put(b,v,8);
    for(auto v:{m.base.epoch,m.base.level,m.base.receipt,m.base.byte_count})io::put(b,v,8);
    io::put(b,m.base.generation,4);io::put(b,m.target.protocol,4);
    for(const auto* s:{&m.target.adapter,&m.target.manifest,&m.slot}){if(s->empty()||s->size()>128)return {};io::put(b,s->size(),1);b.insert(b.end(),s->begin(),s->end());}
    return b;
}
inline std::optional<Manifest> decode(const Bytes& b){
    if(b.size()<99||b.size()>max_bytes)return {};
    Manifest m{};std::size_t p=8;
    for(auto ptr:{&m.world.spawn,&m.world.graph,&m.campaign})for(auto& x:*ptr)x=io::get(b,p,8);
    for(auto ptr:{&m.base.epoch,&m.base.level,&m.base.receipt,&m.base.byte_count})*ptr=io::get(b,p,8);
    m.base.generation=static_cast<std::uint32_t>(io::get(b,p,4));const auto protocol=io::get(b,p,4);
    if(protocol!=wire_version)return {};
    m.target.game=Game::call_of_pripyat;m.target.protocol=wire_version;
    for(auto* s:{&m.target.adapter,&m.target.manifest,&m.slot}){
        if(p>=b.size())return {};
        const auto n=b[p++];
        if(!n||n>128||n>b.size()-p)return {};
        s->assign(reinterpret_cast<const char*>(b.data()+p),n);p+=n;
    }
    return p==b.size()&&encode(m)==b?std::optional<Manifest>{m}:std::nullopt;
}
}
inline std::optional<Guid> marker(const fs::path& dir)noexcept{
    try{if(!io::private_dir(dir))return {};auto b=io::read(dir/"campaign.id",24,24);return b?format::id(*b):std::nullopt;}
    catch(...){return {};}
}
inline std::optional<Guid> initialize(const fs::path& dir)noexcept{
    try{
        if(!fs::exists(fs::symlink_status(dir))){if(!io::make_private_leaf(dir))return {};}
        if(!io::safe_dir(dir))return {};
        if(!fs::is_empty(dir))return marker(dir); // never turn an unrelated nonempty directory into a save store
#if defined(__linux__)
        struct stat st{};if(::stat(dir.c_str(),&st)||st.st_uid!=::geteuid()||::chmod(dir.c_str(),0700))return {};
#endif
        if(!io::private_dir(dir))return {};
        std::random_device rd;Guid g{};
        for(auto& x:g){x=(std::uint64_t(rd())<<32)^std::uint64_t(rd());}
        if(g==Guid{}||!io::write(dir,"campaign.id",format::id(g)))return {};
        return marker(dir);
    }catch(...){return {};}
}
inline bool seeded(const fs::path& dir)noexcept{
    try{auto id=marker(dir);auto b=io::read(dir/"lineage.claim",24,24);return id&&b&&b==format::id(*id);}catch(...){return false;}
}
// Bind marker and claim to the SAME expected campaign in one exact
// protected read, rather than first observing a marker and then separately
// accepting whichever campaign happens to be seeded on a second read.
inline bool seeded_exact(const fs::path& dir,Guid expected)noexcept{
    try{
        if(expected==Guid{}||marker(dir)!=expected)return false;
        const auto claim=io::read(dir/"lineage.claim",24,24);
        return claim&&*claim==format::id(expected);
    }catch(...){return false;}
}
inline bool claim(const fs::path& dir,Guid id)noexcept{
    try{return marker(dir)==id&&io::write(dir,"lineage.claim",format::id(id));}catch(...){return false;}
}
namespace detail {
inline bool single_cache_file(const fs::path& file){
    return io::ordinary(file,false)&&fs::hard_link_count(file)==1;
}
inline std::optional<Manifest> read_unlocked(const fs::path& dir,const Profile& exact,const bootstrap::BaselineId& base){
    if(!seeded(dir)||!bootstrap::valid_base(exact,base))return {};
    const auto file=dir/(name(base)+".baseline");
    if(!single_cache_file(file))return {};
    auto bytes=io::read(file,format::max_bytes);
    auto m=bytes?format::decode(*bytes):std::nullopt;
    if(!m||!(m->base==base)||m->target.adapter!=exact.adapter||m->target.manifest!=exact.manifest||marker(dir)!=m->campaign)return {};
    return m;
}
inline std::optional<Manifest> discover_unlocked(const fs::path& dir){
    // Candidate installation metadata only. Never supplies authority, a current session, or permission to stage/load.
    if(!seeded(dir)||!single_cache_file(dir/"candidate.bin"))return {};
    auto b=io::read(dir/"candidate.bin",format::max_bytes);auto m=b?format::decode(*b):std::nullopt;
    if(!m)return {};
    auto committed=read_unlocked(dir,m->target,m->base);if(!committed||!same(*m,*committed))return {};
    return m;
}
inline party_disk::Pinned load_image_unlocked(const fs::path& dir,const Manifest& m){
    auto declared=read_unlocked(dir,m.target,m.base);if(!declared||!same(*declared,m))return {};
    const auto file=dir/(name(m.base)+".scop");
    if(!single_cache_file(file))return {};
    auto bytes=io::read(file,checkpoint_size::compressed_max+checkpoint_size::header_bytes,m.base.byte_count);
    if(!bytes||!checkpoint_size::valid_image(bytes->size()))return {};
    checkpoint_file::Header h{};std::memcpy(h.data(),bytes->data(),sizeof(h));
    if(h[0]!=UINT32_MAX||h[1]!=7||!h[2]||h[2]>512u*1024u*1024u)return {};
    const auto fingerprint=checkpoint_file::fingerprint(bytes->data(),bytes->size());if(!fingerprint||fingerprint!=m.base.receipt)return {};
    auto image=std::make_shared<party_disk::Image>();image->receipt=fingerprint;image->bytes=std::move(*bytes);return image;
}
inline party_disk::Pinned load_image(const fs::path& dir,const Manifest& m){
    if(!seeded(dir))return {};
    io::CacheUseLock lease(dir,false);if(!lease)return {};
    return load_image_unlocked(dir,m);
}
}
inline std::optional<Manifest> read(const fs::path& dir,const Profile& exact,const bootstrap::BaselineId& base)noexcept{
    try{if(!seeded(dir))return {};io::CacheUseLock lease(dir,false);if(!lease)return {};return detail::read_unlocked(dir,exact,base);}
    catch(...){return {};}
}
inline std::optional<Manifest> discover(const fs::path& dir)noexcept{
    try{if(!seeded(dir))return {};io::CacheUseLock lease(dir,false);if(!lease)return {};return detail::discover_unlocked(dir);}
    catch(...){return {};}
}
inline bool verify_export(const fs::path& dir,const Manifest& m)noexcept{
    try{return bool(detail::load_image(dir,m));}catch(...){return false;}
}
enum class ExportError { none,invalid,busy,quota,disk,conflict };
inline constexpr std::size_t max_exports=24;
inline constexpr unsigned max_cache_entries=1024; // includes non-editions such as preserved write stages
inline constexpr std::uintmax_t export_capacity=512ull*1024*1024,free_reserve=32ull*1024*1024;
// Match only our exact canonical three-number host slot namespace.
inline bool owned_stem(const std::string& base){
    constexpr std::string_view pre="oxrmp_cp_150_";
    if(base.compare(0,pre.size(),pre))return false;
    std::uint64_t cols[3]{};auto p=pre.size();
    for(unsigned i=0;i<3;++i){
        if(p>=base.size()||base[p]<'1'||base[p]>'9')return false;
        while(p<base.size()&&base[p]>='0'&&base[p]<='9'){
            const auto v=static_cast<unsigned>(base[p++]-'0');
            if(cols[i]>(UINT64_MAX-v)/10)return false;
            cols[i]=cols[i]*10+v;
        }
        if(i<2&&(p>=base.size()||base[p++]!='_'))return false;
    }
    return p==base.size()&&cols[1]<=UINT32_MAX;
}
// Only recognize our canonical generated transfer stages including the
// bounded alternate suffixes. They are never published export evidence.
inline std::optional<std::uintmax_t> export_stage_cap(std::string_view leaf){
    const auto at=leaf.rfind(".writing");if(at==std::string_view::npos)return {};
    const auto suffix=leaf.substr(at+8);
    if(!suffix.empty()&&!(suffix.size()==2&&suffix[0]=='.'&&suffix[1]>='1'&&suffix[1]<='9')&&
       !(suffix.size()==3&&suffix[0]=='.'&&suffix[1]=='1'&&suffix[2]>='0'&&suffix[2]<='5'))return {};
    const fs::path final{std::string(leaf.substr(0,at))};
    if(final=="candidate.bin")return format::max_bytes;
    if(!owned_stem(final.stem().string()))return {};
    if(final.extension()==".scop")return checkpoint_size::compressed_max+checkpoint_size::header_bytes;
    if(final.extension()==".baseline")return format::max_bytes;
    if(final.extension()==".retired")return format::max_bytes+8;
    return {};
}
// An immutable retry must create a NEW private stage under the same real
// publisher lock. Preserve abandoned bytes and never overwrite a final.
inline bool write_export(const fs::path& dir,const std::string& generated,const Bytes& data,const io::PublishLock& locked){
    if(!locked.owns(dir)||!io::private_dir(dir)||data.empty()||fs::path(generated).filename().string()!=generated||
       generated=="candidate.bin")return false;
    const auto cap=export_stage_cap(generated+".writing");
    if(!cap||data.size()>*cap||fs::exists(fs::symlink_status(dir/generated)))return false;
    for(unsigned attempt=0;attempt<16;++attempt){
        auto name=generated+".writing";if(attempt)name+="."+std::to_string(attempt);
        const auto stage=dir/name;std::error_code ec;
        const auto status=fs::symlink_status(stage,ec);
        if(status.type()==fs::file_type::not_found&&(!ec||ec==std::errc::no_such_file_or_directory))
            return io::write_staged(dir,generated,stage,data,false);
        if(ec||!io::interrupted_stage_bytes(stage,*cap))return false;
    }
    return false;
}
inline bool fits(std::uintmax_t used,unsigned images,unsigned labels,bool old_image,bool old_meta,
                 std::uint64_t image_bytes,std::uintmax_t free)noexcept{
    if(used>export_capacity||!checkpoint_size::valid_image(image_bytes)||images>max_exports||labels>max_exports)return false;
    const auto need=(old_image?0:image_bytes)+(old_meta?0:format::max_bytes)+format::max_bytes+(format::max_bytes+8);
    return images+(old_image?0:1)<=max_exports&&labels+(old_meta?0:1)<=max_exports&&
        need<=export_capacity-used&&free>=need+free_reserve;
}
// A disposable export is never a user stock save or personal checkpoint.
// Treat only our generated transfer namespace as quota/cache candidates.
struct CacheUsage {
    std::uintmax_t bytes{},available{};
    unsigned images{},labels{};
    bool incoming_image{},incoming_label{};
};
inline std::optional<CacheUsage> cache_usage(const fs::path& dir,const Manifest& incoming){
    CacheUsage u{};unsigned scanned=0;
    for(const auto& e:fs::directory_iterator(dir)){
        if(++scanned>max_cache_entries)return {};
        if(const auto cap=export_stage_cap(e.path().filename().string())){
            const auto partial=io::interrupted_stage_bytes(e.path(),*cap);
            if(!partial||*partial>UINTMAX_MAX-u.bytes)return {};
            u.bytes+=*partial;
            continue; // bytes only; not a usable image or retirement proof
        }
        const auto ext=e.path().extension();
        if(ext!=".scop"&&ext!=".baseline"&&ext!=".retired")continue;
        const auto stem=e.path().stem().string();if(!owned_stem(stem))continue;
        if(!io::ordinary(e.path(),false))return {};
        const auto n=e.file_size();if(n>UINTMAX_MAX-u.bytes)return {};
        u.bytes+=n;
        if(ext==".scop"){++u.images;u.incoming_image|=stem==incoming.slot;}
        if(ext==".baseline"){++u.labels;u.incoming_label|=stem==incoming.slot;}
    }
    u.available=fs::space(dir).available;return u;
}
inline bool room_after(const CacheUsage& u,const Manifest& incoming)noexcept{
    return fits(u.bytes,u.images,u.labels,u.incoming_image,u.incoming_label,incoming.base.byte_count,u.available);
}
inline bool room(const fs::path& dir,const Manifest& m){
    const auto u=cache_usage(dir,m);return u&&room_after(*u,m);
}
namespace detail {
inline constexpr std::size_t retirement_max=format::max_bytes+8;
inline Bytes retirement_marker(const Manifest& m){
    auto payload=format::encode(m);if(payload.empty())return {};
    Bytes b{'O','X','C','R',1,0,0,0};b.insert(b.end(),payload.begin(),payload.end());return b;
}
inline std::optional<Manifest> retirement_marker(const fs::path& file){
    if(!single_cache_file(file))return {};
    auto bytes=io::read(file,retirement_max);if(!bytes||bytes->size()<=8)return {};
    const auto m=format::decode(Bytes(bytes->begin()+8,bytes->end()));
    return m&&retirement_marker(*m)==*bytes?m:std::nullopt;
}
inline bool same_cache_campaign(const Manifest& a,const Manifest& b){
    return valid(a)&&valid(b)&&a.campaign==b.campaign&&a.world==b.world&&a.target.manifest==b.target.manifest&&
        bootstrap::compatible_world(a.target,b.target);
}
// Old versions did not write retirement receipts. Accept only the exact
// same-epoch strictly earlier generation, same campaign/world, full pair
// with verified stock header, checksum and single-link regular files. Never
// infer order from wall time, file names alone or process-restarted epochs.
inline bool retired_legacy(const Manifest& old,const Manifest& current){
    return same_cache_campaign(old,current)&&old.base.epoch==current.base.epoch&&
        old.base.generation<current.base.generation&&old.slot!=current.slot;
}
inline bool verify_cache_image(const fs::path& file,const Manifest& m){
    if(!single_cache_file(file)||!valid(m)||fs::file_size(file)!=m.base.byte_count)return false;
    std::ifstream in(file,std::ios::binary);checkpoint_file::Header h{};
    if(!in.read(reinterpret_cast<char*>(h.data()),sizeof(h))||h[0]!=UINT32_MAX||h[1]!=7||!h[2]||h[2]>512u*1024u*1024u)return false;
    std::array<char,16384> buf{};
    auto hash=checkpoint_file::fingerprint(h.data(),sizeof(h));
    for(std::uint64_t left=m.base.byte_count-sizeof(h);left;){
        const auto n=static_cast<std::size_t>((std::min)(left,std::uint64_t(buf.size())));
        if(!in.read(buf.data(),static_cast<std::streamsize>(n)))return false;
        hash=checkpoint_file::fingerprint(buf.data(),n,hash);left-=n;
    }
    return in.peek()==std::char_traits<char>::eof()&&!in.bad()&&hash==m.base.receipt&&
        single_cache_file(file)&&fs::file_size(file)==m.base.byte_count;
}
struct Disposable {
    Manifest manifest;
    std::uintmax_t image_bytes{},label_bytes{},marker_bytes{};
    bool legacy{};
    std::uintmax_t bytes()const noexcept{return image_bytes+label_bytes+marker_bytes;}
};
inline std::optional<Disposable> inspect_disposable(const fs::path& dir,const std::string& stem,
    const Manifest& current,const Manifest& incoming){
    if(!owned_stem(stem)||stem==current.slot||stem==incoming.slot)return {};
    const auto label=dir/(stem+".baseline"),image=dir/(stem+".scop"),retired=dir/(stem+".retired");
    const bool has_label=fs::exists(fs::symlink_status(label)),has_image=fs::exists(fs::symlink_status(image)),has_marker=fs::exists(fs::symlink_status(retired));
    std::optional<Manifest> m;
    if(has_marker)m=retirement_marker(retired);
    else if(has_label&&has_image&&single_cache_file(label)){
        const auto bytes=io::read(label,format::max_bytes);m=bytes?format::decode(*bytes):std::nullopt;
    }
    if(!m||m->slot!=stem||!same_cache_campaign(*m,current)||!same_cache_campaign(*m,incoming)||
       (!has_marker&&!retired_legacy(*m,current)))return {};
    // Independently verify all surviving pieces. A durable retirement
    // receipt permits retry after an interrupted earlier two-file cleanup;
    // an unmarked incomplete legacy pair is never removed.
    if(has_label){
        const auto exact=read_unlocked(dir,m->target,m->base);if(!exact||!same(*exact,*m))return {};
    }
    if(has_image&&!verify_cache_image(image,*m))return {};
    return Disposable{*m,has_image?fs::file_size(image):0,has_label?fs::file_size(label):0,
        has_marker?fs::file_size(retired):0,!has_marker};
}
inline bool write_retirement(const fs::path& dir,const Manifest& m,const io::PublishLock& publisher){
    if(!publisher.owns(dir))return false;
    const auto file=dir/(m.slot+".retired");if(fs::exists(fs::symlink_status(file))){
        const auto prior=retirement_marker(file);return prior&&same(*prior,m);
    }
    if(!write_export(dir,m.slot+".retired",retirement_marker(m),publisher))return false;
    const auto written=retirement_marker(file);return written&&same(*written,m);
}
inline bool remove_verified_cache(const fs::path& dir,const Disposable& planned,const Manifest& current,const Manifest& incoming,const io::PublishLock& publisher){
    if(!publisher.owns(dir))return false;
    const auto live=discover_unlocked(dir);
    if(!live||!same(*live,current))return false;
    const auto exact=inspect_disposable(dir,planned.manifest.slot,current,incoming);
    if(!exact||!same(exact->manifest,planned.manifest)||exact->image_bytes!=planned.image_bytes||
       exact->label_bytes!=planned.label_bytes||exact->marker_bytes!=planned.marker_bytes)return false;
    // Seal a known obsolete pair before unlinking it, so a process exit
    // cannot turn the remaining half into an unknown file we later guess at.
    if(!write_retirement(dir,exact->manifest,publisher))return false;
    const auto& m=exact->manifest;
    if(m.slot==current.slot||m.slot==incoming.slot)return false;
    const auto image=dir/(m.slot+".scop"),label=dir/(m.slot+".baseline"),receipt=dir/(m.slot+".retired");
    if(exact->image_bytes&&!io::remove_cache_file(image,exact->image_bytes,m.base.receipt))return false;
    if(exact->label_bytes){
        const auto declared=read_unlocked(dir,m.target,m.base);const auto bytes=format::encode(m);
        if(!declared||!same(*declared,m)||bytes.size()!=exact->label_bytes||
           !io::remove_cache_file(label,bytes.size(),checkpoint_file::fingerprint(bytes.data(),bytes.size())))return false;
    }
    if(fs::exists(fs::symlink_status(image))||fs::exists(fs::symlink_status(label)))return false;
    const auto confirmed=retirement_marker(receipt);const auto bytes=retirement_marker(m);
    return confirmed&&same(*confirmed,m)&&io::remove_cache_file(receipt,bytes.size(),checkpoint_file::fingerprint(bytes.data(),bytes.size()));
}
inline bool reclaim_cache(const fs::path& dir,const Manifest& incoming,const io::PublishLock& publisher,bool& busy){
    if(!publisher.owns(dir)||!seeded(dir))return false;
    io::CacheUseLock reclaim(dir,true);if(!reclaim){busy=true;return false;}
    const auto current=discover_unlocked(dir);
    if(!current||!same_cache_campaign(*current,incoming)||
       !verify_cache_image(dir/(current->slot+".scop"),*current))return false;
    const auto usage=cache_usage(dir,incoming);if(!usage)return false;
    if(room_after(*usage,incoming))return true;
    std::vector<std::string> stems;
    for(const auto& e:fs::directory_iterator(dir)){
        const auto ext=e.path().extension();if(ext!=".baseline"&&ext!=".retired")continue;
        const auto stem=e.path().stem().string();
        if(owned_stem(stem)&&stem!=current->slot&&stem!=incoming.slot)stems.push_back(stem);
    }
    std::sort(stems.begin(),stems.end());stems.erase(std::unique(stems.begin(),stems.end()),stems.end());
    std::vector<Disposable> possible;
    for(const auto& stem:stems)if(auto v=inspect_disposable(dir,stem,*current,incoming))possible.push_back(std::move(*v));
    // Deterministic bounded selection. Epoch ordering is NOT authorization;
    // only the explicit verified receipt or retired_legacy predicate is.
    std::sort(possible.begin(),possible.end(),[](const auto& a,const auto& b){
        return std::tie(a.manifest.base.epoch,a.manifest.base.generation,a.manifest.base.receipt)<
            std::tie(b.manifest.base.epoch,b.manifest.base.generation,b.manifest.base.receipt);
    });
    CacheUsage projected=*usage;std::size_t count=0;
    for(;count<possible.size()&&!room_after(projected,incoming);++count){
        const auto& v=possible[count];
        if(v.bytes()>projected.bytes||(v.image_bytes>0&&projected.images==0)||(v.label_bytes>0&&projected.labels==0))return false;
        projected.bytes-=v.bytes();
        if(v.image_bytes)--projected.images;
        if(v.label_bytes)--projected.labels;
        projected.available=v.bytes()>UINTMAX_MAX-projected.available?UINTMAX_MAX:projected.available+v.bytes();
    }
    // First prove sufficient exact disposable space. Do not remove anything
    // when an unknown file, in-use read or disk space shortage still blocks
    // admission even if all known obsolete exports were gone.
    if(!room_after(projected,incoming))return false;
    for(std::size_t n=0;n<count;++n)if(!remove_verified_cache(dir,possible[n],*current,incoming,publisher))return false;
    return room(dir,incoming);
}
inline void remember_retirement(const fs::path& dir,const Manifest& previous,const Manifest& current,const io::PublishLock& publisher)noexcept{
    try{
        if(previous.slot==current.slot||!same_cache_campaign(previous,current))return;
        const auto live=discover_unlocked(dir);if(!live||!same(*live,current))return;
        const auto exact=read_unlocked(dir,previous.target,previous.base);
        if(!exact||!same(*exact,previous)||!verify_cache_image(dir/(previous.slot+".scop"),previous))return;
        // Only reached AFTER the verified new candidate is atomically written.
        // Failure to record retirement leaves that old pair intact.
        (void)write_retirement(dir,previous,publisher);
    }catch(...){}
}
}
inline bool publish(const fs::path& dir,const Manifest& m,const party_disk::Pinned& image,ExportError* why=nullptr)noexcept{
    if(why)*why=ExportError::invalid;

    try{
        if(!valid(m)||marker(dir)!=m.campaign||!seeded(dir)||!image||image->receipt!=m.base.receipt||image->bytes.size()!=m.base.byte_count)return false;
        checkpoint_file::Header h{};std::memcpy(h.data(),image->bytes.data(),sizeof(h));
        if(h[0]!=UINT32_MAX||h[1]!=7||!h[2]||h[2]>512u*1024u*1024u||
            checkpoint_file::fingerprint(image->bytes.data(),image->bytes.size())!=m.base.receipt)return false;
        const io::PublishLock locked(dir);
        if(!locked){if(why)*why=ExportError::busy;return false;}
        if(why)*why=ExportError::conflict;
        const bool exists=fs::exists(fs::symlink_status(dir/"candidate.bin"));
        const auto old=exists?detail::discover_unlocked(dir):std::nullopt;
        if(exists&&(!old||old->campaign!=m.campaign))return false;
        bool busy=false;
        if(!room(dir,m)&&!detail::reclaim_cache(dir,m,locked,busy)){if(why)*why=busy?ExportError::busy:ExportError::quota;return false;}
        const auto* body=image->bytes.data()+sizeof(h);const auto n=image->bytes.size()-sizeof(h);
        const auto file=dir/(m.slot+".scop");
        if(fs::exists(fs::symlink_status(file))){if(!detail::single_cache_file(file)||!checkpoint_file::verify(file,h,body,n))return false;}
        else if(!write_export(dir,m.slot+".scop",image->bytes,locked)||!detail::single_cache_file(file)||
            !checkpoint_file::verify(file,h,body,n)){if(why)*why=ExportError::disk;return false;}
        const auto blob=format::encode(m);
        if(!write_export(dir,m.slot+".baseline",blob,locked)){
            const auto prior=detail::read_unlocked(dir,m.target,m.base);if(!prior||!same(*prior,m))return false;
        }
        if(old&&same(*old,m)){if(why)*why=ExportError::none;return true;}
        const bool ok=io::write_candidate(dir,blob,exists,locked,format::max_bytes);
        if(ok&&old)detail::remember_retirement(dir,*old,m,locked);
        if(why)*why=ok?ExportError::none:ExportError::disk;
        return ok;
    }catch(...){if(why)*why=ExportError::disk;return false;}
}
inline std::string private_slot(std::uint64_t nonce,std::uint32_t generation){
    if(!nonce||!generation)return {};
    return "oxrmp_cp_151_"+std::to_string(nonce)+"_"+std::to_string(generation)+"_2";
}
inline bool matches(const fs::path& saves,const Staged& s)noexcept{
    try{
        if(!io::safe_dir(saves)||!s.image||!valid(s.manifest)||s.image->receipt!=s.manifest.base.receipt||
           s.image->bytes.size()!=s.manifest.base.byte_count||!s.local_nonce||s.slot!=private_slot(s.local_nonce,s.manifest.base.generation))return false;
        const auto dir=saves/"oxrmp-local-quarantine";if(!io::private_dir(dir))return false;
        const auto file=dir/(s.slot+".pending");if(!io::ordinary(file,false))return false;
        checkpoint_file::Header h{};std::memcpy(h.data(),s.image->bytes.data(),sizeof(h));
        return checkpoint_file::verify(file,h,s.image->bytes.data()+sizeof(h),s.image->bytes.size()-sizeof(h));
    }catch(...){return false;}
}
inline std::optional<Staged> stage(const fs::path& dir,const fs::path& saves,const Manifest& m,std::uint64_t nonce)noexcept{
    try{
        if(!nonce||!io::separate(dir,saves))return {};
        const auto image=detail::load_image(dir,m);if(!image)return {};
        const auto q=saves/"oxrmp-local-quarantine";
        if(!fs::exists(q)&&!io::make_private_leaf(q))return {};
        if(!io::private_dir(q))return {};
        io::PublishLock lock(q);if(!lock)return {};
        std::uintmax_t used=0;unsigned count=0;constexpr std::uintmax_t cap=1024ull*1024*1024;
        for(const auto& e:fs::directory_iterator(q)){
            if(e.path().filename()=="publish.lock"&&io::ordinary(e.path(),false)&&e.file_size()==0)continue;
            if(!io::ordinary(e.path(),false)||e.path().extension()!=".pending"||++count>=128)return {};
            const auto size=e.file_size();if(size>cap-used)return {};used+=size;
        }
        if(image->bytes.size()>cap-used||fs::space(q).available<image->bytes.size()+32ull*1024*1024)return {};
        Staged result{m,private_slot(nonce,m.base.generation),image,nonce};
        // Non-stock extension and directory: not visible/usable as a normal CoP save.
        if(!io::write(q,result.slot+".pending",image->bytes)||!matches(saves,result))return {};
        return result;
    }catch(...){return {};}
}
}
