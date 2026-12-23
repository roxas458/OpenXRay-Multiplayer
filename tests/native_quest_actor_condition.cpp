// Detached real native objects; not a spawned game actor or a successful join.
#include "StdAfx.h"
#include "quest_actor_stock.hpp"
#include "Inventory.h"
#include "quest_actor_member.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "xrServerEntities/clsid_game.h"
#include "object_factory.h"
#include "xrUICore/XML/xrUIXmlParser.h"
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
#include <cstdio>
namespace q=oxrmp::quest_actor_condition;
namespace {
// Expose only stock XML loading for this detached, in-memory fixture.
struct LoadNode : CPhraseDialog {
    void add(CUIXml& in){AddPhrase(&in,in.GetRoot(),"1","");}
};
int check(){
 char data[]="[inventory]\nmax_weight = 100\nslots_count = 0\n[deathmatch_team0]\npistols = p\nshotgun = s\nassault = a\nsniper_rifles = r\nheavy_weapons = h\n"
 "[actor_fixture]\nclass = O_ACTOR\nmax_item_mass = 35\nef_creature_type = 1\n"
 "[medkit]\nclass = II_MEDKI\ninv_weight = 0.3\ncost = 300\n";
 IReader in(data,sizeof(data)-1);CInifile cfg(&in,"");pSettings=&cfg;
 struct SettingsReset{~SettingsReset(){pSettings=nullptr;}}reset;
 CDialogScriptHelper dialog,phrase;
 const auto flags=[&](){return q::dependencies(&dialog,&phrase);};
 if(flags()!=0u||q::result(flags(),1u).can_run_stock_turn_in())return 1;
 phrase.AddPrecondition("fixture_predicate_never_called");if(flags()!=1u)return 2;
 dialog.AddGiveInfo("fixture_info_not_written");if(flags()!=17u||q::result(flags(),1u).stock!=q::Stock::global_and_script)return 3;
 phrase.AddAction("never_called");phrase.AddHasInfo("has");phrase.AddDontHasInfo("not");
 dialog.AddDisableInfo("disable");dialog.SetScriptText("never_called_text");
 if(flags()!=127u||q::dependencies(nullptr,&phrase))return 4;
 // Exact stock graph: loaded membership, unknown node and bounded flags. No
 // game files, Lua initialization or fake speaker / g_actor are needed.
 {
    CPhraseDialog graph;
    CUIXml xml;LoadNode builder;
    if(!xml.Set("<phrase><text>hi</text><script_text>never_called_dynamic_text</script_text></phrase>",false)||
       !builder.start_load_shared("quest_condition_xml"))return 13;
    builder.add(xml);builder.finish_load_shared();
    CPhraseDialog loaded;
    if(loaded.start_load_shared("quest_condition_xml")||q::graph_dependencies(&loaded,"1")!=64u)return 14;
    if(q::graph_dependencies(&graph,"0")||!graph.start_load_shared("quest_condition_fixture"))return 10;
    auto* root=graph.AddPhrase("hello","0","",0);root->GetScriptHelper()->AddHasInfo("has");
    if(q::graph_dependencies(&graph,"0"))return 11;
    graph.get_sd()->m_ScriptDialogHelper.AddAction("never_called");graph.finish_load_shared();
    if(q::graph_dependencies(&graph,"0")!=6u||q::graph_dependencies(&graph,"not_present"))return 12;
 }
 CPhraseDialog::DeleteSharedData();
 // The detached server fixture uses genuine engine entities and its stock
 // catalog, not graph registration, a live CActor, admission or a stock task.
 struct Catalog {
     Catalog(){g_object_factory=xr_new<CObjectFactory>();
#ifndef MASTER_GOLD
         ++fp_data.counter; // fixture has no editor property asset tree
#endif
     }
     ~Catalog(){
#ifndef MASTER_GOLD
         --fp_data.counter;
#endif
         xr_delete(g_object_factory);
     }
 }catalog;
 CInventory empty_host,empty_member;
 if(empty_host.GetItemFromInventory("medkit")||empty_member.GetItemFromInventory("medkit"))return 5;
 CSE_ALifeCreatureActor host("actor_fixture"),member("actor_fixture");
 CSE_ALifeItem med("medkit");host.ID=0;member.ID=23;med.ID=31;med.ID_Parent=member.ID;
 member.children.push_back(med.ID);
 if(med.m_tClassID!=CLSID_IITEM_MEDKIT||xr_strcmp(med.s_name.c_str(),"medkit")||
    med.ID_Parent!=member.ID||!q::distinct_children(&host,&member)||!host.children.empty()||
    member.children.size()!=1||member.children.front()!=med.ID)return 6;
 // Simulate inconsistent separately-owned native records, not an item transfer.
 host.children.push_back(med.ID);if(q::distinct_children(&host,&member))return 7;
 host.children.clear();member.children.push_back(med.ID);if(q::distinct_children(&host,&member))return 8;
 member.children.pop_back();
 if(!q::distinct_children(&host,&member)||q::distinct_children(&member,&member)||
    q::result(flags(),{}).item!=q::Item::unbound||q::result(flags(),{}).can_run_stock_turn_in())return 9;
 return 0;
}
}
int main(){
 Memory._initialize();static char params[]="";Core.Params=params;GEnv.isDedicatedServer=true;
 const int rc=check();Memory._destroy();
 if(!rc)std::puts("CoP stock phrase flags and detached distinct CSE actor/medkit ownership; no guest lease, script or reward");
 return rc;
}
