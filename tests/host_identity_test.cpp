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
 std::puts("host labels: bilingual font, exact-level unique keys, recycled/ambiguous/absent IDs and visible host coordinates passed");return 0;
}
