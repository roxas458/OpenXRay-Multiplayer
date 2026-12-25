#pragma once
#include "party_rollback_file.hpp"
#include "dropin_lineage.hpp"
#include "managed_guest_attribution.hpp"
#include "oxrmp/party_profile.hpp"
#include <optional>

#include <memory>
namespace oxrmp::save_world_witness {struct Sample;}
namespace oxrmp::host_save_baseline {
// Pinned CoP ALife source stream *before* rtc_compress. Read only a few
// bounded stock fields; never deserialize an entity, invoke Lua, reconstruct
// ALife, or consume the save name. The native call site ties these facts to
// the exact bytes that passed the stock save's post-close disk comparison.
struct SourceFacts {
    party_profile::Guid spawn{};
    std::uint64_t game_time=0;
    std::uint32_t objects=0,source_size=0;
    party_profile::Guid lineage{};
    std::shared_ptr<const save_world_witness::Sample> world_sample{};
    std::optional<party_profile::World> attribution_world{};
};
namespace detail {
struct View {
    const std::uint8_t* p;
    std::size_t n;
    std::uint64_t le(unsigned width) const noexcept {
        std::uint64_t v=0;
        for(unsigned i=0;i<width;++i)v|=std::uint64_t(p[i])<<(8*i);
        return v;
    }
    void skip(std::size_t count) noexcept {p+=count;n-=count;}
    bool next(std::uint32_t& tag,View& out) noexcept {
        if(n<8)return false;
        tag=static_cast<std::uint32_t>(le(4));skip(4);
        const auto size=static_cast<std::size_t>(le(4));skip(4);
        if(size>n)return false;
        out={p,size};skip(size);return true;
    }
};
inline bool spawn(View root,SourceFacts& f) noexcept {
    bool id=false,updates=false;
    for(unsigned i=0;root.n;++i){
        std::uint32_t t=0;View c{};
        if(i>=2||!root.next(t,c))return false;
        if(t==0&&!id){
            // Exact stock w_stringZ(name); w(xrGUID[16]); no paths used.
            if(c.n<18||c.n>272)return false;
            const auto name=c.n-16;
            if(c.p[name-1]!=0||std::memchr(c.p,0,name-1))return false;
            c.skip(name);f.spawn[0]=c.le(8);c.skip(8);f.spawn[1]=c.le(8);
            if(!(f.spawn[0]||f.spawn[1]))return false;
            id=true;
        }else if(t==1&&!updates)updates=true;
        else return false;
    }
    return id&&updates;
}
}
inline std::optional<SourceFacts> inspect(const void* ptr,std::size_t n) noexcept {
    if(!ptr||!n||n>512u*1024u*1024u)return {};
    detail::View root{static_cast<const std::uint8_t*>(ptr),n};SourceFacts f{};f.source_size=static_cast<std::uint32_t>(n);
    unsigned seen=0;
    for(unsigned i=0;root.n;++i){
        std::uint32_t raw=0;detail::View c{};
        if(i>=64||!root.next(raw,c))return {};
        const auto tag=raw&0x7fffffffu;
        if(tag==dropin_lineage::tag){
            if(raw!=tag||f.lineage!=party_profile::Guid{}||c.n!=24)return {};
            detail::View payload=c;c.skip(8);f.lineage[0]=c.le(8);c.skip(8);f.lineage[1]=c.le(8);
            const auto expected=dropin_lineage::encode(f.lineage);
            if(f.lineage==party_profile::Guid{}||!std::equal(expected.begin(),expected.end(),payload.p))return {};
            continue;
        }
        if(tag!=0&&tag!=1&&tag!=2&&tag!=5&&tag!=9)continue; // unrelated optional stock/mod chunks opaque
        if(raw!=tag||(seen&(1u<<tag)))return {};
        seen|=1u<<tag;
        switch(tag){
        case 0:if(c.n!=4||c.le(4)!=7)return {};break; // ALIFE_VERSION at pinned native revision
        case 1:if(!detail::spawn(c,f))return {};break;
        case 2:{
            if(c.n<4)return {};
            f.objects=static_cast<std::uint32_t>(c.le(4));c.skip(4);
            if(!f.objects||f.objects>65535)return {};
            // Each object is a bounded spawn packet and update packet with
            // u16 lengths. Skip their bodies; position, inventory and scripts
            // are NOT field offsets one can safely copy between actors.
            for(std::uint32_t j=0;j<2*f.objects;++j){
                if(c.n<2)return {};
                const auto length=static_cast<std::size_t>(c.le(2));c.skip(2);
                if(length<2||length>c.n||c.le(2)!=(j%2?0u:1u))return {}; // stock M_SPAWN, M_UPDATE
                c.skip(length);
            }
            if(c.n)return {};
            break;
        }
        case 5:if(c.n!=16)return {};f.game_time=c.le(8);break;
        case 9:if(!c.n)return {};break;
        }
    }
    const auto attribution=managed_guest_attribution::inspect_root(ptr,n);
    if(attribution.state==managed_guest_attribution::Load::broken)return {};
    if(attribution.snapshot){
        if(attribution.snapshot->context.campaign!=f.lineage||attribution.snapshot->context.world.spawn!=f.spawn)return {};
        f.attribution_world=attribution.snapshot->context.world;
    }
    return seen==((1u<<0)|(1u<<1)|(1u<<2)|(1u<<5)|(1u<<9))?std::optional<SourceFacts>(f):std::nullopt;
}

struct Context {
    party_profile::World world{};
    std::uint64_t epoch=0,level=0;
    bool valid()const noexcept{return world.valid()&&epoch&&level;}
};
inline bool operator==(const Context& a,const Context& b)noexcept{return a.epoch==b.epoch&&a.level==b.level&&a.world==b.world;}
struct Metadata: Context {
    std::uint64_t receipt=0,byte_count=0,game_time=0;
    std::uint32_t generation=0,objects=0;
};
// Local owner-thread staging area, not a load ticket. Its inputs come only
// from the completed native save callback and local host state. No network
// function accepts bytes, paths, or assertions of who supplied the save.
class Stage {
    Metadata value_{};
    party_disk::Pinned image_{};
    std::uint64_t published_by_=0;
public:
    void clear() noexcept {image_.reset();value_={};published_by_=0;}
    bool remember(const Context& c,std::uint32_t gen,const SourceFacts& f,const party_disk::Pinned& image) noexcept {
        clear();
        if(!c.valid()||!gen||c.world.spawn!=f.spawn||(f.attribution_world&&!(c.world==*f.attribution_world))||!f.objects||!f.source_size||!image||!image->receipt||
            image->bytes.size()<=sizeof(checkpoint_file::Header))return false;
        checkpoint_file::Header h{};
        std::memcpy(h.data(),image->bytes.data(),sizeof(h));
        if(h[0]!=UINT32_MAX||h[1]!=7||h[2]!=f.source_size)return false;
        static_cast<Context&>(value_)=c;
        value_.receipt=image->receipt;value_.byte_count=image->bytes.size();value_.game_time=f.game_time;
        value_.objects=f.objects;value_.generation=gen;image_=image;return true;
    }
    // Only the local trusted publisher uses this visitor, synchronously on the engine
    // thread. No accessor is exposed to the network for reading save bytes.
    template<class LocalPublish> bool publish_local(const Context& live,LocalPublish&& fn) const{
        return image_&&live==value_&&fn(value_,image_);
    }
    std::optional<Metadata> prepare(const Context& live,std::uint64_t issuer,const std::filesystem::path& dir) noexcept {
        if(!image_||!issuer||!(live==value_)||(published_by_&&issuer!=published_by_))return {};
        try{
            const auto slot="oxrmp_cp_15_"+std::to_string(issuer)+"_"+std::to_string(value_.generation)+"_1";
            checkpoint_file::Header h{};std::memcpy(h.data(),image_->bytes.data(),sizeof(h));
            const auto* body=image_->bytes.data()+sizeof(h);const auto n=image_->bytes.size()-sizeof(h);
            if(!published_by_){
                if(!checkpoint_file::publish(dir,slot,h,body,n))return {};
                published_by_=issuer; // publish already compared all bytes before and after no-overwrite rename
            }else{
                const auto file=dir/(slot+".scop");
                if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(file))||!checkpoint_file::verify(file,h,body,n))return {};
            }
            return value_;
        }catch(...){return {};}
    }
};
}
