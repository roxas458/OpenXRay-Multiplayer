#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include "oxrmp/observer_journal.hpp"
#include "oxrmp/remote_native_motion.hpp"

namespace oxrmp::remote_native_journal {
namespace oj=observer_journal;namespace nr=native_guest_role;
using Digest=checkpoint_transfer::Digest;
// OK1 is ONLY a signed subscription and a typed canonical journal part;
// never arbitrary OJ/OX dispatch, a guest task command or local task Lua.
enum class Op:std::uint8_t {subscribe=1,part,rows=3};
constexpr auto view_ttl=std::chrono::milliseconds(bootstrap::observed_grace_ms);
constexpr auto pulse_period=std::chrono::milliseconds(600);
constexpr auto part_period=std::chrono::milliseconds(25);
inline bool follows_ack(const nr::Frame& a,const nr::Frame& b){
    return nr::valid(a)&&nr::valid(b)&&a.op==nr::Op::acknowledge&&b.op==nr::Op::acknowledge&&
        nr::follows(a.scope,b.scope)&&a.solved.role==b.solved.role&&a.solved.step<=b.solved.step&&a.sequence<=b.sequence;
}
// A transport read never grants gameplay input. An expired genuine motion
// ACK can consume the ordered request number, but cannot create or advance
// a subscription. Reliable retransmission must never rewind a stream cursor.
enum class Admission { invalid, consumed, attach };
template<class Ring>
Admission read_admission(const nr::Frame& wanted,const std::optional<nr::Frame>& actual,
        const nr::Scope& latest,const nr::Solved& solved,std::uint32_t first,std::uint32_t last,
        std::uint32_t confirmed,const Ring& issued,remote_native_motion::Clock::time_point now,
        std::uint64_t serial,std::uint64_t seen,const std::optional<nr::Frame>& floor){
    namespace rm=remote_native_motion;
    if(!serial||(serial>seen&&serial-seen!=1))return Admission::invalid;
    const bool exact=actual&&actual->op==nr::Op::acknowledge&&wanted.op==nr::Op::acknowledge&&
        follows_ack(wanted,*actual)&&wanted.sequence==actual->sequence&&wanted.solved==actual->solved&&
        native_guest_motion::exact_scope(wanted.scope,actual->scope);
    if(!exact&&rm::classify_ack(wanted,latest,solved,first,last,confirmed,issued,now).kind!=rm::AckDisposition::stale)
        return Admission::invalid;
    if(serial<=seen||!exact)return Admission::consumed;
    if(floor&&!follows_ack(*floor,wanted))return Admission::invalid;
    return floor?Admission::consumed:Admission::attach;
}
constexpr auto retry_period=std::chrono::milliseconds(750);
inline bool waiting_for_read(std::uint64_t sent,remote_native_motion::Clock::time_point last,
        remote_native_motion::Clock::time_point now)noexcept{
    return sent&&(now<last||now-last<retry_period);
}
struct Frame{
    Op op;bootstrap::Token checkpoint,native;std::uint64_t request{},serial{};nr::Frame ack;
    std::optional<oj::Frame> journal;Digest tag{};std::vector<JournalPiece> run;
};
inline bool valid(const Frame& f){
    if(!bootstrap::wire::codec::token_ok(f.checkpoint)||!bootstrap::wire::codec::token_ok(f.native)||f.checkpoint==f.native||
       !f.request||!f.serial||!nr::valid(f.ack)||f.ack.op!=nr::Op::acknowledge||!(f.ack.scope.token==f.native))return false;
    if(f.op==Op::rows)return !f.journal&&valid_journal_run(f.run)&&f.serial<=UINT32_MAX-f.run.size()+1&&
        f.run.front().epoch==f.ack.scope.world;
    if(!f.run.empty())return false;
    if(f.op==Op::subscribe)return !f.journal; // positive monotone request serial, independent of host editions
    if(f.op!=Op::part||!f.journal||f.journal->sequence!=f.serial||!(f.journal->token==f.native))return false;
    switch(f.journal->part){
    case oj::Part::header:return f.journal->header.epoch==f.ack.scope.world&&!f.journal->header.omitted&&valid_journal_header(f.journal->header);
    case oj::Part::row:return f.journal->row.epoch==f.ack.scope.world&&valid_journal_piece(f.journal->row);
    case oj::Part::pulse:return f.journal->epoch==f.ack.scope.world&&f.journal->revision;
    case oj::Part::withdraw:return true;
    }return false;
}
inline bool host_to_guest(Op op)noexcept{return op==Op::part||op==Op::rows;}
namespace wire{
namespace c=bootstrap::wire::codec;
constexpr std::size_t header=4+32+32+8+8+nr::wire::size,limit=checkpoint_transfer::packet_limit;
static_assert(header+oj::wire::limit+32<=checkpoint_transfer::packet_limit);
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=4&&d[0]=='O'&&d[1]=='K'&&d[2]==1;}
inline Bytes payload(const Frame& f){
    if(!valid(f))return {};
    Bytes b{'O','K',1,std::uint8_t(f.op)};c::put_token(b,f.checkpoint);c::put_token(b,f.native);c::put(b,f.request,8);c::put(b,f.serial,8);
    const auto ack=nr::wire::encode(f.ack);if(ack.size()!=nr::wire::size)return {};b.insert(b.end(),ack.begin(),ack.end());
    if(f.journal){const auto data=oj::wire::encode(*f.journal);if(data.empty())return {};b.insert(b.end(),data.begin(),data.end());}
    if(f.op==Op::rows){
        b.push_back(std::uint8_t(f.run.size()));
        for(const auto& row:f.run){
            Message m{Kind::journal_row,1};m.journal_piece=row;
            const auto part=journal_wire::encode_packet(m);
            if(part.empty()||part.size()>max_packet||b.size()+2+part.size()+32>limit)return {};
            c::put(b,part.size(),2);b.insert(b.end(),part.begin(),part.end());
        }
    }
    return b.size()+32<=limit?std::move(b):Bytes{};
}
inline Bytes encode(const Frame& f){auto b=payload(f);if(b.empty()||!checkpoint_digest::valid(f.tag))return {};
    b.insert(b.end(),f.tag.begin(),f.tag.end());return b;}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    if(!prefix(d,n)||n<header+32||n>limit||d[3]<1||d[3]>3)return {};
    c::Reader r{d+4,n-4};const auto checkpoint=r.token(),native=r.token();const auto request=r.get(8),serial=r.get(8);
    const auto ack=nr::wire::decode(r.d,nr::wire::size);if(!ack)return {};
    Frame f{Op(d[3]),checkpoint,native,request,serial,*ack};r.d+=nr::wire::size;r.n-=nr::wire::size;
    const auto data=r.n-32;if(f.op==Op::part){f.journal=oj::wire::decode(r.d,data);if(!f.journal)return {};}
    else if(f.op==Op::rows){
        c::Reader rows{r.d,data};
        if(!rows.n)return {};
        const auto count=rows.get(1);if(!count||count>journal_run_max)return {};
        f.run.reserve(count);
        for(std::size_t i=0;i<count;++i){
            if(rows.n<2)return {};
            const auto size=rows.get(2);
            if(!size||size>max_packet||size>rows.n)return {};
            const auto m=journal_wire::decode_packet(rows.d,size);
            if(!m||m->kind!=Kind::journal_row)return {};
            f.run.push_back(m->journal_piece);rows.d+=size;rows.n-=size;
        }
        if(rows.n)return {};
    }else if(data)return {};
    std::copy(r.d+data,r.d+data+32,f.tag.begin());if(!valid(f)||!checkpoint_digest::valid(f.tag))return {};
    const auto canonical=payload(f);if(canonical.size()!=n-32||!std::equal(canonical.begin(),canonical.end(),d))return {};
    return f;
}
}
}
