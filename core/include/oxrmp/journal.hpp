#pragma once
#include "oxrmp/campaign.hpp"
#include "oxrmp/dialogue.hpp"
#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <vector>

namespace oxrmp {
// Host-authored text only, never native handles, script names, or a request
// to set a quest state on a guest. Repeated grants retain separate identities.
constexpr std::size_t journal_rows_max=4096, journal_title_max=144, journal_description_max=384;
struct JournalKey {
    std::uint64_t task=0,received=0;
    std::uint16_t occurrence=0;
    auto tuple() const { return std::tie(task,received,occurrence); }
    bool operator==(const JournalKey& b) const {return tuple()==b.tuple();}
    bool operator!=(const JournalKey& b) const {return !(*this==b);}
    bool operator<(const JournalKey& b) const {return tuple()<b.tuple();}
};
struct JournalRow {
    JournalKey key{};
    std::uint16_t objective=0; // 0 is the quest; positive values index its native objectives
    QuestPhase phase=QuestPhase::active;
    bool selected=false;
    std::string title,description;
    bool operator==(const JournalRow& b)const{
        return std::tie(key,objective,phase,selected,title,description)==
               std::tie(b.key,b.objective,b.phase,b.selected,b.title,b.description);
    }
};
struct JournalBook {
    std::uint32_t revision=0,omitted=0; // omitted counts whole tasks, never partial objectives
    std::vector<JournalRow> rows;
    std::uint32_t epoch=0; // 0: Free Play; nonzero odd: admitted host campaign world generation
};
using JournalPtr=std::shared_ptr<const JournalBook>;
inline bool valid_journal_row(const JournalRow& r){
    return r.key.task && valid_phase(r.phase) && r.objective<journal_rows_max &&
           (r.title.empty()||valid_dialogue_label(r.title,journal_title_max)) &&
           (r.description.empty()||valid_dialogue_label(r.description,journal_description_max));
}
inline bool valid_journal(const JournalBook& b){
    if(b.rows.size()>journal_rows_max)return false;
    std::set<JournalKey> seen;
    const JournalRow* prev=nullptr;
    for(const auto& r:b.rows){
        if(!valid_journal_row(r))return false;
        if(!r.objective){if(!seen.insert(r.key).second)return false;}
        else if(!prev || r.key!=prev->key || r.objective!=prev->objective+1)return false;
        prev=&r;
    }
    return true;
}
class JournalStore {
    JournalPtr book_;
public:
    const JournalPtr& book()const{return book_;}
    bool observe(JournalBook book,std::uint32_t epoch=0){
        if(book.revision || book.epoch || (epoch && !(epoch&1u)) || (book_&&(book_->epoch!=epoch || book_->revision==UINT32_MAX ||
            (book_->omitted==book.omitted&&book_->rows==book.rows))) || !valid_journal(book))return false;
        book.revision=book_?book_->revision+1:1;book.epoch=epoch;
        book_=std::make_shared<const JournalBook>(std::move(book));return true;
    }
};
// The receiver displays the last COMPLETE edition until all changed rows
// arrive. Common prefix and suffix are reused on reliable, ordered channel 0.
struct JournalHeader {
    std::uint64_t level=0;
    std::uint32_t revision=0,base=0,omitted=0;
    std::uint16_t count=0,prefix=0,suffix=0;
    std::uint32_t epoch=0;
};
struct JournalPiece{
    std::uint64_t level=0;
    std::uint32_t revision=0;
    std::uint16_t index=0;
    JournalRow row{};
    std::uint32_t epoch=0;
};
inline bool valid_journal_header(const JournalHeader& h){
    return (!h.epoch||(h.epoch&1u))&&h.level&&h.revision&&h.base<h.revision&&h.count<=journal_rows_max&&h.prefix+h.suffix<=h.count&&
           (h.base||(!h.prefix&&!h.suffix));
}
inline bool valid_journal_piece(const JournalPiece& p){
    return (!p.epoch||(p.epoch&1u))&&p.level&&p.revision&&p.index<journal_rows_max&&valid_journal_row(p.row);
}
constexpr std::size_t journal_run_max=8;
inline bool valid_journal_run(const std::vector<JournalPiece>& rows){
    if(rows.empty()||rows.size()>journal_run_max)return false;
    const auto& first=rows.front();
    for(std::size_t i=0;i<rows.size();++i){
        const auto& p=rows[i];
        if(!valid_journal_piece(p)||p.index!=first.index+i||p.level!=first.level||
           p.revision!=first.revision||p.epoch!=first.epoch)return false;
    }
    return true;
}
inline JournalHeader journal_plan(std::uint64_t level,const JournalPtr& old,const JournalPtr& next){
    if(!next || (old && old->epoch!=next->epoch))return {};
    JournalHeader h{level,next->revision,old?old->revision:0,next->omitted,static_cast<std::uint16_t>(next->rows.size())};
    h.epoch=next->epoch;
    if(old){
        const auto n=std::min(next->rows.size(),old->rows.size());
        while(h.prefix<n&&next->rows[h.prefix]==old->rows[h.prefix])++h.prefix;
        while(h.suffix<n-h.prefix&&next->rows[next->rows.size()-1-h.suffix]==old->rows[old->rows.size()-1-h.suffix])++h.suffix;
    }
    return h;
}
// Exact sent-prefix reuse against a partially queued immutable edition.
// Reliable ordered delivery guarantees those rows arrive before the rebase.
// Never use unsent suffix rows, or cross an owner/world generation.
inline JournalHeader journal_pending_plan(std::uint64_t level,const JournalPtr& active,const JournalPtr& next,std::size_t queued){
    if(!level||!active||!next||active->omitted||next->omitted||active->epoch!=next->epoch||
       !active->revision||next->revision<=active->revision||queued>active->rows.size())return {};
    JournalHeader h{level,next->revision,active->revision,0,std::uint16_t(next->rows.size())};
    h.epoch=next->epoch;
    const auto n=(std::min)(queued,next->rows.size());
    while(h.prefix<n&&active->rows[h.prefix]==next->rows[h.prefix])++h.prefix;
    return h.prefix?h:JournalHeader{};
}
class JournalReceiver {
    JournalPtr visible_;
    bool current_=false; // an older complete edition can be painted, but is not a join baseline
    JournalHeader pending_{};
    std::vector<JournalRow> work_;
    bool finish(){
        if(work_.size()!=std::size_t(pending_.count-pending_.suffix))return true;
        if(pending_.suffix)work_.insert(work_.end(),visible_->rows.end()-pending_.suffix,visible_->rows.end());
        JournalBook next{pending_.revision,pending_.omitted,std::move(work_),pending_.epoch};
        pending_={};work_.clear();
        if(!valid_journal(next))return false;
        visible_=std::make_shared<const JournalBook>(std::move(next));current_=true;return true;
    }
public:
    const JournalPtr& book()const{return visible_;}
    JournalPtr complete_book()const{return current_&&visible_&&!visible_->omitted?visible_:JournalPtr{};}
    bool begin(std::uint64_t level,const JournalHeader& h,std::uint32_t epoch=0,bool retain_pending=false){
        const auto last=visible_?visible_->revision:0;
        if(!valid_journal_header(h)||h.epoch!=epoch||(visible_&&visible_->epoch!=epoch)||h.level!=level||h.revision<=last||
           (pending_.revision&&h.revision<=pending_.revision))return false;
        // Only a signed remote host may name the still-incomplete base.
        // Consume its exact received prefix, never expose that old edition.
        if(retain_pending&&pending_.revision&&h.base==pending_.revision){
            if(!h.prefix||h.suffix||h.epoch!=pending_.epoch||h.level!=pending_.level||h.prefix>work_.size())return false;
            current_=false;pending_=h;work_.resize(h.prefix);work_.reserve(h.count);return finish();
        }
        if((h.base&&h.base!=last)||((h.prefix||h.suffix)&&
           (!visible_||std::size_t(h.prefix+h.suffix)>visible_->rows.size())))return false;
        current_=false;pending_=h;work_.clear();work_.reserve(h.count);
        if(h.prefix)work_.insert(work_.end(),visible_->rows.begin(),visible_->rows.begin()+h.prefix);
        return finish();
    }
    // Validate the entire run before advancing a pending immutable edition.
    // No receiver cursor or complete book changes on missing/out-of-order rows.
    bool append_run(std::uint64_t level,const std::vector<JournalPiece>& rows,std::uint32_t epoch=0){
        if(!valid_journal_run(rows))return false;
        const auto& first=rows.front();
        if(first.epoch!=epoch||pending_.epoch!=first.epoch||level!=first.level||pending_.level!=first.level||
           pending_.revision!=first.revision||first.index!=work_.size()||
           work_.size()>std::size_t(pending_.count-pending_.suffix)||
           rows.size()>std::size_t(pending_.count-pending_.suffix)-work_.size())return false;
        for(const auto& row:rows)work_.push_back(row.row);
        return finish();
    }
    bool append(std::uint64_t level,const JournalPiece& p,std::uint32_t epoch=0){
        if(!valid_journal_piece(p)||p.epoch!=epoch||pending_.epoch!=p.epoch||level!=p.level||pending_.level!=p.level||
           pending_.revision!=p.revision||p.index!=work_.size()||p.index>=pending_.count-pending_.suffix)return false;
        work_.push_back(p.row);return finish();
    }
};
}
