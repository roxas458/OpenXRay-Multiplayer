#pragma once
#include "campaign_view.hpp"
#include "GameTaskDefs.h"
#include "xrCore/XML/XMLDocument.hpp"

namespace oxrmp::campaign_native {
inline bool task_phase(ETaskState actual,QuestPhase& out) {
    switch(actual) {
        case eTaskStateInProgress: out=QuestPhase::active; return true;
        case eTaskStateCompleted: out=QuestPhase::completed; return true;
        case eTaskStateFail: out=QuestPhase::failed; return true;
        default: return false; // dummy/uninitialized is not a failed objective
    }
}
template<class Task> bool read_task(const Task& task,QuestState& sample) {
    const auto count=task.GetObjectivesCount(true); // excludes root (0), children are 1-based
    if(count>max_campaign_objectives || !task_phase(task.ObjectiveState(ROOT_TASK_OBJECTIVE),sample.phase)) return false;
    sample.objectives.clear(); sample.objectives.reserve(count);
    for(TASK_OBJECTIVE_ID i=1;i<=count;++i) {
        QuestPhase state; if(!task_phase(task.ObjectiveState(i),state)) return false;
        sample.objectives.push_back(state);
    }
    return true;
}
inline void learn_xml_tasks(const XMLDocument& xml,campaign_view::Labels& labels,std::size_t& offset) {
    const auto root=xml.GetRoot(); if(!root || xml.IsErrored() || offset>=1024) return;
    const auto count=std::min<std::size_t>(1024,xml.GetNodesNum(root,"game_task"));
    const auto end=std::min(offset+16,count); // work in slices, independent of global XML local-root cursor
    for(;offset<end;++offset) labels.learn(xml.ReadAttrib(root,"game_task",offset,"id",nullptr));
    if(offset>=count) offset=1024;
}
}
