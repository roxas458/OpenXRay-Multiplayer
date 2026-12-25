// Cold native lifecycle: actual CActor, CInventory, local supplies, host CSE
// registry/ID allocator and gate. No retail data or unverified packet route.
#include "StdAfx.h"
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "managed_stock_ruck.hpp"
#include "xrEngine/IGame_Persistent.h"
#include "xrSound/Sound.h"
#include <cstdio>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
IGame_Persistent::IGame_Persistent():pEnvironment(nullptr),m_pGShaderConstants(nullptr){}
IGame_Persistent::~IGame_Persistent()=default;
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native managed stock supplies %d: %s\n",__LINE__,#x);return 1;}}while(false)
// Cold xrServer compressor constructor asks for game mode. No live Level is installed.
bool IsGameTypeSingle() noexcept {
    if(!GEnv.isDedicatedServer||g_pGameLevel||g_actor||g_ai_space||GEnv.ScriptEngine)std::abort();
    return true;
}
namespace {
struct InventoryAccess:CInventory {static auto owner_field(){return &InventoryAccess::m_pOwner;}};
}
namespace oxrmp::native_guest {
class StockRuckColdRegistry final:public xrServer{
public:
    StockRuckColdRegistry(){game=nullptr;SV_Client=nullptr;}
    bool insert(CSE_Abstract& e){e.ID=PerformIDgen(UINT16_MAX);return e.ID!=UINT16_MAX&&entities.emplace(e.ID,&e).second;}
    void erase(CSE_Abstract& e){if(ID_to_entity(e.ID)!=&e)std::abort();entities.erase(e.ID);FreeID(e.ID,0);e.ID=UINT16_MAX;}
};
}
namespace oxrmp::native_guest {
// Existing opt-in build's private cold-fixture friendship, separate executable.
class HostBodyColdFixture final:public CActor {
public:
    HostBodyColdFixture():CActor(true){}
    int exercise(){
        StockRuckColdRegistry server;xrClientData local,guest;CSE_ALifeCreatureActor story("actor"),remote("actor");
        story.init();remote.init();CHECK(server.insert(story)&&server.insert(remote)&&!story.ID&&remote.ID);
        guest.ID.set(81);remote.owner=&guest;guest.owner=&remote;remote.m_dwMoney=0;remote.set_health(.75f);
        CLS_ID=CLSID_OBJECT_ACTOR;setID(remote.ID);CHECK(CEntity::_construct()==static_cast<IFactoryObject*>(this));
        auto& inv=inventory();inv.*InventoryAccess::owner_field()=this;m_money=0;SetfHealth(.75f);
        lifetime::Owner book,client,birth;int base{},level{};native_guest_lifecycle::Gate gate;
        CHECK(gate.install({&server,&base,&level,&local,&story,story.ID},book.mark(),this,[](void*,auto){return false;}));
        auto ct=gate.track_candidate(book.mark(),&guest,client.mark());CHECK(ct);
        auto rt=gate.track_row(book.mark(),*ct,remote.ID,&remote,birth.mark());CHECK(rt);
        auto put=[&](auto& e,const auto& mark,auto& ticket){
            if(!server.insert(e))return false;
            ticket=gate.track_child(book.mark(),*rt,e.ID,static_cast<CSE_Abstract*>(&e),mark);if(!ticket){server.erase(e);return false;}return true;
        };
        auto exact=[&](const auto& e){return server.ID_to_entity(e.ID)==&e&&gate.exclude_connect(&server,e.ID,static_cast<const CSE_Abstract*>(&e));};
        auto inverse=[&](auto& e,const auto& ticket){if(!exact(e))return false;server.erase(e);return gate.untrack_child(book.mark(),ticket);};
        auto profile=personal::managed_starter();profile.health=750;profile.money=237u;
        managed_supply::StockRuck custody(*this,remote,guest,m_money);
        CHECK(custody.prepare(profile)&&custody.link(put,inverse));
        bool ok=custody.shape(remote)&&custody.local_shape(*this)&&inv.m_all.size()==4&&inv.m_ruck.size()==4&&remote.children.size()==4&&
            get_money()==237&&remote.m_dwMoney==237&&!gate.untrack_row(book.mark(),*rt);
        auto before=custody.capture(exact);ok&=before&&*before==profile;
        SetfHealth(.0001f);remote.set_health(.001f);auto tiny=custody.capture(exact);ok&=tiny&&tiny->health==1;
        remote.set_health(0.f);ok&=!custody.capture(exact);SetfHealth(0.f);ok&=!custody.capture(exact);
        SetfHealth(.0025f);remote.set_health(.003f);auto half=custody.capture(exact);ok&=half&&half->health==3;
        SetfHealth(.002f);remote.set_health(.001f);ok&=!custody.capture(exact);
        SetfHealth(.75f);remote.set_health(.75f);
        remote.m_dwMoney=238;ok&=!custody.capture(exact);remote.m_dwMoney=237;
        if(!remote.children.empty()){auto* e=server.ID_to_entity(remote.children.front());CHECK(e);
            e->ID_Parent=story.ID;ok&=!custody.capture(exact);e->ID_Parent=remote.ID;
            ok&=gate.exclude_connect(&server,e->ID,e);}
        auto stale=custody.capture([](const auto&){return false;});ok&=!stale;
        // A checkout really changes both native ownership directions, but is
        // not an ordinary, visible stock drop. Only the exact receipt undoes it.
        const auto all=inv.m_all,ruck=inv.m_ruck;const auto children=remote.children;
        CInventoryItem* unit=ruck.at(1);const auto id=children.at(1);
        auto* entity=server.ID_to_entity(id);CHECK(entity&&unit&&profile.items.size()>1);
        const auto row=profile.items[1];CHECK(row.kind==personal::Kind::bandage&&row.count==2);
        ok&=!custody.begin_withdrawal(row.id,personal::Kind::bread,exact);
        auto held=custody.begin_withdrawal(row.id,row.kind,exact);CHECK(held);
        ok&=custody.shape(remote)&&!custody.capture(exact)&&inv.m_all.size()==3&&inv.m_ruck.size()==3&&remote.children.size()==3&&
            entity->ID_Parent==UINT16_MAX&&entity->owner==&guest&&!unit->object().H_Parent()&&!unit->m_pInventory&&
            server.ID_to_entity(id)==entity&&gate.exclude_connect(&server,id,entity);
        ok&=!custody.begin_withdrawal(row.id,row.kind,exact)&&!custody.restore_withdrawal(*held,[](const auto&){return false;});
        ok&=custody.restore_withdrawal(*held,exact)&&!custody.restore_withdrawal(*held,exact)&&
            all==inv.m_all&&ruck==inv.m_ruck&&children==remote.children&&unit->object().H_Parent()==this&&unit->m_pInventory==&inv;
        auto second=custody.begin_withdrawal(row.id,row.kind,exact);CHECK(second);
        ok&=!custody.restore_withdrawal(*held,exact)&&custody.cancel_pending(exact)&&!custody.restore_withdrawal(*second,exact);
        auto restored=custody.capture(exact);ok&=restored&&*restored==profile;
        m_money=remote.m_dwMoney=11;auto changed=custody.capture(exact);ok&=changed&&changed->money==11u;
        CHECK(custody.unlink(inverse,exact));ok&=inv.m_all.empty()&&inv.m_ruck.empty()&&remote.children.empty()&&!get_money()&&!remote.m_dwMoney;
        CHECK(gate.untrack_row(book.mark(),*rt)&&gate.untrack_candidate(book.mark(),*ct)&&gate.close(book.mark()));
        inv.*InventoryAccess::owner_field()=nullptr;guest.owner=nullptr;remote.owner=nullptr;server.erase(remote);server.erase(story);setID(UINT16_MAX);
        CHECK(ok&&!g_actor&&!g_pGameLevel);return 0;
    }
};
}
int main(){
    Memory._initialize();static char args[]="-nosound";Core.Params=args;GEnv.isDedicatedServer=true;CallOfPripyatMode=true;int rc=0;{
        CSoundManager sound;sound.CreateDevicesList();sound.Create();if(sound.IsSoundEnabled()||!GEnv.Sound)std::abort();
        std::string cfg="[inventory]\nmax_weight=50\nslots_count=1\nslot_persistent_1=true\n"
            "[deathmatch_team0]\npistols=fixture\nshotgun=fixture\nassault=fixture\nsniper_rifles=fixture\nheavy_weapons=fixture\n"
            "[actor_firsteye_cam]\nrot_speed=1,1,1\nlim_yaw=0,0\nlim_pitch=-1.5,1.5\n"
            "[actor]\nclass=O_ACTOR\nef_creature_type=1\nmax_item_mass=35\n"
            "[medkit]\nclass=II_MEDKI\ninv_weight=.3\ncost=100\n[bandage]\nclass=II_BANDG\ninv_weight=.1\ncost=50\n"
            "[bread]\nclass=II_FOOD\ninv_weight=.2\ncost=50\n";
        IReader reader(cfg.data(),cfg.size());CInifile settings(&reader);pSettings=&settings;
        IGame_Persistent persistent;g_pGamePersistent=&persistent;g_object_factory=xr_new<CObjectFactory>();
#ifndef MASTER_GOLD
        ++fp_data.counter;
#endif
        {oxrmp::native_guest::HostBodyColdFixture actor;rc=actor.exercise();}
#ifndef MASTER_GOLD
        --fp_data.counter;
#endif
        xr_delete(g_object_factory);g_pGamePersistent=nullptr;pSettings=nullptr;sound.Destroy();
    }
    Memory._destroy();if(!rc)std::puts("NATIVE_MANAGED_SUPPLIES_OK real CActor/CInventory and local+CSE typed units, retained money and exact inverse");return rc;
}
