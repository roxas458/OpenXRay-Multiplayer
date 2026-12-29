#pragma once
#include "journal_view.hpp"
#include "oxrmp/native_quest_markers.hpp"
#include <cmath>
namespace oxrmp::observer_journal_display {
using Lines=std::vector<std::string>;
// Straight-line indication to a real current host map point. It is not a
// route, line-of-sight test, teleport target, or guarantee of safe arrival.
struct MapGuidance {double metres{};unsigned sector{};};
inline MapGuidance map_guidance(std::int32_t x,std::int32_t z,std::int16_t yaw,
                               std::int32_t target_x,std::int32_t target_z){
    constexpr double rad=3.14159265358979323846/18000.;
    const double dx=double(target_x)-x,dz=double(target_z)-z;
    const double distance=std::hypot(dx,dz)*.01;
    if(distance<.5)return {distance,8};
    // Native verified body yaw: zero is +Z, positive is +X.
    const double angle=std::atan2(dx,dz)-double(yaw)*rad;
    const double step=3.14159265358979323846/4.;
    const auto sector=static_cast<int>(std::floor(angle/step+.5));
    return {distance,static_cast<unsigned>((sector%8+8)%8)};
}

inline bool live(const JournalPtr& b){
    return b&&b->revision&&b->epoch&&(b->epoch&1u)&&!b->omitted;
}
// Only the authoritative tracked active task/objective has a minimap target.
// A local journal cursor is not a host selection; ambiguous or withdrawn
// selections and old editions must not draw a guessed route.
inline std::optional<native_quest_markers::Row> tracked_marker(const JournalPtr& book,const native_quest_markers::View& markers,std::uint64_t level){
    if(!live(book)||!markers||!level||markers->level!=level||!native_quest_markers::edition_header(*markers,book))return {};
    const JournalRow* chosen=nullptr;
    for(const auto& row:book->rows)if(row.selected&&row.phase==QuestPhase::active){
        if(chosen&&(!(chosen->key==row.key)||(chosen->objective&&row.objective)))return {};
        if(!chosen||row.objective)chosen=&row;
    }
    if(!chosen)return {};
    const auto* marker=native_quest_markers::selected(markers,book,*chosen);
    return marker?std::optional<native_quest_markers::Row>(*marker):std::nullopt;
}
// The Viewer already owns an exact verified host edition. Its local cursor
// may inspect EVERY stock task and objective in that edition, including past
// failures and completed tasks. A withdrawn edition leaves an empty waiting
// page, never a cached or locally generated replacement.
class Paged final{
    JournalPtr source_;
    journal_view::Model model_;
    std::size_t step_=6,last_detail_{};
public:
    bool update(JournalPtr next){
        if(!live(next))next.reset();
        if(next==source_)return false;
        if(next&&!valid_journal(*next))next.reset();
        if(next==source_)return false;
        source_=std::move(next);return source_?model_.update(*source_):model_.update(JournalBook{});
    }
    bool visible()const noexcept{return model_.open();}
    const JournalRow* selected()const noexcept{return model_.item();}
    bool press(journal_view::Action key){return model_.press(key,step_,last_detail_);}
    template<class Width>journal_view::Page page(bool ru,float pixels,std::size_t rows,Width width){
        auto result=journal_view::page(model_,ru,pixels,rows,width);
        step_=result.nav_step;last_detail_=result.detail_last;return result;
    }
    void clear(){source_.reset();model_.clear();step_=6;last_detail_=0;}
};
// Only a complete, verified host edition reaches this pure presentation.
inline Lines lines(const JournalPtr& b,bool ru){
    if(!live(b))
        return {journal_view::tr(ru,"Party journal: waiting for verified host progress",u8"Общие задания: ожидание журнала хоста")};
    unsigned active=0,done=0,failed=0;Lines result;std::vector<const JournalRow*> tasks;
    const JournalRow* last_done=nullptr;
    for(const auto& row:b->rows){
        if(row.objective)continue;
        if(row.phase==QuestPhase::active){++active;tasks.push_back(&row);}
        else if(row.phase==QuestPhase::completed){++done;if(!last_done||last_done->key.received<row.key.received)last_done=&row;}
        else ++failed;
    }
    result.push_back(std::string(journal_view::tr(ru,"HOST JOURNAL | Active ",u8"ЖУРНАЛ ХОСТА | Активны "))+std::to_string(active)+
        journal_view::tr(ru," | Completed ",u8" | Выполнено ")+std::to_string(done)+journal_view::tr(ru," | Failed ",u8" | Провалено ")+std::to_string(failed));
    // Prioritize the host's tracked quest, then the native PDA order. At most
    // three active quest names and one active objective, never a local fake task.
    std::stable_partition(tasks.begin(),tasks.end(),[](const auto* row){return row->selected;});
    unsigned displayed=0;bool objective=false;
    for(auto* row:tasks){
        if(displayed++==3)break;
        if(row->title.empty())continue;
        result.push_back(std::string(row->selected?"> ":"- ")+dialogue_view::wire(row->title,100));
        if(row->selected&&!objective){
            // Stock ActiveObjectiveIdx==0 is the root itself for root-only
            // CoP quests. Its actual description is the objective; do not
            // hide it merely because there is no sub-objective row.
            const JournalRow* goal=nullptr;
            for(const auto& r:b->rows)if(r.key==row->key&&r.objective&&r.phase==QuestPhase::active&&r.selected){goal=&r;break;}
            const auto& text=goal?(goal->title.empty()?goal->description:goal->title):row->description;
            if(!text.empty()){result.push_back("  "+dialogue_view::wire(text,120));objective=true;}
        }
    }
    if(last_done&&!last_done->title.empty())result.push_back(std::string(journal_view::tr(ru,"Completed: ",u8"Выполнено: "))+dialogue_view::wire(last_done->title,100));
    return result;
}
}
