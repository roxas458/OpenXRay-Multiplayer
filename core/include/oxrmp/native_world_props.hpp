#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include "oxrmp/corpse_pose.hpp"
#include "oxrmp/appearance.hpp"
namespace oxrmp::native_world_props {
// OV13 renders actual original physical object palettes from the host, never
// a game object, raw native id, script call, ownership or interaction command.
using Scope=native_npc_identity::Scope;
using Clock=std::chrono::steady_clock;
constexpr std::size_t max_source_rows=128,max_rows=12;
constexpr std::uint16_t source_ttl_ms=600,ttl_ms=1800;
enum class Kind:std::uint8_t {physical=1,container=2};
inline constexpr std::array<const char*,5> model_roots{{"physics\\","dynamics\\","objects\\","props\\","equipments\\"}};
inline std::string model(std::string_view local){
    auto key=normalize_model(local);
    for(const auto* root:model_roots)if(key.compare(0,std::char_traits<char>::length(root),root)==0)return key;
    return {};
}

struct Row {Kind kind;corpse_pose::Snapshot pose;bool operator==(const Row& x)const{return kind==x.kind&&pose==x.pose;}};
using Rows=std::vector<Row>;
inline bool valid(const Row& r){return (r.kind==Kind::physical||r.kind==Kind::container)&&corpse_pose::valid(r.pose);}
inline bool valid(const Rows& rows,std::size_t cap=max_source_rows){
    if(rows.size()>cap)return false;std::uint64_t last=0;
    for(const auto& row:rows){if(!valid(row)||row.pose.id<=last)return false;last=row.pose.id;}
    return true;
}
inline Rows recipient_rows(const Rows& source,const corpse_pose::Position& center){
    if(!valid(source)||!corpse_pose::valid_position(center))return {};
    std::vector<std::pair<double,const Row*>> ranked;
    for(const auto& row:source){const auto d=corpse_pose::distance_cm2(center,row.pose.root_cm);if(d<=16000.*16000.)ranked.emplace_back(d,&row);}
    std::sort(ranked.begin(),ranked.end(),[](auto a,auto b){return std::tie(a.first,a.second->pose.id)<std::tie(b.first,b.second->pose.id);});
    if(ranked.size()>max_rows)ranked.resize(max_rows);
    Rows result;for(const auto& row:ranked)result.push_back(*row.second);
    std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.pose.id<b.pose.id;});return result;
}
inline bool contains_exact_source(const Rows& source,const Rows& pending){
    if(!valid(source)||!valid(pending,max_rows))return false;
    for(const auto& row:pending){const auto i=std::lower_bound(source.begin(),source.end(),row.pose.id,[](const auto& a,std::uint64_t id){return a.pose.id<id;});if(i==source.end()||!(*i==row))return false;}
    return true;
}
// A genuine moving source can update its physical transform while the
// bounded immutable image is paging. Exact native incarnation, model, rig
// and actual visibility must still agree. Missing/replaced source never
// inherits the stale palette.
inline bool contains_source_identity(const Rows& source,const Rows& pending){
    if(!valid(source)||!valid(pending,max_rows))return false;
    for(const auto& row:pending){
        const auto i=std::lower_bound(source.begin(),source.end(),row.pose.id,[](const auto& a,std::uint64_t id){return a.pose.id<id;});
        if(i==source.end()||i->pose.id!=row.pose.id||i->kind!=row.kind||
           i->pose.model!=row.pose.model||i->pose.rig!=row.pose.rig||i->pose.bones!=row.pose.bones||
           i->pose.root!=row.pose.root||i->pose.visible!=row.pose.visible)return false;
    }
    return true;
}
enum class Op:std::uint8_t {subscribe=1,page=2,incomplete=3};
struct Page{Op op;Scope scope;std::uint32_t sequence{};std::uint16_t source_age_ms{};std::uint8_t total{},index{};std::optional<Row> row;};
inline bool valid(const Page& p){
    if(!native_npc_identity::valid(p.scope))return false;
    if(p.op==Op::subscribe)return !p.sequence&&!p.source_age_ms&&!p.total&&!p.index&&!p.row;
    if(!p.sequence)return false;
    if(p.op==Op::incomplete)return !p.source_age_ms&&!p.total&&!p.index&&!p.row;
    return p.op==Op::page&&p.source_age_ms<source_ttl_ms&&p.total<=max_rows&&
        (p.total?(p.index<p.total&&p.row&&valid(*p.row)):(!p.index&&!p.row));
}
namespace wire {
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=90,limit=header+1+corpse_pose::wire::header+corpse_pose::wire::row_header+corpse_pose::max_bones*corpse_pose::wire::bone_width;
static_assert(limit<1200,"one verified stock physical palette fits one ordinary scene page");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==13;}
inline Bytes encode(const Page& p){
    if(!valid(p))return {};
    const auto& s=p.scope;Bytes b{'O','V',13,std::uint8_t(p.op)};c::put_token(b,s.token);
    c::put(b,s.grant,8);c::put(b,s.world,4);c::put(b,s.actor_sequence,4);c::put(b,p.sequence,4);
    c::put(b,s.identity.id,2);c::put(b,s.identity.native_client,4);c::put(b,s.identity.birth,8);for(auto x:s.identity.member)c::put(b,x,8);
    c::put(b,p.source_age_ms,2);c::put(b,p.total,1);c::put(b,p.index,1);
    if(p.row){b.push_back(std::uint8_t(p.row->kind));const auto palette=corpse_pose::wire::encode({s.token,s.grant,p.sequence,1,0,p.row->pose});if(palette.empty())return {};b.insert(b.end(),palette.begin(),palette.end());}
    return b.size()<=limit?std::move(b):Bytes{};
}
inline std::optional<Page> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit||d[3]<1||d[3]>3)return {};
    c::Reader r{d+4,n-4};Page p{Op(d[3]),{r.token(),r.get(8),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{}},std::uint32_t(r.get(4))};
    auto& i=p.scope.identity;i.id=std::uint16_t(r.get(2));i.native_client=std::uint32_t(r.get(4));i.birth=r.get(8);for(auto& x:i.member)x=r.get(8);
    p.source_age_ms=std::uint16_t(r.get(2));p.total=std::uint8_t(r.get(1));p.index=std::uint8_t(r.get(1));
    if(p.total){if(r.n<2)return {};const auto kind=Kind(r.get(1));const auto palette=corpse_pose::wire::decode(r.d,r.n);
        if(!palette||!(palette->token==p.scope.token)||palette->grant!=p.scope.grant||palette->sequence!=p.sequence||palette->total!=1||palette->index||!palette->row)return {};
        p.row=Row{kind,*palette->row};r.d+=r.n;r.n=0;
    }
    return !r.n&&valid(p)?std::optional<Page>(std::move(p)):std::nullopt;
}
}
struct Image{Scope scope;std::uint32_t sequence{};Rows rows;};
using View=std::shared_ptr<const Image>;
class Mirror final{
    std::optional<Scope> scope_;std::uint32_t sequence_{};std::uint8_t expected_{};
    std::uint16_t source_age_{};Rows staged_;View image_;bool discarded_{};
    Clock::time_point started_{},received_{};std::uint16_t received_age_{};
public:
    std::uint32_t sequence()const noexcept{return sequence_;}
    bool apply(const native_guest_actor::View& own,const Page& p,Clock::time_point now){
        if(!valid(p)||p.op==Op::subscribe||!native_npc_identity::matches(own,p.scope)||
           (scope_&&(!native_npc_identity::same_owner(*scope_,p.scope)||p.scope.actor_sequence<scope_->actor_sequence||now<started_||now<received_)))return false;
        if(!p.index){
            if(p.sequence<=sequence_)return false;
            scope_=p.scope;sequence_=p.sequence;expected_=p.total;started_=now;source_age_=p.source_age_ms;staged_.clear();discarded_=false;
        }else{
            if(p.sequence!=sequence_||p.total!=expected_||!scope_||p.scope.actor_sequence!=scope_->actor_sequence||
               p.source_age_ms!=source_age_||now<started_)return false;
            // A disposed stale/gapped page sequence is not a connection
            // failure. Never commit it, extend its age or revive its rows.
            if(discarded_)return true;
            if(staged_.size()!=p.index||now-started_+std::chrono::milliseconds(source_age_)>=std::chrono::milliseconds(ttl_ms)){
                discarded_=true;staged_.clear();return true;
            }
        }
        if(p.op==Op::incomplete){image_.reset();return true;}
        if(p.row){if(!staged_.empty()&&staged_.back().pose.id>=p.row->pose.id)return false;staged_.push_back(*p.row);}
        if(staged_.size()==expected_){received_=started_;received_age_=source_age_;image_=std::make_shared<const Image>(Image{*scope_,sequence_,std::move(staged_)});}
        return true;
    }
    View fresh(Clock::time_point now)const{
        return image_&&now>=received_&&now-received_+std::chrono::milliseconds(received_age_)<std::chrono::milliseconds(ttl_ms)?image_:View{};
    }
};
}
