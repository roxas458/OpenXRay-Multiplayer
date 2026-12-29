#pragma once
#include "oxrmp/native_guest_role.hpp"
#include "oxrmp/party_identity.hpp"
#include "oxrmp/observer_scene.hpp"
#include <chrono>

namespace oxrmp::native_player_names {
// OV15 is optional display metadata on one exact installed native role.
// Never a Ready transition, ordinary roster slot, member selection, or spawn.
using Clock=std::chrono::steady_clock;
namespace nr=native_guest_role;
constexpr std::size_t max_rows=observer_scene::max_others+1,name_limit=48;
constexpr auto ttl=std::chrono::milliseconds(1400);
enum class Op:std::uint8_t {subscribe=1,snapshot=2,snapshot_community=3}; // authenticated OG name slice only
struct Row{
    std::uint64_t visual{},model{}; // visual 0 = actual singleton host; otherwise current private grant
    std::string nickname;std::uint64_t community{}; // actual native character community, optional
    bool operator==(const Row& b)const{return std::tie(visual,model,nickname,community)==std::tie(b.visual,b.model,b.nickname,b.community);}
};
using Rows=std::vector<Row>;
struct Frame{nr::Frame ack;Op op{};std::uint32_t proposal{},sequence{};std::string nickname;Rows rows;};
inline bool valid(const Frame& f){
    if(!nr::valid(f.ack)||f.ack.op!=nr::Op::acknowledge||!f.proposal||!valid_nickname(f.nickname)||f.rows.size()>max_rows)return false;
    if(f.op==Op::subscribe)return !f.sequence&&f.rows.empty();
    if((f.op!=Op::snapshot&&f.op!=Op::snapshot_community)||!f.sequence)return false;
    const Row* prior=nullptr;
    for(const auto& r:f.rows){
        if(!r.model||(f.op==Op::snapshot&&r.community)||(r.nickname.empty()&&!r.community)||!valid_nickname(r.nickname)||r.visual==f.ack.scope.grant||(prior&&r.visual<=prior->visual))return false;
        prior=&r;
    }
    return true;
}
inline bool follows(const nr::Frame& older,const nr::Frame& newer){
    return nr::follows(older.scope,newer.scope)&&older.sequence<=newer.sequence&&
        older.solved.role==newer.solved.role&&older.solved.step<=newer.solved.step;
}
namespace wire{
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+nr::wire::size+4+4+1+1,row_header=8+8+1,community_row_header=row_header+8,limit=header+name_limit+max_rows*(community_row_header+name_limit);
static_assert(limit<1200,"Native display names remain one bounded snapshot");
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==15;}
inline void put_name(Bytes& b,const std::string& name){
    c::put(b,name.size(),1);b.insert(b.end(),name.begin(),name.end());
}
inline bool get_name(c::Reader& r,std::string& name){
    if(!r.n)return false;const auto n=r.get(1);
    if(n>name_limit||n>r.n)return false;
    name.assign(reinterpret_cast<const char*>(r.d),std::size_t(n));r.d+=n;r.n-=n;
    return valid_nickname(name);
}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};
    Bytes b{'O','V',15,std::uint8_t(f.op)};b.insert(b.end(),ack.begin(),ack.end());
    c::put(b,f.proposal,4);c::put(b,f.sequence,4);put_name(b,f.nickname);c::put(b,f.rows.size(),1);
    for(const auto& row:f.rows){c::put(b,row.visual,8);c::put(b,row.model,8);if(f.op==Op::snapshot_community)c::put(b,row.community,8);put_name(b,row.nickname);}
    return b;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit)return {};
    const auto ack=nr::wire::decode(d+4,nr::wire::size);if(!ack)return {};
    c::Reader r{d+4+nr::wire::size,n-4-nr::wire::size};
    Frame f{*ack,Op(d[3]),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),{},{}};
    if(!get_name(r,f.nickname)||!r.n)return {};
    const auto count=r.get(1);if(count>max_rows)return {};
    for(std::size_t i=0;i<count;++i){
        if(r.n<(f.op==Op::snapshot_community?community_row_header:row_header))return {};
        Row row{r.get(8),r.get(8),{}};
        if(f.op==Op::snapshot_community)row.community=r.get(8);
        if(!get_name(r,row.nickname))return {};
        f.rows.push_back(std::move(row));
    }
    return !r.n&&valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
}
using View=std::shared_ptr<const Frame>;
inline const Row* match(const View& v,std::uint64_t visual,std::uint64_t model){
    if(!v||!model)return nullptr;
    const auto it=std::lower_bound(v->rows.begin(),v->rows.end(),visual,[](const Row& r,std::uint64_t n){return r.visual<n;});
    return it!=v->rows.end()&&it->visual==visual&&it->model==model?&*it:nullptr;
}
class Mirror{
    View frame_;Clock::time_point received_{};
public:
    bool apply(const Frame& requested,const nr::Frame& retained,const Frame& f,Clock::time_point now){
        if(!valid(requested)||requested.op!=Op::subscribe||!valid(f)||f.op!=Op::snapshot||
           !nr::valid(retained)||(retained.op!=nr::Op::grant&&retained.op!=nr::Op::acknowledge)||
           f.proposal!=requested.proposal||f.nickname!=requested.nickname||!follows(requested.ack,f.ack)||!follows(f.ack,retained)||
           (frame_&&(now<received_||f.sequence<=frame_->sequence||f.proposal<frame_->proposal||!follows(frame_->ack,f.ack))))return false;
        frame_=std::make_shared<const Frame>(f);received_=now;return true;
    }
    bool confirmed(const Frame& request)const{return frame_&&frame_->proposal==request.proposal&&frame_->nickname==request.nickname&&follows(request.ack,frame_->ack);}
    View fresh(const Frame& request,const nr::Frame& current,Clock::time_point now)const{
        return confirmed(request)&&nr::valid(current)&&current.op==nr::Op::acknowledge&&follows(frame_->ack,current)&&now>=received_&&now-received_<ttl?frame_:View{};
    }
};
}
