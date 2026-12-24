// Included by the stock Level.cpp adapter or the isolated read-only actor fixture.
#include "item_script_policy.hpp"
namespace oxrmp::personal_native {
using namespace personal_apply;
// Owner-frame inspection only. Never invoke from a network handler, draw callback
// or a stock OnItemTake/Drop callback. No Lua calls, GE_*, ALife mutation, save,
// profile writes, or remote section resolution. A representable bag is not
// evidence that inherited host children were ever removed from the server.
// A trusted owner-role caller may inspect this exact native bag, but the
// callback is read-only and must independently prove each server child.
// This helper itself carries NO role/admission or persistence authorization.
template<class Owner,class Child>
inline Audit inspect_bag(CActor* actor,const Owner* expected_owner,Child&& child){
    if(!actor||!expected_owner||!g_pGameLevel||actor->getDestroy()||!actor->getReady())return {Issue::wrong_actor,{}};
    auto& inv=actor->inventory();
    if(inv.GetOwner()!=expected_owner||!pSettings)return {Issue::ownership,{}};
    if(inv.m_all.size()>personal::capacity||inv.m_ruck.size()>personal::capacity||inv.m_belt.size()>personal::capacity)
        return {Issue::over_limit,{}};
    if(inv.FirstSlot()!=KNIFE_SLOT||inv.LastSlot()>personal::capacity||inv.GetNextActiveSlot()!=inv.GetActiveSlot()||
       (inv.GetActiveSlot()!=NO_ACTIVE_SLOT&&inv.GetActiveSlot()>inv.LastSlot()))return {Issue::not_quiescent,{}};
    const auto stamp=inv.ModifyFrame();
    const float hp=actor->GetfHealth();if(!std::isfinite(hp)||hp<0.f||hp>1.f)return {Issue::unsupported_state,{}};
    const auto permille=[](float f){return static_cast<std::uint16_t>(std::lround(1000.*f));};
    // Reject partial ownership views: every listed item appears in exactly one
    // slot or ruck. Belts and persistent slot classes are outside this schema.
    if(!inv.m_belt.empty())return {Issue::unsupported_state,{}};
    std::map<CInventoryItem*,Place> places;
    for(auto* item:inv.m_ruck){
        if(!item||item->CurrPlace()!=eItemPlaceRuck||!places.emplace(item,Place::ruck).second)return {Issue::ownership,{}};
    }
    for(u16 slot=inv.FirstSlot();slot<=inv.LastSlot();++slot){
        auto* item=inv.ItemFromSlot(slot);if(!item)continue;
        if(item->CurrPlace()!=eItemPlaceSlot)return {Issue::ownership,{}};
        Place place;
        if(slot==INV_SLOT_2&&slot==inv.GetActiveSlot())place=Place::hand;
        else if(slot==OUTFIT_SLOT)place=Place::outfit;
        else if(slot==DETECTOR_SLOT)place=Place::detector;
        else return {Issue::unsupported_state,{}};
        if(!places.emplace(item,place).second)return {Issue::ownership,{}};
    }
    if(places.size()!=inv.m_all.size())return {Issue::ownership,{}};
    if(inv.GetActiveSlot()!=NO_ACTIVE_SLOT&&
       (inv.GetActiveSlot()!=INV_SLOT_2||!inv.ItemFromSlot(INV_SLOT_2)))return {Issue::unsupported_state,{}};
    std::vector<Row> rows;rows.reserve(inv.m_all.size());
    for(auto* item:inv.m_all){
        const auto place=places.find(item);
        if(!item||place==places.end()||item->m_pInventory!=&inv)return {Issue::ownership,{}};
        auto& obj=item->object();const auto id=obj.ID();
        if(id==UINT16_MAX||obj.H_Parent()!=actor||obj.getDestroy()||!obj.getReady()||
           Level().Objects.net_Find(id)!=&obj)return {Issue::ownership,{}};
        if(item->GetDropManual())return {Issue::not_quiescent,{}};
        const auto* sect=obj.cNameSect().c_str();const auto* name=obj.cName().c_str();
        if(!sect||!name||!pSettings->section_exist(sect)||!pSettings->line_exist(sect,"class"))return {Issue::unsupported_state,{}};
        if(item->IsQuestItem()||obj.story_id()!=INVALID_STORY_ID||obj.spawn_ini()||obj.GetScriptBinderObject()||
           !handoff::generated_name(sect,name,id)||item->is_helper_item()||item->has_any_upgrades()||
           !item->CanTake()||!item->CanTrade()||item_script_policy::protected_section(pSettings,sect)||
           (pSettings->line_exist(sect,"quest_item")&&pSettings->r_bool(sect,"quest_item")))return {Issue::protected_item,{}};
        const auto k=kind(sect);if(!k)return {Issue::unknown_section,{}};
        const float condition=item->GetCondition();
        if(!std::isfinite(condition)||condition<0.f||condition>1.f)return {Issue::unsupported_state,{}};
        Row r{id,sect,place->second,1,permille(condition),0};places.erase(place);
        using K=personal::Kind;
        switch(*k){
        case K::pm:{
            auto* p=smart_cast<CWeaponPM*>(item);
            if(!p||p->IsMisfire()||p->IsScopeAttached()||p->IsSilencerAttached()||p->IsGrenadeLauncherAttached()||
               p->GetAmmoMagSize()!=8||p->GetAmmoElapsed()<0||p->GetAmmoElapsed()>8||
               p->m_magazine.size()!=std::size_t(p->GetAmmoElapsed())||p->GetAmmoType()>=p->m_ammoTypes.size()||
               p->m_ammoTypes[p->GetAmmoType()]!="ammo_9x18_fmj")return {Issue::unsupported_state,{}};
            for(const auto& cart:p->m_magazine)if(cart.m_ammoSect!="ammo_9x18_fmj")return {Issue::unsupported_state,{}};
            r.rounds=static_cast<std::uint8_t>(p->GetAmmoElapsed());break;
        }
        case K::ammo9x18:{
            const auto* box=item->cast_weapon_ammo();
            if(!box||!box->m_boxCurr||box->m_boxCurr>box->m_boxSize||condition!=1.f)return {Issue::unsupported_state,{}};
            r.units=box->m_boxCurr;break;
        }
        case K::jacket:if(!smart_cast<CCustomOutfit*>(item))return {Issue::unsupported_state,{}};break;
        case K::echo:{auto* d=smart_cast<CSimpleDetector*>(item);if(!d||d->IsWorking())return {Issue::unsupported_state,{}};break;}
        default:{
            const auto* e=item->cast_eatable_item();
            if(!e||e->GetMaxUses()!=1||e->GetRemainingUses()!=1||condition!=1.f)return {Issue::unsupported_state,{}};
        }}
        if(!child(r,obj))return {Issue::ownership,{}};
        rows.push_back(r);
    }
    if(!places.empty()||inv.ModifyFrame()!=stamp)return {Issue::not_quiescent,{}};
    // Tiny, positive stock health must not turn a living actor into a dead
    // profile merely because the compact representation uses thousandths.
    const std::uint16_t health=hp>0.f?(std::max)(std::uint16_t{1},permille(hp)):0;
    return assemble(health,std::move(rows));
}
inline Audit inspect(CActor* actor){
    if(!native::shared_campaign()||native::is_host())return {Issue::not_guest,{}};
    if(!actor||!g_pGameLevel||actor!=g_actor||Level().CurrentEntity()!=actor||
       actor->Remote()||actor->getDestroy()||!actor->getReady())return {Issue::wrong_actor,{}};
    return inspect_bag(actor,actor,[](const Row&,const auto&){return true;});
}
// No disk reads or inventories touched by default. This is diagnostic only,
// explicitly enabled on the existing guest's own save, not a way to load the
// host save or manufacture proof. Log changes only and no private item names.
inline void diagnostic(CActor* actor,void (*log)(const char*)) noexcept{
    const char* opt=std::getenv("OXRMP_PERSONAL_PREFLIGHT");
    if(!opt||std::strcmp(opt,"1")||!native::shared_campaign()||native::is_host()||!log)return;
    try{
        using Clock=std::chrono::steady_clock;
        static Clock::time_point next{};static std::uint64_t epoch{};
        static std::optional<Issue> last;
        const auto now=Clock::now();if(epoch!=native::connection_epoch()){epoch=native::connection_epoch();last.reset();next={};}
        if(now<next)return;
        next=now+std::chrono::seconds(2);
        const auto sample=inspect(actor);if(last&&*last==sample.issue)return;
        last=sample.issue;const auto line=std::string("OXRMP: guest personal preflight: ")+text(sample.issue)+
            "; audit only, native isolation unavailable";log(line.c_str());
    }catch(...){log("OXRMP: guest personal preflight unavailable; no state changed");}
}
}
