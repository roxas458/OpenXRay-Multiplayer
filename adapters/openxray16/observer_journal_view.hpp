#pragma once
#include "journal_view.hpp"
namespace oxrmp::observer_journal_display {
using Lines=std::vector<std::string>;
// Only a complete, verified host edition reaches this pure presentation.
inline Lines lines(const JournalPtr& b,bool ru){
    if(!b||!b->revision||!b->epoch||!(b->epoch&1u)||b->omitted)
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
            for(const auto& r:b->rows)if(r.key==row->key&&r.objective&&r.phase==QuestPhase::active&&r.selected){
                const auto& text=r.title.empty()?r.description:r.title;if(!text.empty()){result.push_back("  "+dialogue_view::wire(text,120));objective=true;}break;}
        }
    }
    if(last_done&&!last_done->title.empty())result.push_back(std::string(journal_view::tr(ru,"Completed: ",u8"Выполнено: "))+dialogue_view::wire(last_done->title,100));
    return result;
}
}
