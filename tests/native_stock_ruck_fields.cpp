// Real stock CInventory vectors, CMedkit item/parent field, CSE actor/item
// children and xrClientData owner field exercise SAME noexcept data swap.
// This cold fixture registers no actors/items and invokes no game callbacks.
// Actual registered role, inert-object preflight and remote apply are NOT
// established by a data-primitive test.
#include "StdAfx.h"
#include "Inventory.h"
#include "medkit.h"
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "xrServer_Objects_ALife_Items.h"
#include "object_factory.h"
#include "xrServerEntities/clsid_game.h"
#include "xrEngine/IGame_Persistent.h"
#include "xrSound/Sound.h"
#include "native_ruck_transfer.hpp"
#include <cstdio>
#ifndef MASTER_GOLD
extern SFillPropData fp_data;
#endif
IGame_Persistent::IGame_Persistent() : pEnvironment(nullptr), m_pGShaderConstants(nullptr) {}
IGame_Persistent::~IGame_Persistent() = default;
namespace tr=oxrmp::native_item_move;
namespace {
constexpr auto actor_class=xray::make_clsid("OX_RUCK ");
struct NoFactory final:CObjectItemAbstract{
    NoFactory(CLASS_ID id,LPCSTR name):CObjectItemAbstract(id,name){}
    ObjectFactory::ClientObjectBaseClass* client_object()const override{std::abort();}
    CSE_Abstract* server_object(LPCSTR)const override{std::abort();}
};
struct Catalog final:CObjectFactory{
    void enable(){
        const auto it=std::find_if(m_clsids.begin(),m_clsids.end(),[](auto* item){return item->clsid()==CLSID_IITEM_MEDKIT;});
        if(it!=m_clsids.end()){auto* old=*it;m_clsids.erase(it);xr_delete(old);m_actual=false;}
        add(xr_new<NoFactory>(CLSID_IITEM_MEDKIT,"ruck_medkit"));add(xr_new<NoFactory>(actor_class,"ruck_actor"));
    }
};
struct ColdInventory final:CInventory {float& weight(){return m_fTotalWeight;}u32& stamp(){return m_dwModifyFrame;}};
struct ColdMedkit final:CMedkit {IGameObject*& fixture_parent(){return Parent;}};
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"native ruck fields %d: %s\n",__LINE__,#x);return 1;}}while(false)
int run(){
    CHECK(!g_actor&&!g_pGameLevel&&!g_ai_space&&GEnv.isDedicatedServer);
    IGame_Persistent persistent;g_pGamePersistent=&persistent;struct Reset{~Reset(){g_pGamePersistent=nullptr;}}reset;
    int result=0;
    {
    ColdInventory a,b;ColdMedkit item;CMedkit pa,pb;
    xrClientData ca,cb;ca.ID.set(41);cb.ID.set(42);
    CSE_ALifeCreatureActor sa("actor"),sb("actor");CSE_ALifeItem se("medkit");sa.init();sb.init();se.init();
    sa.ID=71;sb.ID=72;se.ID=31;sa.owner=&ca;sb.owner=&cb;ca.owner=&sa;cb.owner=&sb;
    se.owner=&ca;se.ID_Parent=sa.ID;sa.children.push_back(se.ID);
    auto* moving=static_cast<CInventoryItem*>(&item);item.fixture_parent()=static_cast<IGameObject*>(&pa);moving->m_pInventory=&a;moving->m_ItemCurrPlace.type=eItemPlaceRuck;
    a.m_all.push_back(moving);a.m_ruck.push_back(moving);a.weight()=0.3f;b.weight()=0.f;a.stamp()=5;b.stamp()=6;
    // Ensure cleanup even on assertion: no stock callback/dtor gets a synthetic
    // parent or a stale bag pointer. The fixture never net_Spawn'ed anything.
    struct Clean {ColdInventory& a;ColdInventory& b;ColdMedkit& item;CSE_ALifeCreatureActor& sa;CSE_ALifeCreatureActor& sb;CSE_ALifeItem& se;xrClientData& ca;xrClientData& cb;
        ~Clean(){item.fixture_parent()=nullptr;item.m_pInventory=nullptr;a.m_all.clear();a.m_ruck.clear();b.m_all.clear();b.m_ruck.clear();
            sa.children.clear();sb.children.clear();se.ID_Parent=UINT16_MAX;se.owner=nullptr;sa.owner=sb.owner=nullptr;ca.owner=cb.owner=nullptr;}
    }clean{a,b,item,sa,sb,se,ca,cb};
    using Tx=tr::NativeFields<TIItemContainer,xr_vector<u16>,CInventory,IGameObject,xrClientData,CInventoryItem>;
    Tx::Refs refs{a.m_all,a.m_ruck,b.m_all,b.m_ruck,sa.children,sb.children,moving,se.ID,moving->m_pInventory,&a,&b,item.fixture_parent(),
        static_cast<IGameObject*>(&pa),static_cast<IGameObject*>(&pb),se.ID_Parent,sa.ID,sb.ID,se.owner,&ca,&cb,a.weight(),b.weight(),0.f,0.3f,a.stamp(),b.stamp(),7};
    auto move=Tx::prepare(refs);CHECK(move&&move->commit()&&move->after()&&!move->commit());
    CHECK(moving->m_pInventory==&b&&item.H_Parent()==static_cast<IGameObject*>(&pb)&&se.ID_Parent==sb.ID&&se.owner==&cb&&se.ID==31);
    CHECK(sa.children.empty()&&sb.children.size()==1&&sb.children.front()==31&&a.m_all.empty()&&a.m_ruck.empty()&&b.m_all.size()==1&&b.m_all.front()==moving&&b.m_ruck.front()==moving);
    CHECK(a.weight()==0.f&&b.weight()==0.3f&&a.ModifyFrame()==7&&b.ModifyFrame()==7);
    CHECK(move->rollback()&&moving->m_pInventory==&a&&item.H_Parent()==static_cast<IGameObject*>(&pa)&&se.ID_Parent==sa.ID&&se.owner==&ca&&sa.children.front()==31&&sb.children.empty());
    auto stale=Tx::prepare(refs);CHECK(stale);se.owner=&cb;CHECK(!stale->commit()&&moving->m_pInventory==&a&&item.H_Parent()==static_cast<IGameObject*>(&pa));se.owner=&ca;
    auto contested=Tx::prepare(refs);CHECK(contested&&contested->commit());se.ID_Parent=99;CHECK(!contested->rollback());se.ID_Parent=sb.ID;CHECK(contested->rollback());
    CHECK(!g_actor&&!g_pGameLevel&&!g_ai_space&&persistent.SpatialSpace.Stats.ObjectCount==0);
    }
    g_pGamePersistent=nullptr;return result;
}
}
int main(){Memory._initialize();static char args[]="-nosound";Core.Params=args;GEnv.isDedicatedServer=true;CallOfPripyatMode=true;int rc=0;{
    // Real stock no-device sound context: ordinary CMedkit destructor
    // calls CPHSoundPlayer::stop even when no sound was ever loaded.
    CSoundManager sound;sound.CreateDevicesList();sound.Create();
    if(sound.IsSoundEnabled()||!GEnv.Sound)std::abort();
    static char cfg[]="[inventory]\nmax_weight=50\nslots_count=1\nslot_persistent_1=true\n[deathmatch_team0]\npistols=fixture\nshotgun=fixture\nassault=fixture\nsniper_rifles=fixture\nheavy_weapons=fixture\n[actor]\nclass=OX_RUCK\nef_creature_type=1\nmax_item_mass=35\n[medkit]\nclass=II_MEDKI\ninv_weight=0.3\ncost=150\nmax_uses=1\n";
    IReader reader(cfg,sizeof(cfg)-1);CInifile settings(&reader);pSettings=&settings;
    auto* cat=xr_new<Catalog>();g_object_factory=cat;cat->enable();
#ifndef MASTER_GOLD
    ++fp_data.counter;
#endif
    rc=run();
#ifndef MASTER_GOLD
    --fp_data.counter;
#endif
    xr_delete(g_object_factory);pSettings=nullptr;sound.Destroy();
    }Memory._destroy();if(!rc)std::puts("NATIVE_STOCK_RUCK_FIELDS_OK real CInventory/CMedkit/CSE/client field swap and exact rollback; cold no admission fixture");return rc;}
