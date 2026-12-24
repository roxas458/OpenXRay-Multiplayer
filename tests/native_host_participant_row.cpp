// Actual stock CObjectList + two dormant real CGameObjects using the pinned
// detached stock constructor. No stock Game, CActor admission, or retail scene.
#include "StdAfx.h"
#include "GameObject.h"
#include "xrEngine/xr_object_list.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrCore/Threading/TaskManager.hpp"
#include "xrCore/net_utils.h"
#include <cstdio>
IGame_Persistent::IGame_Persistent():pEnvironment(nullptr),m_pGShaderConstants(nullptr){}
IGame_Persistent::~IGame_Persistent()=default;
namespace {class Dormant final:public CGameObject{
public:
    Dormant():CGameObject(true){}
    unsigned imports{};u8 imported{};
    void net_Import(NET_Packet& p)override{++imports;imported=p.r_u8();}
};}
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native host row line %d: %s\n",__LINE__,#x);return 1;}}while(false)
int run(){
    TaskScheduler=xr_make_unique<TaskManager>();
    IGame_Persistent persistent;g_pGamePersistent=&persistent;
    {
        CObjectList list;Dormant story,participant,collision,ordinary;
        story.setID(0);story.setReady(true);story.setLocal(true);
        participant.setID(24);collision.setID(24);ordinary.setID(25);
        list.net_Register(&story);list.net_Register(&collision);
        CHECK(list.net_Find(0)==&story&&list.net_Find(24)==&collision);
        CHECK(!list.OXRMP_RegisterHostParticipant(&participant)&&list.net_Find(24)==&collision);
        list.net_Unregister(&collision);
        participant.setReady(true);CHECK(!list.OXRMP_RegisterHostParticipant(&participant));participant.setReady(false);
        CHECK(list.OXRMP_RegisterHostParticipant(&participant));
        CHECK(list.OXRMP_ExactHostParticipant(&participant)&&list.OXRMP_HasHostParticipantRow()&&list.OXRMP_IsHostParticipantID(24));
        CHECK(!list.net_Find(24)&&list.net_Find(0)==&story&&!list.OXRMP_ExactHostParticipant(&collision));
        CHECK(!list.OXRMP_RegisterHostParticipant(&ordinary)&&!list.OXRMP_UnregisterHostParticipant(&collision));
        // Unlike the empty serverless guest role, unrelated host scene rows
        // continue ordinary native registration and removal during the lease.
        list.net_Register(&ordinary);CHECK(list.net_Find(25)==&ordinary);
        // Existing stock list import skips the private row but still reads
        // the next ordinary row in exactly the same local fixture packet.
        NET_Packet packet;packet.w_u16(24);packet.w_u8(1);packet.w_u8(77);
        packet.w_u16(25);packet.w_u8(1);packet.w_u8(99);packet.read_start();list.net_Import(&packet);
        CHECK(packet.r_eof()&&!participant.imports&&ordinary.imports==1&&ordinary.imported==99);
        list.net_Unregister(&ordinary);
        CHECK(!list.net_Find(25)&&list.OXRMP_ExactHostParticipant(&participant));
        CHECK(list.OXRMP_UnregisterHostParticipant(&participant));
        CHECK(!list.OXRMP_HasHostParticipantRow()&&!list.net_Find(24)&&list.net_Find(0)==&story);
        list.net_Register(&collision);CHECK(list.net_Find(24)==&collision&&!list.OXRMP_ExactHostParticipant(&participant));
        list.net_Unregister(&collision);list.net_Unregister(&story);
    }
    CHECK(persistent.SpatialSpace.Stats.ObjectCount==0);
    g_pGamePersistent=nullptr;TaskScheduler.reset();
    std::puts("native exact selective host map ownership and teardown; no gameplay Ready");return 0;
}
int main(){Memory._initialize();const auto ret=run();TaskScheduler.reset();Memory._destroy();return ret;}
