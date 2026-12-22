// Real OpenXRay XML parser + task state enum. Synthetic children avoid giving a
// quest to a real actor or invoking Lua; xrGame compiles the same read_task()
// against CGameTask itself.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "campaign_capture.hpp"
#include <cstdio>
using namespace oxrmp;
struct Objectives {
    std::vector<ETaskState> states;
    TASK_OBJECTIVE_ID GetObjectivesCount(bool children) const { return static_cast<u16>(states.size()-(children?1:0)); }
    ETaskState ObjectiveState(TASK_OBJECTIVE_ID i) const { return states.at(i); }
};
int main() {
    campaign_view::Labels labels; XMLDocument xml;
    if(!xml.Set("<tasks><game_task id='survey'/><game_task id='return_home'/></tasks>",false)) return 1;
    std::size_t offset=0;
    campaign_native::learn_xml_tasks(xml,labels,offset);
    if(labels.get(section_id("return_home"))!="return_home" || labels.get(section_id("survey"))!="survey") return 2;
    QuestState q; Objectives tasks{{eTaskStateInProgress,eTaskStateCompleted,eTaskStateFail}};
    if(!campaign_native::read_task(tasks,q) || q.phase!=QuestPhase::active || q.objectives!=std::vector<QuestPhase>{QuestPhase::completed,QuestPhase::failed}) return 3;
    tasks.states[1]=eTaskStateDummy; if(campaign_native::read_task(tasks,q)) return 4;
    tasks.states.assign(34,eTaskStateCompleted); if(campaign_native::read_task(tasks,q)) return 5;
    std::puts("native campaign: real XML task catalog and objective state projection passed");
    return 0;
}
