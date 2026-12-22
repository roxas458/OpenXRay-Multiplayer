#include "campaign_view.hpp"
#include "oxrmp/snapshot_slot.hpp"
#include <limits>
using namespace oxrmp;
using namespace oxrmp::campaign_view;
int main() {
    Labels sections,tasks; const auto dog=sections.learn("dog_weak"),qname=tasks.learn("survey");
    Labels collisions; if(!collisions.learn("Story_A") || collisions.learn("story_a") || !collisions.get(section_id("Story_A")).empty()) return 1;
    if(sections.learn("../alien") || !dog || !qname) return 2;
    AgentSlots slots; AgentState a; a.section=dog; a.kind=AgentKind::mutant; a.story=10; a.level=7; a.hostile_to_host=true;
    if(!pose(1.f,0.f,3.f,1.f,0.f,0.0001f,a) || a.yaw!=9000 || a.health!=1 || a.position[2]!=300) return 3;
    if(pose(std::numeric_limits<float>::quiet_NaN(),0,0,1,1,1,a)) return 4;
    std::vector<AgentState> retired; auto rm=[&](const AgentState& state){retired.push_back(state);};
    if(!slots.assign(33,a,rm) || a.id!=1) return 5;
    AgentState dead=a; dead.life=AgentLife::dead; dead.health=0;
    if(!slots.assign(33,dead,rm) || dead.id!=1 || !retired.empty()) return 6;
    AgentState live=a; if(!slots.assign(33,live,rm) || live.id!=2 || retired.size()!=1 || retired[0].life!=AgentLife::retired) return 7;
    slots.remove(33,rm); if(!slots.assign(33,live,rm) || live.id!=3 || slots.slots.size()!=1) return 8;
    AgentState wrong=live; wrong.level=8; wrong.id=4; AgentState absent=live; absent.life=AgentLife::retired;
    QuestState q; q.id=3; q.task=qname; q.phase=QuestPhase::active; q.objectives={QuestPhase::completed,QuestPhase::active,QuestPhase::failed};
    std::map<StoryKey,std::string> names{{story_key(wrong),"wrong_level"}};
    auto rows=panel(false,{wrong,absent,live},{q},7,sections,tasks,names,{1,0,3},0);
    if(rows.size()!=5 || rows[1]!="Observed: Stalkers 0  Mutants 1  Hostile 1" || rows[2].find("dog_weak #3  hostile  1%  0 m")==std::string::npos || rows.back()!="survey: active [+ox]") return 9;
    names[story_key(live)]="host_story"; rows=panel(false,{live},{},7,sections,tasks,names,{0,0,0},0);
    if(rows[2].find("host_story")==std::string::npos) return 10;
    AgentState duplicate=live; duplicate.id=17;
    rows=panel(false,{duplicate,live},{},7,sections,tasks,names,{0,0,0},0);
    if(rows[2].find("host_story")!=std::string::npos || rows[3].find("host_story")!=std::string::npos) return 11;
    duplicate.life=AgentLife::retired; rows=panel(false,{duplicate,live},{},7,sections,tasks,names,{0,0,0},0);
    if(rows[2].find("host_story")==std::string::npos) return 12;
    rows=panel(false,{},{},7,sections,tasks,names,{0,0,0},0);
    if(rows.size()!=2 || rows.back().find("No host records received")==std::string::npos) return 13;
    SnapshotSlot<Lines> display;
    if(display.load()) return 14;
    display.store(std::make_shared<const Lines>(rows));
    const auto frame=display.load();
    display.store(std::make_shared<const Lines>());
    if(!frame || *frame!=rows || !display.load()->empty()) return 15;
    display.store({});
    if(display.load() || *frame!=rows) return 16;
    return 0;
}
