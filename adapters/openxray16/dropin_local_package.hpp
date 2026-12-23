#pragma once
#include "dropin_local_files.hpp"
#include "party_rollback_file.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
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
inline bool claim(const fs::path& dir,Guid id)noexcept{
    try{return marker(dir)==id&&io::write(dir,"lineage.claim",format::id(id));}catch(...){return false;}
}
inline std::optional<Manifest> read(const fs::path& dir,const Profile& exact,const bootstrap::BaselineId& base)noexcept{
    try{
        if(!seeded(dir)||!bootstrap::valid_base(exact,base))return {};
        auto bytes=io::read(dir/(name(base)+".baseline"),format::max_bytes);
        auto m=bytes?format::decode(*bytes):std::nullopt;
        if(!m||!(m->base==base)||m->target.adapter!=exact.adapter||m->target.manifest!=exact.manifest||marker(dir)!=m->campaign)return {};
        return m;
    }catch(...){return {};}
}
inline std::optional<Manifest> discover(const fs::path& dir)noexcept{
    // Candidate installation metadata only. Never supplies authority, a current session, or permission to stage/load.
    try{
        if(!seeded(dir))return {};
        auto b=io::read(dir/"candidate.bin",format::max_bytes);auto m=b?format::decode(*b):std::nullopt;
        if(!m)return {};
        auto committed=read(dir,m->target,m->base);if(!committed||!same(*m,*committed))return {};
        return m;
    }catch(...){return {};}
}
namespace detail {
inline party_disk::Pinned load_image(const fs::path& dir,const Manifest& m){
    auto declared=read(dir,m.target,m.base);if(!declared||!same(*declared,m))return {};
    auto bytes=io::read(dir/(name(m.base)+".scop"),checkpoint_size::compressed_max+checkpoint_size::header_bytes,m.base.byte_count);
    if(!bytes||!checkpoint_size::valid_image(bytes->size()))return {};
    checkpoint_file::Header h{};std::memcpy(h.data(),bytes->data(),sizeof(h));
    if(h[0]!=UINT32_MAX||h[1]!=7||!h[2]||h[2]>512u*1024u*1024u)return {};
    const auto fingerprint=checkpoint_file::fingerprint(bytes->data(),bytes->size());if(!fingerprint||fingerprint!=m.base.receipt)return {};
    auto image=std::make_shared<party_disk::Image>();image->receipt=fingerprint;image->bytes=std::move(*bytes);return image;
}
}
inline bool verify_export(const fs::path& dir,const Manifest& m)noexcept{
    try{return bool(detail::load_image(dir,m));}catch(...){return false;}
}
enum class ExportError { none,invalid,busy,quota,disk,conflict };
inline constexpr std::size_t max_exports=24;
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
inline bool fits(std::uintmax_t used,unsigned images,unsigned labels,bool old_image,bool old_meta,
                 std::uint64_t image_bytes,std::uintmax_t free)noexcept{
    if(used>export_capacity||!checkpoint_size::valid_image(image_bytes)||images>max_exports||labels>max_exports)return false;
    const auto need=(old_image?0:image_bytes)+(old_meta?0:format::max_bytes)+format::max_bytes;
    return images+(old_image?0:1)<=max_exports&&labels+(old_meta?0:1)<=max_exports&&
        need<=export_capacity-used&&free>=need+free_reserve;
}
inline bool room(const fs::path& dir,const Manifest& m){
    std::uintmax_t used=0;unsigned images=0,labels=0,scanned=0;bool old_image=false,old_meta=false;
    for(const auto& e:fs::directory_iterator(dir)){
        if(++scanned>1024)return false;
        const auto ext=e.path().extension();
        if(ext!=".scop"&&ext!=".baseline")continue;
        const auto stem=e.path().stem().string();if(!owned_stem(stem))continue;
        if(!io::ordinary(e.path(),false))return false;
        const auto n=e.file_size();if(n>export_capacity-used)return false;
        used+=n;if(ext==".scop"){++images;old_image|=stem==m.slot;}else{++labels;old_meta|=stem==m.slot;}
    }
    return fits(used,images,labels,old_image,old_meta,m.base.byte_count,fs::space(dir).available);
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
        if(!room(dir,m)){if(why)*why=ExportError::quota;return false;}
        if(why)*why=ExportError::conflict;
        const auto* body=image->bytes.data()+sizeof(h);const auto n=image->bytes.size()-sizeof(h);
        const auto file=dir/(m.slot+".scop");
        if(fs::exists(fs::symlink_status(file))){if(!io::ordinary(file,false)||!checkpoint_file::verify(file,h,body,n))return false;}
        else if(!io::write(dir,m.slot+".scop",image->bytes)||!io::ordinary(file,false)||
            !checkpoint_file::verify(file,h,body,n)){if(why)*why=ExportError::disk;return false;}
        const auto blob=format::encode(m);
        if(!io::write(dir,m.slot+".baseline",blob)){
            const auto prior=read(dir,m.target,m.base);if(!prior||!same(*prior,m))return false;
        }
        const bool exists=fs::exists(fs::symlink_status(dir/"candidate.bin"));
        if(exists){auto old=discover(dir);if(!old||old->campaign!=m.campaign)return false;if(same(*old,m)){if(why)*why=ExportError::none;return true;}}
        const bool ok=io::write(dir,"candidate.bin",blob,exists);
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
