#include "host_identity.hpp"
#include "dialogue_view.hpp"
#include <cstdio>
using namespace oxrmp;using namespace oxrmp::host_identity;
using Record=AgentState;
int main(){
 Record a;a.level=7;a.id=9;a.story=12;a.section=91;a.name="\xd0\x9b\xd0\xb8\xd1\x81";a.health=1000;a.position={10,0,500};
 auto key=campaign_view::story_key(a);std::vector<Local> locals{{135,key}};
 auto b=host_identity::bind(7,locals,std::vector<Record>{a});if(!name(b,135,key)||*name(b,135,key)!=a.name)return 1;
 auto wrong=a;wrong.section++;if(name(b,135,campaign_view::story_key(wrong)))return 2;
 auto dup=a;dup.id=15;dup.name="different";
 if(!host_identity::bind(7,locals,std::vector<Record>{a,dup}).empty()||!host_identity::bind(7,std::vector<Local>{{22,key},{135,key}},std::vector<Record>{a}).empty())return 3;
 if(!live_bind(7,locals,std::vector<Record>{a,dup},std::vector<Record>{a}).empty())return 8; // stale duplicate
 if(!live_bind(7,locals,std::vector<Record>{a},std::vector<Record>{dup}).empty())return 9; // replacement token not admitted
 dup.life=AgentLife::retired;if(host_identity::bind(7,locals,std::vector<Record>{dup,a}).size()!=1)return 4;
 a.story=UINT32_MAX;if(!host_identity::bind(7,std::vector<Local>{{9,campaign_view::story_key(a)}},std::vector<Record>{a}).empty())return 5;
 wrong.position[2]=-500;auto distant=a;distant.position[2]=4000;auto retired=a;retired.life=AgentLife::retired;auto other=a;other.level=3;
 auto marks=nearby_marks(7,std::vector<Record>{a,wrong,distant,retired,other},{0,1.8f,0},{0,0,1});
 if(marks.size()!=1||marks[0].id!=9||marks[0].at[2]!=5.f||marks[0].text!=a.name)return 6;
 const char cp[]={char(0xcb),char(0xe8),char(0xf1),0};if(dialogue_view::label(cp,true,64)!=a.name||dialogue_view::for_font(a.name,false,true)!=cp)return 7;
 // A corpse does not emit live motion. Its authoritative identity may
 // annotate only an equally dead, unique local story actor in Shared Campaign.
 Record corpse=a;corpse.story=12;corpse.life=AgentLife::dead;corpse.health=0;
 const std::vector<Record> body{corpse},no_motion;
 std::vector<Local> dead_local{{135,key,AgentLife::dead}};
 auto corpse_b=live_bind(7,dead_local,body,no_motion,true);
 if(!name(corpse_b,135,key,AgentLife::dead)||name(corpse_b,135,key,AgentLife::alive))return 10;
 if(!live_bind(7,locals,body,no_motion,true).empty()||!live_bind(7,dead_local,body,no_motion).empty())return 11;
 auto other_body=corpse;other_body.id+=1;
 if(!live_bind(7,dead_local,std::vector<Record>{corpse,other_body},no_motion,true).empty())return 12;
 // A delayed live pose for a now-dead/retired NPC must not paint a second marker.
 auto stale=corpse;stale.life=AgentLife::alive;stale.health=1000;
 auto bodies=nearby_marks(7,std::vector<Record>{stale},{0,.4f,0},{0,0,1},&body);
 if(bodies.size()!=1||bodies[0].life!=AgentLife::dead||bodies[0].health||bodies[0].text!=corpse.name||bodies[0].at[1]>.6f)return 13;
 auto removed=body;removed[0].life=AgentLife::retired;
 if(!nearby_marks(7,std::vector<Record>{stale},{0,.4f,0},{0,0,1},&removed).empty()||
    !live_bind(7,dead_local,removed,no_motion,true).empty())return 14;
 auto twin=corpse;twin.section++;twin.id++;
 auto matching=corpse_b;host_identity::unique_stories(matching,7,dead_local,std::vector<Record>{corpse,twin});if(!matching.empty())return 15;
 auto two_locals=dead_local;two_locals.push_back({136,campaign_view::story_key(twin),AgentLife::dead});
 matching=corpse_b;host_identity::unique_stories(matching,7,two_locals,body);if(!matching.empty())return 16;
 matching=corpse_b;host_identity::unique_stories(matching,7,dead_local,body);if(matching.size()!=1)return 17;
 // Six closer stock-labelled NPCs must not starve two host-only labels.
 std::vector<Record> crowd;std::set<std::uint64_t> native;
 for(unsigned i=1;i<=8;++i){auto row=stale;row.id=i;row.position={0,0,int(i*100)};crowd.push_back(row);if(i<=6)native.insert(i);}
 const auto host_only=nearby_marks(7,crowd,{0,1.8f,0},{0,0,1},&crowd,native);
 if(host_only.size()!=2||host_only[0].id!=7||host_only[1].id!=8)return 18;
 std::puts("host labels: bilingual font, exact-level unique keys, recycled/ambiguous/absent IDs and visible host coordinates passed");return 0;
}
