#pragma once
#include "oxrmp/journal.hpp"
#include <algorithm>
#include <map>
#include <string_view>

namespace oxrmp::journal_capture {
// Exact bytes (no case folding) of a native task ID. This is only a display
// identity, never an address or a lookup requesting an engine operation.
inline std::uint64_t content(std::string_view s){
    if(s.empty()||s.size()>1024)return 0;
    std::uint64_t h=14695981039346656037ull;
    for(unsigned char c:s){h^=c;h*=1099511628211ull;}
    return h;
}
// Accessors only. Do not construct/register a CGameTask on a guest; even its
// 'setter' can trigger Lua, encyclopedia, map markers, information and rewards.
template<class Registry,class Resolve,class Translate,class Phase,class Tracked>
JournalBook capture(const Registry& source,Resolve resolve,Translate translate,Phase phase,Tracked tracked) {
    using Ptr=decltype(resolve(source.front()));
    struct Entry{Ptr ptr;JournalKey key;QuestPhase state;};
    JournalBook b;std::vector<Entry> tasks;std::map<std::pair<std::uint64_t,std::uint64_t>,std::uint16_t> ordinals;
    const auto n=std::min<std::size_t>(source.size(),16384);
    b.omitted=static_cast<std::uint32_t>(std::min<std::size_t>(source.size()-n,UINT32_MAX-16384));
    tasks.reserve(n);
    for(std::size_t i=0;i<n;++i){
        auto* t=resolve(source[i]);QuestPhase state;
        if(!t||!t->m_ID.c_str()||!phase(t->Objective(0).GetTaskState(),state)){++b.omitted;continue;}
        JournalKey id{content(t->m_ID.c_str()),t->m_ReceiveTime,0};if(!id.task){++b.omitted;continue;}
        // Stable registry order for repeated grants within a single native game tick.
        id.occurrence=ordinals[{id.task,id.received}]++;
        tasks.push_back({t,id,state});
    }
    std::stable_sort(tasks.begin(),tasks.end(),[](const Entry& a,const Entry& c){
        const bool active=a.state==QuestPhase::active,other=c.state==QuestPhase::active;
        if(active!=other)return active;
        return a.key.received>c.key.received;
    });
    for(const auto& e:tasks){
        const auto count=std::size_t(e.ptr->GetObjectivesCount(true))+1;
        if(count>journal_rows_max-b.rows.size()){++b.omitted;continue;}
        const auto start=b.rows.size();bool ok=true,tracking=tracked(e.ptr);
        for(std::size_t j=0;j<count;++j){
            const auto idx=static_cast<std::uint16_t>(j);const auto& obj=e.ptr->Objective(idx);
            JournalRow row{e.key,idx,QuestPhase::active,tracking&&(!idx||idx==e.ptr->ActiveObjectiveIdx()),{},{}};
            if(!phase(obj.GetTaskState(),row.phase)){ok=false;break;}
            row.title=translate(obj.m_Title,journal_title_max);
            row.description=translate(obj.m_Description,journal_description_max);
            if(!idx&&row.title.empty())row.title=translate(e.ptr->m_ID,journal_title_max);
            b.rows.push_back(std::move(row));
        }
        if(!ok){b.rows.resize(start);++b.omitted;}
    }
    return b;
}
}
