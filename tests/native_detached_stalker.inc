#include "detached_stalker.hpp"
class CActor;extern CActor* g_actor;
static bool exercise_detached(const CGameGraph& graph,const oxrmp::host_stalker::Record& row){
    using namespace oxrmp;
    auto* previous_actor=g_actor;
    registry_origin::Scope scope{{{3,4},{1,2}}, {5,6},
        {83,campaign_level_id("openxray16:fixture"),55,256,2}};
    registry_origin::Bound saved{scope,{3,12,8,AgentKind::stalker,CLSID_AI_STALKER,"test_stalker"}};
    detached_stalker::Permit permit{saved,7,0,9,512,"test_stalker",scope.world,4};
    auto make=[&](const auto& bound,const auto& r,const auto& ticket){return detached_stalker::prepare(graph,bound,r,ticket);};
    auto remote=make(saved,row,permit);if(!remote)return false;
    const auto* npc=remote->inspect(saved,permit.revision);
    if(!npc||npc->owner||npc->ID!=0xffff||npc->m_bOnline||npc->m_bALifeControl||
        npc->m_bDirectControl||npc->net_Ready||npc->net_Processed||!npc->children.empty()||!npc->client_data.empty()||
        npc->s_flags.is(M_SPAWN_OBJECT_LOCAL)||npc->s_flags.is(M_SPAWN_OBJECT_ASPLAYER)||
        npc->get_health()!=row.health||npc->o_Position.x!=row.x||npc->o_Position.y!=row.y||npc->o_Position.z!=row.z||
        npc->o_model!=row.body_yaw||npc->o_torso.yaw!=row.look_yaw||npc->o_torso.pitch!=row.look_pitch||
        npc->o_torso.roll!=row.look_roll||npc->m_tGraphID!=row.graph||npc->m_tNodeID!=row.node||
        npc->m_tClassID!=CLSID_AI_STALKER || remote->identity().origin.server!=row.entity)return false;
    if(remote->inspect(saved,permit.revision+1))return false;
    auto wrong=saved;wrong.origin.ordinal++;if(remote->inspect(wrong,permit.revision)||make(wrong,row,permit))return false;
    wrong=saved;wrong.scope.campaign[0]++;if(make(wrong,row,permit))return false;
    wrong=saved;wrong.scope.base.generation++;if(make(wrong,row,permit))return false;
    wrong=saved;wrong.scope.base.receipt++;if(make(wrong,row,permit))return false;
    wrong=saved;wrong.origin.kind=AgentKind::mutant;if(make(wrong,row,permit))return false;
    wrong=saved;wrong.origin.class_id=CLSID_AI_TRADER;auto alternate=permit;alternate.origin=wrong;
    if(make(wrong,row,alternate))return false;
    auto bad=row;bad.entity=9;if(make(saved,bad,permit))return false;
    alternate=permit;alternate.story_actor=row.entity;if(make(saved,row,alternate))return false;
    alternate=permit;alternate.guest_actor=row.entity;if(make(saved,row,alternate))return false;
    alternate=permit;alternate.section="other";if(make(saved,row,alternate))return false;
    alternate=permit;alternate.installed_world.spawn[1]++;if(make(saved,row,alternate))return false;
    alternate=permit;alternate.installed_level=2;if(make(saved,row,alternate))return false;
    auto select=[&](const char* sect){
        auto r=row;r.section={};std::copy(sect,sect+std::strlen(sect),r.section.begin());
        auto b=saved;b.origin.section=sect;auto ticket=permit;ticket.section=sect;ticket.origin=b;
        return make(b,r,ticket).has_value();};
    if(select("undefined_section")||select("wrong_native_class")||select("script_backed_stalker")||select("custom_data_section"))return false;
    bad=row;bad.source.graph_guid[0]++;if(make(saved,bad,permit))return false;
    bad=row;bad.source.level=99;if(make(saved,bad,permit))return false;
    bad=row;bad.graph=99;if(make(saved,bad,permit))return false;
    bad=row;bad.source.revision++;if(make(saved,bad,permit))return false;
    bad=row;bad.section.back()='x';if(make(saved,bad,permit))return false;
    bad=row;bad.x=std::numeric_limits<float>::infinity();if(make(saved,bad,permit))return false;
    bad=row;bad.node=512;if(make(saved,bad,permit))return false;
    remote->discard();return !remote->inspect(saved,permit.revision) && g_actor==previous_actor;
}
