#pragma once
#include "oxrmp/native_guest_role.hpp"
#include "oxrmp/journal.hpp"

namespace oxrmp::native_quest_markers {
// OV14: optional read-only stock host map points. No native handle, task
// creation, marker registration, waypoint, route, or safe-area claim.
namespace nr=native_guest_role;
constexpr std::size_t max_rows=32;
constexpr std::uint16_t ttl_ms=1600;
struct Row{
    JournalKey key;
    std::uint16_t objective{};
    std::int32_t x_cm{},z_cm{};
    auto identity()const{return std::tie(key,objective);}
    bool operator==(const Row& b)const{return std::tie(key,objective,x_cm,z_cm)==std::tie(b.key,b.objective,b.x_cm,b.z_cm);}
};
using Rows=std::vector<Row>;
struct Source{
    Rows rows;
    std::uint16_t omitted{};
    bool operator==(const Source& b)const{return rows==b.rows&&omitted==b.omitted;}
};
inline bool valid(const Source& s){
    if(s.rows.size()>max_rows||s.omitted>journal_rows_max-s.rows.size())return false;
    const Row* prev=nullptr;
    for(const auto& r:s.rows){
        if(!r.key.task||r.objective>=journal_rows_max||r.x_cm < -100000000||r.x_cm>100000000||
           r.z_cm < -100000000||r.z_cm>100000000||(prev&&!(prev->identity()<r.identity())))return false;
        prev=&r;
    }
    return true;
}
inline bool matches(const JournalBook& b,const Source& s){
    if(b.omitted||!valid_journal(b)||!valid(s)||s.rows.size()+s.omitted>b.rows.size())return false;
    for(const auto& marker:s.rows){
        const auto root=std::find_if(b.rows.begin(),b.rows.end(),[&](const auto& r){return r.key==marker.key&&!r.objective;});
        const auto row=std::find_if(b.rows.begin(),b.rows.end(),[&](const auto& r){return r.key==marker.key&&r.objective==marker.objective;});
        if(root==b.rows.end()||root->phase!=QuestPhase::active||row==b.rows.end()||row->phase!=QuestPhase::active)return false;
    }
    return true;
}
enum class Op:std::uint8_t {subscribe=1,snapshot};
struct Frame{
    nr::Frame ack;
    Op op{};
    std::uint32_t sequence{},revision{};
    std::uint64_t level{};
    std::uint16_t age{};
    bool available{};
    Source source;
};
inline bool valid(const Frame& f){
    if(!nr::valid(f.ack)||f.ack.op!=nr::Op::acknowledge||!f.level||!valid(f.source))return false;
    if(f.op==Op::subscribe)return !f.sequence&&!f.revision&&!f.age&&!f.available&&f.source.rows.empty()&&!f.source.omitted;
    if(f.op!=Op::snapshot||!f.sequence)return false;
    return f.available?f.revision&&f.age<ttl_ms:!f.revision&&!f.age&&f.source.rows.empty()&&!f.source.omitted;
}
inline bool follows(const nr::Frame& older,const nr::Frame& newer){
    return nr::follows(older.scope,newer.scope)&&older.sequence<=newer.sequence&&
        older.solved.role==newer.solved.role&&older.solved.step<=newer.solved.step;
}
using View=std::shared_ptr<const Frame>;
inline bool edition_header(const Frame& f,const JournalPtr& b){
    return f.available&&b&&!b->omitted&&b->epoch==f.ack.scope.world&&b->revision==f.revision;
}
inline bool edition(const Frame& f,const JournalPtr& b){return edition_header(f,b)&&matches(*b,f.source);}
inline const Row* selected(const View& f,const JournalPtr& b,const JournalRow& row){
    if(!f||!edition_header(*f,b)||row.phase!=QuestPhase::active)return nullptr;
    for(const auto& marker:f->source.rows)if(marker.key==row.key&&marker.objective==row.objective)return &marker;
    return nullptr;
}
class Mirror{
    View frame_;JournalPtr book_;std::uint64_t received_{};
public:
    bool apply(const nr::Frame& request,const nr::Frame& current,const Frame& f,const JournalPtr& book,std::uint64_t now){
        // current may be the newer retained grant while its actual ACK is
        // pending. Endpoint has already proved f.ack against the real
        // local ACK floor; current here is only the monotone role bound.
        if(!nr::valid(request)||request.op!=nr::Op::acknowledge||!nr::valid(current)||
           (current.op!=nr::Op::grant&&current.op!=nr::Op::acknowledge)||
           !valid(f)||f.op!=Op::snapshot||(f.available&&!edition(f,book))||!follows(request,f.ack)||!follows(f.ack,current)||
           (frame_&&(now<received_||f.sequence<=frame_->sequence||!follows(frame_->ack,f.ack))))return false;
        frame_=std::make_shared<const Frame>(f);book_=f.available?book:JournalPtr{};received_=now;return true;
    }
    bool received()const{return bool(frame_);}
    View fresh(const nr::Frame& current,const JournalPtr& book,std::uint64_t level,std::uint64_t now)const{
        return frame_&&current.op==nr::Op::acknowledge&&nr::valid(current)&&frame_->level==level&&follows(frame_->ack,current)&&now>=received_&&
            now-received_ < ttl_ms-frame_->age&&book==book_&&edition_header(*frame_,book)?frame_:View{};
    }
};
namespace wire{
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+nr::wire::size+4+4+8+2+1+2+1,row_size=28,limit=header+max_rows*row_size;
static_assert(limit<=1200);
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=3&&d[0]=='O'&&d[1]=='V'&&d[2]==14;}
inline Bytes encode(const Frame& f){
    if(!valid(f))return {};
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};
    Bytes out{'O','V',14,std::uint8_t(f.op)};out.insert(out.end(),ack.begin(),ack.end());
    c::put(out,f.sequence,4);c::put(out,f.revision,4);c::put(out,f.level,8);c::put(out,f.age,2);
    c::put(out,f.available,1);c::put(out,f.source.omitted,2);c::put(out,f.source.rows.size(),1);
    for(const auto& r:f.source.rows){
        c::put(out,r.key.task,8);c::put(out,r.key.received,8);c::put(out,r.key.occurrence,2);c::put(out,r.objective,2);
        c::put(out,std::uint32_t(r.x_cm),4);c::put(out,std::uint32_t(r.z_cm),4);
    }
    return out;
}
inline std::int32_t signed_cm(std::uint32_t v){
    return v<=INT32_MAX?std::int32_t(v):std::int32_t(std::int64_t(v)-4294967296LL);
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header||n>limit)return {};
    const auto ack=nr::wire::decode(d+4,nr::wire::size);if(!ack)return {};
    c::Reader r{d+4+nr::wire::size,n-4-nr::wire::size};
    Frame f{*ack,Op(d[3]),std::uint32_t(r.get(4)),std::uint32_t(r.get(4)),r.get(8),std::uint16_t(r.get(2)),false,{}};
    const auto available=r.get(1);if(available>1)return {};f.available=available!=0;
    f.source.omitted=std::uint16_t(r.get(2));const auto count=r.get(1);
    if(count>max_rows||r.n!=count*row_size)return {};
    for(std::size_t i=0;i<count;++i)f.source.rows.push_back({{r.get(8),r.get(8),std::uint16_t(r.get(2))},std::uint16_t(r.get(2)),
        signed_cm(std::uint32_t(r.get(4))),signed_cm(std::uint32_t(r.get(4)))});
    return valid(f)?std::optional<Frame>(std::move(f)):std::nullopt;
}
}
}
