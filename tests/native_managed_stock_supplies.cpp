// Cold native lifecycle: actual CActor, CInventory, local supplies, host CSE
// registry/ID allocator and gate. No retail data or unverified packet route.
#include "StdAfx.h"
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "managed_stock_ruck.hpp"
#include "personal_currency_ledger.hpp"
#include "xrEngine/IGame_Persistent.h"
#include "xrSound/Sound.h"
#include <cstdio>
#include <string>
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
        // A second independently constructed native CActor, real xrServer CSE
        // and CInventory. The production one-guest admission remains unchanged.
        HostBodyColdFixture other;xrClientData other_client;CSE_ALifeCreatureActor other_se("actor");
        other_se.init();CHECK(server.insert(other_se));other_se.owner=&other_client;other_client.owner=&other_se;other_client.ID.set(82);
        other.CLS_ID=CLSID_OBJECT_ACTOR;other.setID(other_se.ID);
        CHECK(other.CEntity::_construct()==static_cast<IFactoryObject*>(&other));
        auto& other_inv=other.inventory();other_inv.*InventoryAccess::owner_field()=&other;other.m_money=0;other.SetfHealth(.65f);other_se.set_health(.65f);
        other_se.m_dwMoney=0;Position().set(0,0,0);other.Position().set(1,0,0);
        lifetime::Owner other_life,other_birth;
        auto oc=gate.track_candidate(book.mark(),static_cast<IClient*>(&other_client),other_life.mark());CHECK(oc);
        auto orow=gate.track_row(book.mark(),*oc,other_se.ID,&other_se,other_birth.mark());CHECK(orow);
        auto put_other=[&](auto& e,const auto& mark,auto& ticket){
            if(!server.insert(e))return false;
            ticket=gate.track_child(book.mark(),*orow,e.ID,static_cast<CSE_Abstract*>(&e),mark);
            if(!ticket){server.erase(e);return false;}return true;
        };
        auto other_profile=personal::managed_starter();other_profile.health=650;other_profile.money=71u;
        // A different logical stack identity is normal across different players.
        other_profile.items={{5,personal::Kind::medkit,1,1000,0},{9,personal::Kind::bandage,2,1000,0}};
        managed_supply::StockRuck target(other,other_se,other_client,other.m_money);
        CHECK(target.prepare(other_profile)&&target.link(put_other,inverse));
        using Transfer=managed_supply::StockRuck::TransferScope;
        const Transfer forward{gate,book.mark(),*rt,*orow},reverse{gate,book.mark(),*orow,*rt};
        const auto permitted=[](){return true;};const auto unavailable=[](){return false;};
        ok&=!custody.transfer_one(target,row.id,row.kind,reverse,exact,permitted)&&
            !custody.transfer_one(target,row.id,row.kind,forward,exact,unavailable);
        other.Position().set(3,0,0);
        ok&=!custody.transfer_one(target,row.id,row.kind,forward,exact,permitted);
        other.Position().set(1,0,0);
        ok&=all==inv.m_all&&children==remote.children&&target.capture(exact)==std::optional<personal::State>{other_profile};
        // A trusted live proof can synchronously close/re-enter ownership.
        // Even a full→inverse ABA of the same item/birth must mint a fresh
        // Gate ticket, invalidating the outer pre-proof selection.
        bool inner_restored=false;
        auto stale_proof=[&](){
            auto inner=custody.transfer_one(target,row.id,row.kind,forward,exact,permitted);
            inner_restored=inner&&target.return_exact(custody,*inner,reverse,exact,permitted);
            return inner_restored;
        };
        ok&=!custody.transfer_one(target,row.id,row.kind,forward,exact,stale_proof)&&inner_restored&&all==inv.m_all&&children==remote.children;
        auto moved=custody.transfer_one(target,row.id,row.kind,forward,exact,permitted);CHECK(moved);
        auto left=custody.capture(exact),right=target.capture(exact);auto wanted_left=profile,wanted_right=other_profile;
        --wanted_left.items[1].count;++wanted_right.items[1].count;
        ok&=left&&right&&*left==wanted_left&&*right==wanted_right&&inv.m_ruck.size()==3&&other_inv.m_ruck.size()==4&&
            entity->ID_Parent==other_se.ID&&entity->owner==&other_client&&unit->m_pInventory==&other_inv&&unit->object().H_Parent()==&other&&
            server.ID_to_entity(id)==entity&&gate.exclude_connect(&server,id,entity);
        ok&=!custody.return_exact(target,*moved,forward,exact,permitted)&&
             target.return_exact(custody,*moved,reverse,exact,permitted)&&!target.return_exact(custody,*moved,reverse,exact,permitted)&&
             all==inv.m_all&&ruck==inv.m_ruck&&children==remote.children;
        // Permanent move with no corresponding destination stack. Source's
        // logical ID collides with the target's medkit row; create new local
        // logical ID, NOT a new engine object.
        const auto bread=profile.items.back();auto* bread_obj=inv.m_ruck.back();auto bread_id=remote.children.back();
        auto* bread_cse=server.ID_to_entity(bread_id);
        auto bread_move=custody.transfer_one(target,bread.id,bread.kind,forward,exact,permitted);CHECK(bread_move);
        left=custody.capture(exact);right=target.capture(exact);
        wanted_left=profile;wanted_left.items.pop_back();wanted_right=other_profile;
        wanted_right.items.insert(wanted_right.items.begin(),{1,bread.kind,1,1000,0});
        ok&=left&&right&&*left==wanted_left&&*right==wanted_right&&
             bread_cse&&bread_cse->owner==&other_client&&bread_obj->m_pInventory==&other_inv&&server.ID_to_entity(bread_id)==bread_cse&&
             other_inv.m_ruck.front()==bread_obj;
        CHECK(left&&right);
        // Actual immutable two-member group writer. Do not copy a bag to the
        // other actor or overwrite either individual profile to seal a group.
        namespace fs=std::filesystem;
        const auto path=fs::temp_directory_path()/("oxrmp-managed-native-transfer-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        CHECK(fs::create_directory(path));struct Clear{fs::path p;~Clear(){std::error_code e;fs::remove_all(p,e);}}clear{path};
        const party_profile::World world{{7,8},{9,10}};
        const Profile group{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"native-transfer"),wire_version};
        const personal::Guid campaign{1,2};
        const auto member_a=personal::bind_guest(group,campaign,{3,4}),member_b=personal::bind_guest(group,campaign,{5,6});
        CHECK(member_a&&member_b);const personal::Store store(path);
        CHECK(store.join(*member_a,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created&&
              store.join(*member_b,personal::Arrival::first,personal::StarterKit::managed_supplies).status==personal::Status::created);
        const personal::CheckpointKey prior{campaign_level_id(group.adapter),11,1024},next{campaign_level_id(group.adapter),12,1024};
        CHECK(store.seal_checkpoint(group,campaign,prior,{{*member_a,1,profile},{*member_b,1,other_profile}}).status==personal::Status::created);
        CHECK(store.seal_checkpoint(group,campaign,next,{{*member_a,1,*left},{*member_b,1,*right}}).status==personal::Status::created);
        auto loaded=store.load_checkpoint(group,campaign,next),old=store.load_checkpoint(group,campaign,prior);
        ok&=loaded.status==personal::Status::restored&&loaded.members.size()==2&&loaded.members[0].state==wanted_left&&loaded.members[1].state==wanted_right&&
            old.status==personal::Status::restored&&old.members.size()==2&&old.members[0].state==profile&&old.members[1].state==other_profile;
        // Shared currency primitive used by the typed reward gate, exercising
        // real CInventoryOwner money and its exact matching native CSE mirror.
        auto credit=personal_currency::BalanceFields::prepare(m_money,remote.m_dwMoney,{237,737});
        CHECK(credit&&credit->commit());auto rewarded=custody.capture(exact);
        ok&=rewarded&&rewarded->money==737u&&rewarded->items==wanted_left.items&&!credit->commit();
        CHECK(credit->rollback());
        m_money=remote.m_dwMoney=11;auto changed=custody.capture(exact);ok&=changed&&changed->money==11u;
        CHECK(target.unlink(inverse,exact)&&custody.unlink(inverse,exact));
        ok&=inv.m_all.empty()&&inv.m_ruck.empty()&&remote.children.empty()&&!get_money()&&!remote.m_dwMoney&&
            other_inv.m_all.empty()&&other_inv.m_ruck.empty()&&other_se.children.empty()&&!other.get_money();
        // Actually restore both private inventories from the same immutable
        // on-disk group, against fresh child births. The stored move is not
        // replayed and the old movement ticket cannot authorize a duplicate.
        CHECK(loaded.status==personal::Status::restored&&loaded.members.size()==2);
        managed_supply::StockRuck loaded_a(*this,remote,guest,m_money),loaded_b(other,other_se,other_client,other.m_money);
        CHECK(loaded_a.prepare(loaded.members[0].state)&&loaded_a.link(put,inverse)&&
              loaded_b.prepare(loaded.members[1].state)&&loaded_b.link(put_other,inverse));
        auto loaded_left=loaded_a.capture(exact),loaded_right=loaded_b.capture(exact);
        ok&=loaded_left&&loaded_right&&*loaded_left==wanted_left&&*loaded_right==wanted_right&&
             inv.m_all.size()==3&&other_inv.m_all.size()==4&&!loaded_b.return_exact(loaded_a,*bread_move,reverse,exact,permitted);
        CHECK(loaded_left);const auto* first_local=inv.m_ruck.front();const auto first_id=remote.children.front();
        auto* const first_cse=server.ID_to_entity(first_id);CHECK(first_cse);
        const auto owns_drop=[&](const auto& e,const auto& t,const auto& mark){
            return gate.owns_child(book.mark(),{*rt,remote.ID,static_cast<CSE_Abstract*>(&remote),static_cast<IClient*>(&guest)},
                t,e.ID,static_cast<const CSE_Abstract*>(&e),mark);
        };
        bool native_seen=false;const auto refused=loaded_a.drop_first(*loaded_left,personal::Kind::medkit,exact,owns_drop,
            [&](auto& e,const auto&,const auto&,const auto&,u32)->std::optional<managed_supply::world_drop::Key>{
                native_seen=e.ID==first_id&&static_cast<CSE_Abstract*>(&e)==first_cse&&e.ID_Parent==UINT16_MAX&&e.owner==&guest&&
                    !first_local->m_pInventory&&!first_local->object().H_Parent();
                return {}; // No genuine active stock ALife/Level in this fixture.
            });
        ok&=!refused&&native_seen&&inv.m_ruck.front()==first_local&&remote.children.front()==first_id&&
             server.ID_to_entity(first_id)==first_cse&&loaded_a.capture(exact)==loaded_left&&
             !managed_supply::world_drop::journal().blocked();
        // A bandage also has the same actual CMedkit/CSE_ALifeItem type but
        // must never be treated as a medkit receipt. A refused world handoff
        // restores the exact original native unit and inventory order.
        const auto bandage_id=remote.children.at(1);const auto* bandage_local=inv.m_ruck.at(1);
        auto* const bandage_cse=server.ID_to_entity(bandage_id);CHECK(bandage_cse);
        bool bandage_seen=false;const auto refused_bandage=loaded_a.drop_first(*loaded_left,personal::Kind::bandage,exact,owns_drop,
            [&](auto& e,const auto&,const auto&,const auto&,u32)->std::optional<managed_supply::world_drop::Key>{
                bandage_seen=e.ID==bandage_id&&static_cast<CSE_Abstract*>(&e)==bandage_cse&&e.m_tClassID==CLSID_IITEM_BANDAGE&&
                    e.ID_Parent==UINT16_MAX&&e.owner==&guest&&!bandage_local->m_pInventory&&!bandage_local->object().H_Parent();return {};
            });
        CHECK(!refused_bandage&&bandage_seen&&inv.m_ruck.at(1)==bandage_local&&remote.children.at(1)==bandage_id&&loaded_a.capture(exact)==loaded_left);
        // A true consuming action destroys only its exact selected native
        // supply objects and removes the server IDs/child tickets exactly
        // once. It is not a world drop or a GiveItem to an NPC.
        CHECK(loaded_left&&loaded_right);const auto loaded_before=*loaded_left;
        const auto owns_a=[&](const auto& e,const auto& t,const auto& birth_mark){
            return gate.owns_child(book.mark(),{*rt,remote.ID,static_cast<CSE_Abstract*>(&remote),static_cast<IClient*>(&guest)},
                t,e.ID,static_cast<const CSE_Abstract*>(&e),birth_mark);
        };
        auto held_for_abort=loaded_a.begin_withdrawal(loaded_before.items.front().id,personal::Kind::medkit,exact);
        CHECK(held_for_abort);ok&=!loaded_a.debit_plan(loaded_before,personal::Kind::bandage,2,exact,owns_a);
        CHECK(loaded_a.restore_withdrawal(*held_for_abort,exact));
        auto spend=loaded_a.debit_plan(loaded_before,personal::Kind::bandage,2,exact,owns_a);CHECK(spend&&spend->units.size()==2);
        const auto spent0=spend->units[0],spent1=spend->units[1];const auto* survivor=inv.m_ruck.front();
        auto forged=*spend;forged.units[0].native=UINT16_MAX;
        auto stale=*spend;stale.units[0].object=survivor;
        ok&=!loaded_a.commit_debit(forged,exact,owns_a,inverse)&&!loaded_a.commit_debit(stale,exact,owns_a,inverse)&&
             !loaded_a.debit_plan(loaded_before,personal::Kind::bandage,3,exact,owns_a);
        CHECK(loaded_a.commit_debit(*spend,exact,owns_a,inverse));
        auto reduced=loaded_a.capture(exact);
        ok&=reduced&&*reduced==spend->after&&inv.m_ruck.size()==1&&inv.m_ruck.front()==survivor&&remote.children.size()==1&&
             !server.ID_to_entity(spent0.native)&&!server.ID_to_entity(spent1.native)&&!spent0.birth.alive()&&!spent1.birth.alive()&&
             !loaded_a.commit_debit(*spend,exact,owns_a,inverse)&&loaded_b.capture(exact)==loaded_right;
        CHECK(reduced);
        const personal::CheckpointKey consumed{campaign_level_id(group.adapter),13,1024};
        CHECK(store.seal_checkpoint(group,campaign,consumed,{{*member_a,1,*reduced},{*member_b,1,*loaded_right}}).status==personal::Status::created);
        const auto persisted=store.load_checkpoint(group,campaign,consumed),unchanged_group=store.load_checkpoint(group,campaign,next);
        ok&=persisted.status==personal::Status::restored&&persisted.members.size()==2&&persisted.members[0].state==*reduced&&
            persisted.members[1].state==*loaded_right&&unchanged_group.status==personal::Status::restored&&
            unchanged_group.members.size()==2&&unchanged_group.members[0].state==loaded_before;
        // A synthetic removal-journal witness here tests the *actual* cold
        // private credit, not public Level/ALife destruction (covered by the
        // source oracle and required Windows playtest). No stock source is
        // manufactured or made visible by this fixture.
        namespace pickup=managed_supply::world_pickup;
        int world_scene{},world_registry{},world_go{},world_cse{};lifetime::Owner placement;
        const auto now=pickup::Clock::now();const pickup::Key source{&world_scene,&server,&world_registry,&world_go,&world_cse,65534,1,loaded_a.pickup_bag()};
        auto receipt=pickup::journal().begin(source,placement.mark(),now);CHECK(receipt);
        CHECK(!loaded_a.grant_removed_medkit(*receipt,*reduced,exact,put,inverse)&&loaded_a.capture(exact)==reduced);
        pickup::journal().removing(&world_registry,source.id);CHECK(pickup::journal().server_returned(*receipt,true,now));
        pickup::journal().destroying(&world_scene,source.id,&world_go);CHECK(pickup::journal().complete_removal(*receipt,true,now));
        const auto credited=pickup::project(*reduced);CHECK(credited);
        CHECK(loaded_a.grant_removed_medkit(*receipt,*reduced,exact,put,inverse));
        CHECK(loaded_a.capture(exact)==credited&&inv.m_ruck.size()==2&&remote.children.size()==2&&
            inv.m_ruck.front()==survivor&&remote.children.back()!=source.id&&server.ID_to_entity(remote.children.back())&&
            !loaded_a.grant_removed_medkit(*receipt,*credited,exact,put,inverse)&&pickup::journal().credited(*receipt,now));
        // A separate bandage action receipt preserves medkit counts and
        // creates precisely the corresponding native CMedkit/CSE item class.
        lifetime::Owner bandage_placement;auto bandage_source=source;bandage_source.id=65533;bandage_source.kind=personal::Kind::bandage;
        auto bandage_receipt=pickup::journal().begin(bandage_source,bandage_placement.mark(),now);CHECK(bandage_receipt);
        pickup::journal().removing(&world_registry,bandage_source.id);CHECK(pickup::journal().server_returned(*bandage_receipt,true,now));
        pickup::journal().destroying(&world_scene,bandage_source.id,&world_go);CHECK(pickup::journal().complete_removal(*bandage_receipt,true,now));
        const auto bandaged=pickup::project(*credited,personal::Kind::bandage);CHECK(bandaged);
        CHECK(!loaded_a.grant_removed_medkit(*bandage_receipt,*credited,exact,put,inverse));
        CHECK(loaded_a.grant_removed_supply(*bandage_receipt,*credited,exact,put,inverse));
        auto* bandage_entity=dynamic_cast<CSE_ALifeItem*>(server.ID_to_entity(remote.children.front()));
        CHECK(loaded_a.capture(exact)==bandaged&&remote.children.size()==3&&inv.m_ruck.size()==3&&bandage_entity&&
            bandage_entity->m_tClassID==CLSID_IITEM_BANDAGE&&bandage_entity->ID_Parent==remote.ID&&inv.m_ruck.front()->object().GetClassId()==CLSID_IITEM_BANDAGE&&
            inv.m_ruck.at(1)==survivor&&pickup::journal().credited(*bandage_receipt,now));
        CHECK(loaded_b.capture(exact)==loaded_right&&persisted.members[0].state==*reduced);
        CHECK(loaded_b.unlink(inverse,exact)&&loaded_a.unlink(inverse,exact));
        CHECK(gate.untrack_row(book.mark(),*orow)&&gate.untrack_candidate(book.mark(),*oc));
        other_inv.*InventoryAccess::owner_field()=nullptr;other_client.owner=nullptr;other_se.owner=nullptr;server.erase(other_se);other.setID(UINT16_MAX);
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
    Memory._destroy();if(!rc)std::puts("NATIVE_MANAGED_SUPPLIES_OK real CActor/CInventory and CSE, exact custody move/inverse, immutable two-owner group and exact native debit");return rc;
}
