#pragma once
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/journal_wire.hpp"
#include <chrono>

namespace oxrmp::observer_journal {
// NPS6: read-only scene + avatar + journal. NPS7: explicit controlled scene
// + avatar + journal. This capability never grants control by itself.
constexpr std::uint32_t camera_capability=0x4e505336,control_capability=0x4e505337;
inline bool capable(std::uint32_t data){return data==camera_capability||data==control_capability;}
enum class Part:std::uint8_t { header=1,row=2,pulse=3,withdraw=4 };
struct Frame {
    bootstrap::Token token{};std::uint32_t sequence{};Part part{};
    JournalHeader header{};JournalPiece row{};
    std::uint32_t epoch{},revision{}; // only pulse
};
// A changed canonical quest book supersedes an obsolete partial cursor.
// Do not spend the ordered queue on old rows while a new actual edition is
// settling. Coalesce only for a short stable interval; the existing reliable
// header can replace a pending edition against the last complete base.
class Supersession{
    using Clock=std::chrono::steady_clock;
    JournalPtr candidate_;Clock::time_point since_{};
public:
    bool ready(const JournalPtr& active,const JournalPtr& current,Clock::time_point now){
        if(!active||active==current){candidate_.reset();since_={};return bool(current);}
        if(!current||current->epoch!=active->epoch||current->revision<=active->revision){candidate_.reset();since_={};return false;}
        if(candidate_!=current){candidate_=current;since_=now;return false;}
        return now>=since_&&now-since_>=std::chrono::milliseconds(100);
    }
};
// Pending observer only. One complete edition becomes readable atomically.
// A different offer cannot reuse a cursor, even for the same host/map/save.
class Mirror {
    JournalReceiver receiver_;std::optional<bootstrap::Offer> scope_;std::uint32_t sequence_{},epoch_{},highest_revision_{};
public:
    JournalPtr view()const{return receiver_.complete_book();}
    // OK row runs consume one logical sequence for each original row;
    // OJ1 legacy observer frames continue to use their unchanged path.
    bool apply_run(const bootstrap::Offer& bound,const bootstrap::Token& token,std::uint64_t sequence,
                   const std::vector<JournalPiece>& rows){
        if(!scope_||!bootstrap::same(*scope_,bound)||!(bound.token==token)||!epoch_||
           !valid_journal_run(rows)||sequence_>UINT32_MAX-rows.size()||sequence!=sequence_+1)return false;
        if(!receiver_.append_run(bound.base.level,rows,epoch_))return false;
        sequence_+=std::uint32_t(rows.size());return true;
    }
    bool apply(const bootstrap::Offer& bound,const Frame& f,bool retain_pending=false){
        if(!bootstrap::wire::codec::offer_ok(bound)||bound.basis!=bootstrap::Basis::live_after_save||
           (scope_&&!bootstrap::same(*scope_,bound))||!(bound.token==f.token)||!f.sequence||sequence_==UINT32_MAX||f.sequence!=sequence_+1)return false;
        if(f.part==Part::header){
            if(!f.header.epoch||!(f.header.epoch&1u)||f.header.omitted||f.header.revision<highest_revision_||(epoch_&&epoch_!=f.header.epoch)||
               !receiver_.begin(bound.base.level,f.header,f.header.epoch,retain_pending))return false;
            epoch_=f.header.epoch;highest_revision_=f.header.revision;
        }else if(f.part==Part::row){
            if(!epoch_||!receiver_.append(bound.base.level,f.row,epoch_))return false;
        }else if(f.part==Part::pulse){
            const auto v=view();if(!v||epoch_!=f.epoch||v->revision!=f.revision)return false;
        }else if(f.part==Part::withdraw){
            receiver_={}; // do not display a partial or omitted host book
        }else return false;
        if(!scope_)scope_=bound;
        sequence_=f.sequence;return true;
    }
};
namespace wire {
constexpr std::uint8_t version=1;
constexpr std::size_t fixed=40,limit=fixed+max_packet;
inline bool prefix(const std::uint8_t* d,std::size_t n){return d&&n>=2&&d[0]=='O'&&d[1]=='J';}
inline Bytes encode(const Frame& f){
    using namespace bootstrap::wire::codec;
    if(!token_ok(f.token)||!f.sequence)return {};
    Bytes out{'O','J',version,static_cast<std::uint8_t>(f.part)};put_token(out,f.token);put(out,f.sequence,4);
    if(f.part==Part::header||f.part==Part::row){
        Message m{f.part==Part::header?Kind::journal_header:Kind::journal_row,1};
        if(f.part==Part::header){if(!f.header.epoch||f.header.omitted)return {};m.journal_header=f.header;}
        else{if(!f.row.epoch)return {};m.journal_piece=f.row;}
        auto bytes=journal_wire::encode_packet(m);if(bytes.empty()||bytes.size()>max_packet)return {};
        out.insert(out.end(),bytes.begin(),bytes.end());
    }else if(f.part==Part::pulse){if(!f.epoch||!(f.epoch&1u)||!f.revision)return {};put(out,f.epoch,4);put(out,f.revision,4);}
    else if(f.part!=Part::withdraw)return {};
    return out;
}
inline std::optional<Frame> decode(const std::uint8_t* d,std::size_t n){
    using namespace bootstrap::wire::codec;
    if(!prefix(d,n)||n<fixed||n>limit||d[2]!=version)return {};
    Reader r{d+4,n-4};Frame f;f.part=static_cast<Part>(d[3]);f.token=r.token();f.sequence=static_cast<std::uint32_t>(r.get(4));
    if(!token_ok(f.token)||!f.sequence)return {};
    if(f.part==Part::header||f.part==Part::row){
        const auto m=journal_wire::decode_packet(r.d,r.n);if(!m)return {};
        if(f.part==Part::header){if(m->kind!=Kind::journal_header||!m->journal_header.epoch||m->journal_header.omitted)return {};f.header=m->journal_header;}
        else {if(m->kind!=Kind::journal_row||!m->journal_piece.epoch)return {};f.row=m->journal_piece;}
    }else if(f.part==Part::pulse){
        if(r.n!=8)return {};
        f.epoch=static_cast<std::uint32_t>(r.get(4));f.revision=static_cast<std::uint32_t>(r.get(4));
        if(!f.epoch||!(f.epoch&1u)||!f.revision)return {};
    }else if(f.part!=Part::withdraw||r.n)return {};
    return f;
}
}
}
