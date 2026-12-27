// Actual stock CObjectList + dormant real CGameObjects using the pinned
// detached stock constructor. No stock Game, CActor admission, or retail scene.
#include "StdAfx.h"
#include "GameObject.h"
#include "xrEngine/xr_object_list.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrCore/Threading/TaskManager.hpp"
#include "xrCore/net_utils.h"
#include <cstdio>
#include <atomic>
#include <thread>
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
        CObjectList list;Dormant story,participant,second,third,fourth,collision,ordinary;
        story.setID(0);story.setReady(true);story.setLocal(true);
        participant.setID(24);collision.setID(24);ordinary.setID(25);second.setID(26);third.setID(27);fourth.setID(28);
        list.net_Register(&story);list.net_Register(&collision);
        CHECK(list.net_Find(0)==&story&&list.net_Find(24)==&collision);
        CHECK(list.OXRMP_HostParticipantsMatch(nullptr,0)&&!list.OXRMP_CanRegisterHostParticipantID(24)&&list.OXRMP_CanRegisterHostParticipantID(26));
        CHECK(!list.OXRMP_RegisterHostParticipant(&participant)&&list.net_Find(24)==&collision);
        list.net_Unregister(&collision);
        participant.setReady(true);CHECK(!list.OXRMP_RegisterHostParticipant(&participant));participant.setReady(false);
        CHECK(list.OXRMP_CanRegisterHostParticipantID(24)&&list.OXRMP_RegisterHostParticipant(&participant));
        const IGameObject* one[]{&participant};CHECK(list.OXRMP_HostParticipantsMatch(one,1)&&!list.OXRMP_HostParticipantsMatch(nullptr,0));
        CHECK(list.OXRMP_ExactHostParticipant(&participant)&&list.OXRMP_HasHostParticipantRow()&&list.OXRMP_IsHostParticipantID(24));
        CHECK(!list.net_Find(24)&&list.net_Find(0)==&story&&!list.OXRMP_ExactHostParticipant(&collision));
        CHECK(!list.OXRMP_RegisterHostParticipant(&collision)&&!list.OXRMP_RegisterHostParticipant(&participant)&&
              !list.OXRMP_UnregisterHostParticipant(&collision));
        CHECK(list.OXRMP_RegisterHostParticipant(&second)&&list.OXRMP_RegisterHostParticipant(&third));
        CHECK(list.OXRMP_ExactHostParticipant(&second)&&list.OXRMP_ExactHostParticipant(&third)&&
              list.OXRMP_IsHostParticipantID(26)&&list.OXRMP_IsHostParticipantID(27)&&!list.net_Find(26)&&!list.net_Find(27));
        CHECK(!list.OXRMP_RegisterHostParticipant(&fourth)&&list.o_count()==0&&list.net_Find(0)==&story);
        const IGameObject* all[]{&third,&participant,&second};const IGameObject* duplicate[]{&participant,&participant,&third};
        const IGameObject* substituted[]{&collision,&second,&third};
        CHECK(list.OXRMP_HostParticipantsMatch(all,3)&&!list.OXRMP_HostParticipantsMatch(one,1)&&
            !list.OXRMP_HostParticipantsMatch(duplicate,3)&&!list.OXRMP_HostParticipantsMatch(substituted,3)&&!list.OXRMP_CanRegisterHostParticipantID(28));
        bool foreign_result=true;
        std::thread foreign([&]{foreign_result=list.OXRMP_HostParticipantsMatch(all,3)||list.OXRMP_CanRegisterHostParticipantID(28)||list.OXRMP_UnregisterHostParticipant(&second);});
        foreign.join();CHECK(!foreign_result&&list.OXRMP_ExactHostParticipant(&second));
        // Unlike the empty serverless guest role, unrelated host scene rows
        // continue ordinary native registration and removal during the lease.
        list.net_Register(&ordinary);CHECK(list.net_Find(25)==&ordinary);
        // Existing stock list import skips the private row but still reads
        // the next ordinary row in exactly the same local fixture packet.
        NET_Packet packet;packet.w_u16(24);packet.w_u8(1);packet.w_u8(77);
        packet.w_u16(26);packet.w_u8(1);packet.w_u8(78);
        packet.w_u16(27);packet.w_u8(1);packet.w_u8(79);
        packet.w_u16(25);packet.w_u8(1);packet.w_u8(99);packet.read_start();list.net_Import(&packet);
        CHECK(packet.r_eof()&&!participant.imports&&!second.imports&&!third.imports&&ordinary.imports==1&&ordinary.imported==99);
        list.net_Unregister(&ordinary);
        CHECK(!list.net_Find(25)&&list.OXRMP_ExactHostParticipant(&participant));
        CHECK(list.OXRMP_UnregisterHostParticipant(&second));
        CHECK(list.OXRMP_HasHostParticipantRow()&&!list.OXRMP_IsHostParticipantID(26)&&!list.net_Find(26)&&
              list.OXRMP_ExactHostParticipant(&participant)&&list.OXRMP_ExactHostParticipant(&third));
        const IGameObject* after[]{&participant,&third};
        CHECK(list.OXRMP_HostParticipantsMatch(after,2)&&!list.OXRMP_HostParticipantsMatch(all,3)&&list.OXRMP_CanRegisterHostParticipantID(28));
        CHECK(list.OXRMP_RegisterHostParticipant(&fourth)&&list.OXRMP_ExactHostParticipant(&fourth)&&!list.net_Find(28));
        const IGameObject* replacement[]{&participant,&third,&fourth};CHECK(list.OXRMP_HostParticipantsMatch(replacement,3));
        // Repeated same-ID map ownership transitions with a concurrent
        // ordinary lookup. The private pointer must never escape, even
        // if its old ID marker disappears before the reader returns.
        std::atomic<bool> stop{false},leak{false};std::atomic<unsigned> samples{0};
        std::thread reader([&]{
            while(!stop.load()){
                if(list.net_Find(24)||list.net_Find(0)!=&story)leak.store(true);
                samples.fetch_add(1);
            }
        });
        while(!samples.load())std::this_thread::yield();
        bool roundtrip=true;
        for(unsigned n=0;n<128&&roundtrip;++n)
            roundtrip=list.OXRMP_UnregisterHostParticipant(&participant)&&list.OXRMP_RegisterHostParticipant(&participant);
        stop.store(true);reader.join();
        CHECK(roundtrip&&!leak.load()&&samples.load()>0&&list.OXRMP_ExactHostParticipant(&participant)&&
              list.OXRMP_ExactHostParticipant(&third)&&list.OXRMP_ExactHostParticipant(&fourth));
        CHECK(list.OXRMP_UnregisterHostParticipant(&participant)&&list.OXRMP_UnregisterHostParticipant(&third)&&
              list.OXRMP_UnregisterHostParticipant(&fourth));
        CHECK(!list.OXRMP_HasHostParticipantRow()&&!list.net_Find(24)&&!list.net_Find(27)&&!list.net_Find(28)&&list.net_Find(0)==&story);
        list.net_Register(&collision);CHECK(list.net_Find(24)==&collision&&!list.OXRMP_ExactHostParticipant(&participant));
        list.net_Unregister(&collision);list.net_Unregister(&story);
    }
    CHECK(persistent.SpatialSpace.Stats.ObjectCount==0);
    g_pGamePersistent=nullptr;TaskScheduler.reset();
    std::puts("three independent native protected map rows and atomic hidden lookup; no gameplay Ready");return 0;
}
int main(){Memory._initialize();const auto ret=run();TaskScheduler.reset();Memory._destroy();return ret;}
