// Links the real pinned CSE constructor, stock update writer and xrGame.
// No game assets, native registry attach, ALife simulator or gameplay scripts.
#include "StdAfx.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "object_factory.h"
#include "xrServer.h"
#include "xrMessages.h"
#include "host_stalker_projection.hpp"
#include "host_agent_source.hpp"
#include "host_ground_source.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "native_detached_stalker.inc"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <limits>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
namespace {
#include "native_stalker_graph_fixture.inc"
// Only the sacrificial stock base writer gets a synthetic STATE payload: the
// stock full stalker STATE writer requires a running AI brain. Not a game load.
struct ScratchStalker final:CSE_ALifeHumanStalker {
    ScratchStalker():CSE_ALifeHumanStalker("test_stalker"){}
    void STATE_Write(NET_Packet& p) override{p.w_u8(77);}
};
}
int main(){
    Memory._initialize();
    static char params[]="";Core.Params=params;
    GEnv.isDedicatedServer=true;
    int result=0;
    {
        static char ini[]=
            "[test_stalker]\nclass = AI_STL\nmax_item_mass = 35\nef_creature_type = 1\n"
            "going_speed = 2\nterrain = 0,0,0,0\nMaxHealthValue = 1\neye_range = 40\n"
            "[medkit]\nclass=II_MEDKI\ninv_weight=.3\ncost=150\n"
            "[monsters_common]\nstay_after_death_time_interval = 1\n"
            "[script]\ncurrent_server_entity_version = 1\n"
            "[wrong_native_class]:test_stalker\nclass = AI_TRADE\n"
            "[script_backed_stalker]:test_stalker\nclass = AI_STL_S\n"
            "[custom_data_section]:test_stalker\ncustom_data = not_a_file\n";
        IReader reader(ini,sizeof(ini)-1);CInifile cfg(&reader);pSettings=&cfg;
        // The class catalog itself is real. No script registrations are needed
        // for the built-in AI_STL class; no editor-property assets are requested.
        g_object_factory=xr_new<CObjectFactory>();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        {
            CSE_ALifeHumanStalker npc("test_stalker");
            xrClientData host,other;host.net_Accepted=TRUE;
            npc.ID=12;npc.ID_Parent=0xffff;npc.ID_Phantom=0xffff;npc.owner=&host;
            npc.m_bOnline=true;npc.m_tGraphID=3;npc.m_tNodeID=42;npc.set_health(.625f);
            npc.o_Position.set(1.25f,22.5f,-3.0f);npc.o_model=.25f;npc.o_torso.yaw=.75f;npc.o_torso.pitch=-.5f;npc.o_torso.roll=.125f;
            npc.client_data={13,21,34};npc.s_flags.assign(0);npc.net_Processed=false;
            npc.timestamp=100;npc.flags=0;
            CMemoryWriter bytes;graph_fixture(bytes);IReader graph_reader(bytes.pointer(),bytes.size());
            CGameGraph graph(graph_reader);
            RegistryFixture registry{&host,&npc};
            // The very same shared-campaign source check used before publishing
            // this native CSE's corresponding ready CGameObject to the party.
            using HostSource=oxrmp::campaign_native::HostAgentSource;
            auto current=[&](const IClient* owner,const CSE_ALifeDynamicObject* registered,
                const char* level="fixture",bool stalker=true){return HostSource::matches(
                    &npc,owner,registered,graph,npc.ID,"test_stalker",npc.m_story_id,stalker,level);};
            if(!current(&host,&npc)||current(&other,&npc)||current(&host,nullptr)||current(&host,&npc,"other")||
               current(&host,&npc,"fixture",false))result=19;
            npc.s_flags.set(M_SPAWN_OBJECT_PHANTOM,TRUE);if(current(&host,&npc))result=20;npc.s_flags.set(M_SPAWN_OBJECT_PHANTOM,FALSE);
            npc.m_bALifeControl=false;
            if(current(&host,&npc)||!current(&host,nullptr))result=21;
            const auto story=npc.m_story_id;npc.m_story_id=42;if(current(&host,nullptr))result=22;npc.m_story_id=story;
            npc.m_bALifeControl=true;
            CSE_ALifeItem supply("medkit");supply.ID=19;supply.ID_Parent=UINT16_MAX;supply.owner=&host;
            supply.m_bOnline=true;supply.m_tGraphID=3;supply.s_flags.assign(0);
            auto loose=[&](const IClient* who,const CSE_ALifeDynamicObject* registered,const char* section="medkit"){
                return oxrmp::campaign_native::host_world_row(&supply,who,registered,graph,19,section,INVALID_STORY_ID,"fixture");};
            if(!loose(&host,&supply)||loose(&other,&supply)||loose(&host,&npc)||loose(&host,&supply,"bandage"))result=23;
            supply.ID_Parent=12;if(loose(&host,&supply))result=24;supply.ID_Parent=UINT16_MAX;
            supply.m_story_id=1;if(loose(&host,&supply))result=25;supply.m_story_id=INVALID_STORY_ID;
            supply.m_bOnline=false;if(loose(&host,&supply))result=26;
            // The exact CSE child must be in the actual owning parent's
            // children list once. A local pickup hook cannot manufacture it.
            supply.m_bOnline=true;
            using oxrmp::ground_native::server_custody;
            if(!server_custody(supply,host,&supply,nullptr,19,"medkit",UINT16_MAX))result=27;
            supply.ID_Parent=npc.ID;
            if(server_custody(supply,host,&supply,&npc,19,"medkit",npc.ID))result=28;
            npc.children.push_back(19);
            if(!server_custody(supply,host,&supply,&npc,19,"medkit",npc.ID)||server_custody(supply,other,&supply,&npc,19,"medkit",npc.ID))result=29;
            npc.children.push_back(19);if(server_custody(supply,host,&supply,&npc,19,"medkit",npc.ID))result=30;
            npc.children.pop_back();npc.children.pop_back();
            supply.ID_Parent=UINT16_MAX; // exact inverse, same native item
            if(!server_custody(supply,host,&supply,nullptr,19,"medkit",UINT16_MAX))result=31;
            using namespace oxrmp::host_stalker;
            Context c{83,7,{1,2},4};
            auto get=[&](const xrClientData* owner,const CSE_Abstract* registered,unsigned level){
                return detail::project(npc,owner,registered,c,level);};
            const auto payload=npc.client_data;const auto children=npc.children;auto* mem=npc.client_data.data();
            auto out=detail::checked(registry,graph,npc,c);
            if(!out||out->entity!=12||out->graph!=3||out->node!=42||out->health!=.625f||
               out->x!=1.25f||out->y!=22.5f||out->z!=-3.f||out->body_yaw!=.25f||
               out->look_yaw!=.75f||out->look_pitch!=-.5f||out->look_roll!=.125f||
               std::string(out->section.data())!="test_stalker")result=1;
            if(get(&other,&npc,4)||get(nullptr,&npc,4)||get(&host,nullptr,4)||get(&host,&npc,5))result=2;
            host.net_Accepted=FALSE;if(detail::checked(registry,graph,npc,c))result=15;host.net_Accepted=TRUE;
            npc.m_tGraphID=4;if(detail::checked(registry,graph,npc,c))result=16;npc.m_tGraphID=3;
            auto invalid=c;invalid.graph_guid[0]++;if(detail::checked(registry,graph,npc,invalid))result=4;
            invalid=c;invalid.epoch=0;if(detail::checked(registry,graph,npc,invalid))result=5;
            invalid=c;invalid.revision=0;if(detail::checked(registry,graph,npc,invalid))result=6;
            for(u16 flag:{u16(M_SPAWN_OBJECT_ASPLAYER),u16(M_SPAWN_OBJECT_PHANTOM)}){
                npc.s_flags.set(flag,true);if(detail::checked(registry,graph,npc,c))result=7;npc.s_flags.set(flag,false);
            }
            npc.m_bOnline=false;if(detail::checked(registry,graph,npc,c))result=8;npc.m_bOnline=true;
            npc.ID_Parent=2;if(detail::checked(registry,graph,npc,c))result=9;npc.ID_Parent=0xffff;
            npc.o_Position.x=std::numeric_limits<float>::quiet_NaN();
            if(detail::checked(registry,graph,npc,c))result=10;
            npc.o_Position.x=1.25f;
            // Real stock UPDATE_Write, in memory only. Compare the native
            // positional fields and torso orientation to the *owned* record.
            NET_Packet update;update.w_begin(0);npc.UPDATE_Write(update);
            // The real stock CSE begins with health, not a commerce prefix.
            u16 type=UINT16_MAX;update.r_begin(type);
            if(type!=0||update.r_float()!=npc.get_health()||update.r_u32()!=npc.timestamp)result=18;
            if(!out)result=11;
            else{
                const float expected[]{out->x,out->y,out->z,out->body_yaw,out->look_yaw,out->look_pitch,out->look_roll};
                const auto* start=reinterpret_cast<const u8*>(expected);
                if(std::search(update.B.data,update.B.data+update.B.count,start,start+sizeof(expected))==update.B.data+update.B.count)result=12;
            }
            if(npc.owner!=&host||host.owner||other.owner||npc.client_data!=payload||npc.client_data.data()!=mem||
                npc.s_flags.get()!=0||npc.net_Processed||npc.children!=children||registry.member!=&npc||registry.host!=&host)result=3;
            ScratchStalker scratch;scratch.ID=90;scratch.s_flags.assign(0);scratch.client_data={13,21,34};
            NET_Packet probe;scratch.Spawn_Write(probe,FALSE);
            if(!scratch.s_flags.is(M_SPAWN_VERSION)||!probe.B.count)result=13;
            // Returned record did not copy/alias either actor's private client_data.
            npc.s_name="renamed";npc.o_Position.x=999;
            if(out && !exercise_detached(graph,*out))result=17;
            if(out && (std::string(out->section.data())!="test_stalker"||out->x!=1.25f))result=14;
        }
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);pSettings=nullptr;
    }
    Memory._destroy();
    if(!result)std::cout<<"NATIVE_HOST_STALKER_PROJECTION_OK\nNATIVE_PUBLIC_GROUND_CSE_REGISTRY_OK\nNATIVE_STOCK_OWNERSHIP_CUSTODY_OK\nNATIVE_DETACHED_STALKER_PREFLIGHT_OK\n";
    return result;
}
