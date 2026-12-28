"""Explicit real private host solver body; no stock gameplay/AI admission."""
from patch_prepared_guest_actor import replace

def physics_script_registration(header, script):
    # PHWorld.h now reaches xrGame through the body contact callbacks. The
    # stock macro declares an inline static registration node in every DLL
    # that includes it, and MSVC therefore tries to link the private
    # xrPhysics-only script_register into xrGame (LNK2001). Keep exactly one
    # node in the original owning source file; do not export the entire
    # CPHWorld class or create a second registration in xrGame.
    header=replace(header,'    DECLARE_SCRIPT_REGISTER_FUNCTION();',"""    static void script_register(lua_State* luaState);
    template <typename... Args>
    friend auto xray::script_export::detail::get_dependencies();
    static const xray::script_export::node* script_export_node()
    {
        return &m_script_export_node;
    }
    static const xray::script_export::node m_script_export_node;""",'single physics DLL script registration declaration')
    script=replace(script,'void CPHWorld::script_register(lua_State* luaState)',"""const xray::script_export::node CPHWorld::m_script_export_node
{
    &CPHWorld::script_register,
    xray::script_export::detail::get_dependencies<>
};

void CPHWorld::script_register(lua_State* luaState)""",'stock physics DLL registration owner')
    return header,script

def edits(root,prior):
    out={};physics=root/'src/xrPhysics';game=root/'src/xrGame'
    def source(path):return prior[path] if path in prior else path.read_bytes()
    path=physics/'IPHWorld.h';out[path]=replace(source(path),'XRPHYSICS_API bool OXRMP_host_resource_world_exact(const IPHWorld*,const CObjectSpace*,const CObjectList*) noexcept;',
        '''XRPHYSICS_API bool OXRMP_host_resource_world_exact(const IPHWorld*,const CObjectSpace*,const CObjectList*) noexcept;
struct OXRMPHostBodySample {Fvector foot,velocity;u64 step;};
XRPHYSICS_API bool oxrmp_prepare_host_participant_body(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,const OXRMPPreparedBodyParams&);
XRPHYSICS_API bool oxrmp_host_participant_body_exact(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,u64&) noexcept;
XRPHYSICS_API bool oxrmp_read_host_participant_body(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,OXRMPHostBodySample&) noexcept;
XRPHYSICS_API bool oxrmp_destroy_host_participant_body(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*) noexcept;''','native ordinary host actual body ownership and observation')
    # The declarations above use native body params/types declared later by
    # the prepared-body patch; provide forward declarations first.
    out[path]=replace(out[path],'struct OXRMPHostBodySample {Fvector foot,velocity;u64 step;};',
        'class CPHCharacter;\nclass IPhysicsShellHolder;\nstruct OXRMPPreparedBodyParams;\nstruct OXRMPHostBodySample {Fvector foot,velocity;u64 step;};','body API forward declarations')
    path=physics/'PHWorld.h';data=source(path);has_mt=b'oxrmp_frame_mt' in data
    data=replace(data,'    bool oxrmp_frame_registered{};', '''    bool oxrmp_frame_registered{};
    std::thread::id oxrmp_frame_thread{};
    enum class HostBodyPhase : u8 {empty,adding,held,removing};
    struct HostBodyRow {
        HostBodyPhase phase{HostBodyPhase::empty};
        CPHActorCharacter* body{}; IPhysicsShellHolder* owner{};
        IGameObject* object{}; u16 id{u16(-1)};
        dBodyID ode{}; dSpaceID space{}; u64 creation{},birth{};
        OXRMPPreparedBodyParams params{};
        struct Path {Fvector last{};u64 step{},started{};double distance{};bool valid{};} path;
        OXRMPHostStaticImpact impact{};u64 impact_birth{};dBodyID impact_ode{};
    };
    HostBodyRow oxrmp_host_bodies[3]{};
    const HostBodyRow* FindHostBody(const CPHObject*) const noexcept;
    HostBodyRow* FindHostBody(const CPHObject*) noexcept;
    bool HostBodyCurrent(const HostBodyRow&) noexcept;
    void HostBodyPathTick(bool finished) noexcept;
    HostBodyRow* PreflightHostBodyCore(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,const OXRMPPreparedBodyParams&);
    bool PrepareHostBodyCore(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,const OXRMPPreparedBodyParams&);
    friend class oxrmp::native_guest::HostBodyColdFixture;
    bool HostBodyWorldExact(const CObjectSpace*,const CObjectList*) noexcept;'''+('' if has_mt else '\n    bool oxrmp_frame_mt{};'),'three independent protected ordinary host body owners')
    data=replace(data,'class CPHWorld final : public IPHWorld,','namespace oxrmp::native_guest { class HostBodyColdFixture; }\nclass CPHWorld final : public IPHWorld,','test-only native solver fixture declaration')
    data=replace(data,'    bool PreparedBodyAdding(const CPHObject*) noexcept;', '''    bool PreparedBodyAdding(const CPHObject*) noexcept;
    bool HostBodyAdding(const CPHObject*) noexcept;
    void GuardHostBodyDestroy(const CPHObject*) noexcept;
    bool ReadHostFootPath(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,u64,double&) noexcept;
    bool HostBootstrapPairDenied(const CPHObject*,const CPHObject*) const noexcept;
    bool PrepareHostBody(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,const OXRMPPreparedBodyParams&);
    bool HostBodyExact(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,u64&) noexcept;
    bool ReadHostBody(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,OXRMPHostBodySample&) noexcept;
    bool DestroyHostBody(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*) noexcept;''','private ordinary world body ownership API')
    # Header's pragma spelling from the exact pinned source.
    if b'#pragma once' in data:data=replace(data,'#pragma once','#pragma once\n#include <thread>','actual owner frame thread')
    else: raise SystemExit('Unexpected PHWorld header context')
    script=physics/'PHWorldScript.cpp'
    out[path],out[script]=physics_script_registration(data,source(script))
    path=physics/'PHWorld.cpp';data=source(path)
    if has_mt:
        data=replace(data,'oxrmp_frame_mt = mt;','oxrmp_frame_mt = mt; oxrmp_frame_thread = std::this_thread::get_id();','record actual registered solver owner thread')
        data=replace(data,'oxrmp_frame_mt = false;','oxrmp_frame_mt = false; oxrmp_frame_thread = {};','retire actual frame thread')
    else:
        data=replace(data,'if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; }',
            'if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; oxrmp_frame_mt = mt; oxrmp_frame_thread = std::this_thread::get_id(); }','actual stock non-MT frame registration evidence')
        data=replace(data,'if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; }',
            'if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; oxrmp_frame_mt = false; oxrmp_frame_thread = {}; }','actual frame registration inverse')
    data=replace(data,'void CPHWorld::Destroy()\n{','void CPHWorld::Destroy()\n{\n    for(const auto& row:oxrmp_host_bodies) if(row.phase!=HostBodyPhase::empty||row.body) std::abort();','Gate must remove exact host body before stock world destruction')
    # Only actually held protected bodies contribute measured solver motion.
    # Ordinary actors never acquire path state.
    data=replace(data,'    ++m_steps_num;','    ++m_steps_num;\n    if(b_processing&&!IsFreezed())HostBodyPathTick(false);','capture actual managed foot before ordinary solve')
    data=replace(data,'    if (physics_step_time_callback)','    if(b_processing&&!IsFreezed())HostBodyPathTick(true);\n    if (physics_step_time_callback)','capture actual managed foot after ordinary stock updates')
    out[path]=data+b'\n#include "native_host_body_world.inc"\n'
    path=physics/'PHSimpleCharacter.cpp';out[path]=replace(source(path),
        'R_ASSERT(ph_world && (!deferred ? !ph_world->PreparedOnly() : ph_world->PreparedBodyAdding(this)));',
        'R_ASSERT(ph_world && (!deferred ? !ph_world->PreparedOnly() : (ph_world->PreparedBodyAdding(this)||ph_world->HostBodyAdding(this))));','actual deferred stock geometry new exact ordinary-host transaction')
    path=physics/'PHActorCharacter.cpp';data=replace(source(path),
        'R_ASSERT(ph_world && ph_world->PreparedBodyAdding(this) && b_single_game && !b_exist && !GetSpatialData().node_ptr && !is_active());\n    CreateCore(sizes, true);\n    CreateRestrictors(sizes, false);',
        '''const bool host=ph_world&&ph_world->HostBodyAdding(this);
    R_ASSERT(ph_world && (ph_world->PreparedBodyAdding(this)||host) && b_single_game && !b_exist && !GetSpatialData().node_ptr && !is_active());
    CreateCore(sizes, true);
    CreateRestrictors(sizes, host);
    // Initial stock solver body uses actual static contacts, but no host
    // gameplay/audio/contact-effect callbacks while the role is quarantined.
    if(host) SetStaticContactCallBack(nullptr);''','real ordinary-host deferred ODE body and static-only bootstrap')
    data=replace(data,'CPHActorCharacter::~CPHActorCharacter(void) { ClearRestrictors(); }',
        'CPHActorCharacter::~CPHActorCharacter(void) { if(ph_world)ph_world->GuardHostBodyDestroy(this); ClearRestrictors(); }','guard protected actor deletion before restrictor retirement')
    data=replace(data,'void CPHActorCharacter::Destroy()\n{\n    if (!b_exist)\n        return;',
        'void CPHActorCharacter::Destroy()\n{\n    if (!b_exist)\n        return;\n    if(ph_world)ph_world->GuardHostBodyDestroy(this);','exact private body inverse before restrictor or ODE unlink')
    out[path]=data
    path=physics/'Physics.cpp';data=replace(source(path),'#include "Physics.h"','#include "Physics.h"\n#include "PHWorld.h"','exact registered host body pair guard')
    out[path]=replace(data,'void NearCallback(CPHObject* obj1, CPHObject* obj2, dGeomID o1, dGeomID o2)\n{\n    CPHIsland* island1 =',
        'void NearCallback(CPHObject* obj1, CPHObject* obj2, dGeomID o1, dGeomID o2)\n{\n    if (ph_world && ph_world->HostBootstrapPairDenied(obj1,obj2)) return;\n    CPHIsland* island1 =','no dynamic pair callbacks or merge involving unadmitted host body')
    # Explicit fixture host-only, before actual stock CreateCore. Never
    # mutate user settings or force the MT mode in ordinary Solo/Free Play.
    path=game/'Level_network_start_client.cpp';data=source(path)
    data=replace(data,'        create_physics_world(psDeviceFlags.test(mtPhysics), &ObjectSpace, &Objects);', '''        const auto oxrmp_flag=[](const char* key){const auto* v=std::getenv(key);return v&&xr_strcmp(v,"1")==0;};
        const bool oxrmp_host_body_frame=Server && psNET_direct_connect && IsGameTypeSingle() &&
            oxrmp_flag("OXRMP_HOST_NATIVE_GUEST_PREPARATION_FIXTURE") && oxrmp_flag("OXRMP_HOST_NATIVE_GUEST_RUNTIME_FIXTURE") &&
            oxrmp_flag("OXRMP_HOST_NATIVE_PARTICIPANT_FIXTURE") && oxrmp_flag("OXRMP_HOST_NATIVE_PARTICIPANT_RESOURCES_FIXTURE") &&
            oxrmp_flag("OXRMP_HOST_NATIVE_PARTICIPANT_BODY_FIXTURE");
        create_physics_world(!oxrmp_host_body_frame && psDeviceFlags.test(mtPhysics), &ObjectSpace, &Objects);''','explicit native host body uses actual same-thread stock solver registration')
    # std::getenv declaration independently available in this patched TU.
    data=replace(data,'#include "StdAfx.h"','#include "StdAfx.h"\n#include <cstdlib>','explicit fixture process flag read')
    out[path]=data
    # Cold native test executable implements this narrow friend, same class ABI
    # in all matched TUs: friend the exact actual stock CActor
    # and private physics core, never expose a production bypass API. The
    # production wrapper below still requires full installed skin/CForm.
    for path in (game/'Actor.h',game/'CharacterPhysicsSupport.h',game/'PHMovementControl.h'):
        data=out.get(path,source(path));data=replace(data,'namespace oxrmp::native_guest { class HostParticipant; }',
            'namespace oxrmp::native_guest { class HostParticipant; class HostBodyColdFixture; }','cold native test owner declaration')
        data=replace(data,'    friend class oxrmp::native_guest::HostParticipant;',
            '    friend class oxrmp::native_guest::HostParticipant;\n    friend class oxrmp::native_guest::HostBodyColdFixture;','test-only actual stock resource access')
        out[path]=data
    path=game/'xrServer.h';data=out.get(path,source(path))
    data=replace(data,'namespace oxrmp::native_guest { class Registry; }',
        'namespace oxrmp::native_guest { class Registry; class StockRuckColdRegistry; }','cold supply registry fixture declaration')
    data=replace(data,'    friend class oxrmp::native_guest::Registry;',
        '    friend class oxrmp::native_guest::Registry;\n    friend class oxrmp::native_guest::StockRuckColdRegistry;','cold supply ID map access')
    out[path]=data
    # Record only the dominant contact selected by actual stock solver damage
    # accounting, while its contact/geometry is live. Keep no dContact pointer.
    path=physics/'IPHWorld.h';data=out[path]
    out[path]=replace(data,'struct OXRMPHostBodySample {Fvector foot,velocity;u64 step;};',
        """struct OXRMPHostBodySample {Fvector foot,velocity;u64 step;};
struct OXRMPHostStaticImpact {u64 step;u16 material;float speed;Fvector direction;};
XRPHYSICS_API bool oxrmp_take_host_static_impact(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,u64 after,u64 through,OXRMPHostStaticImpact&) noexcept;""",'one-use host native static collision evidence')
    path=physics/'PHWorld.h';data=out[path]
    out[path]=replace(data,'    bool HostBodyAdding(const CPHObject*) noexcept;',"""    bool HostBodyAdding(const CPHObject*) noexcept;
    void NoteHostContact(CPHCharacter*,const dContact*,SGameMtl*,bool,float) noexcept;
    bool TakeHostContact(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,u64,u64,OXRMPHostStaticImpact&) noexcept;""",'exact native contact methods')
    path=physics/'PHSimpleCharacterInline.h';data=source(path)
    for kind,param in [('ctStatic','c,tri_material,bo1,mag'),('ctObject','nullptr,nullptr,false,0')]:
        line='m_collision_damage_info.m_dmc_type = SCollisionDamageInfo::'+kind+';'
        data=replace(data,line,line+'\n        if(ph_world)ph_world->NoteHostContact(this,'+param+');','tag exact dominant contact '+kind)
    out[path]=data
    path=game/'ActorCondition.h';data=source(path)
    data=replace(data,'#include "EntityCondition.h"','#include "EntityCondition.h"\n#include "oxrmp/managed_wound.hpp"\n#include "oxrmp/managed_metabolism.hpp"\n#include "managed_sleep_condition.hpp"\n#include <optional>','exact local wound snapshot type')
    data=replace(data,'class CActorCondition : public CEntityCondition', 'namespace oxrmp::native_guest {class HostParticipant;class HostBodyColdFixture;}\nnamespace oxrmp::guest_motion {class HostController;}\nnamespace oxrmp::managed_projectile {struct ArmorImpact;}\nclass CCustomOutfit;\nclass CActorCondition : public CEntityCondition', 'typed condition owner declaration')
    anchor='    bool OXRMP_MotionConditionLoaded(const CActor* owner) const noexcept;'
    out[path]=replace(data,anchor,anchor+"""
private:
    friend class oxrmp::native_guest::HostParticipant;
    friend class oxrmp::native_guest::HostBodyColdFixture;
    friend class oxrmp::guest_motion::HostController;
    bool OXRMP_ManagedStamina(CActor*,float,float) noexcept;
    bool OXRMP_ApplyStaticStrike(CActor*,float,const Fvector&,bool durable_wounds=false,const oxrmp::managed_projectile::ArmorImpact* armor=nullptr,bool* attempted=nullptr) noexcept;
    bool OXRMP_MedkitCondition(const CActor*,bool durable_wounds=false,const CCustomOutfit* armor=nullptr,bool belt_medicine=false) noexcept;
    bool OXRMP_CommitMedkitHealth(CActor*,float,bool durable_wounds=false) noexcept;
    bool OXRMP_ProjectileDamageReady(const CActor*,bool durable_wounds=false,bool melee=false,const CCustomOutfit* armor=nullptr) const noexcept;
    bool OXRMP_ApplyProjectileDamage(CActor*,u16,float,float,const Fvector&,bool durable_wounds,bool melee=false,const oxrmp::managed_projectile::ArmorImpact* armor=nullptr,bool* attempted=nullptr) noexcept;
    bool OXRMP_ZoneDamageReady(const CActor*,ALife::EHitType,bool durable_wounds,bool durable_metabolism,bool durable_psy,const CCustomOutfit* armor=nullptr,bool scripted_telepatic=false,bool worn_field=false) const noexcept;
    bool OXRMP_CommitMaterialRadiation(CActor*,float speed,float old_time,float now,float next,u8 count,const oxrmp::managed_projectile::ArmorImpact* armor=nullptr,bool* attempted=nullptr,u8 index=0) noexcept;
    bool OXRMP_ApplyZoneDamage(CActor*,ALife::EHitType,u16,float,const Fvector&,bool durable_wounds,bool durable_metabolism,bool durable_psy,bool secondary,u8 count,bool scripted_telepatic=false,bool first_wave=false,const oxrmp::managed_projectile::ArmorImpact* armor=nullptr,bool* attempted=nullptr,bool protected_zero=false) noexcept;
    bool OXRMP_ScriptedEmissionReady(const CActor*,bool durable_wounds,const CCustomOutfit* armor=nullptr) noexcept;
    bool OXRMP_CommitScriptedEmission(CActor*,float,float&,float&,float&,bool durable_wounds) noexcept;
    bool OXRMP_CommitScriptedTelepatic(CActor*,float,float&,float&,float&,bool durable_wounds,bool durable_metabolism,bool durable_psy,bool first_wave,const oxrmp::managed_projectile::ArmorImpact* armor=nullptr,bool* attempted=nullptr,bool protected_zero=false) noexcept;
    bool OXRMP_WoundOwnerReady(const CActor*,const CCustomOutfit* armor=nullptr) const noexcept;
    std::optional<oxrmp::managed_wound::Snapshot> OXRMP_CaptureWounds(const CActor*,const CCustomOutfit* armor=nullptr) const noexcept;
    bool OXRMP_RestoreWounds(CActor*,const oxrmp::managed_wound::Snapshot&) noexcept;
    bool OXRMP_MetabolismClockReady(const CActor*,const CCustomOutfit* armor=nullptr) const noexcept;
    std::optional<oxrmp::managed_metabolism::Snapshot> OXRMP_CaptureMetabolism(const CActor*,const CCustomOutfit* armor=nullptr) const noexcept;
    bool OXRMP_RestoreMetabolism(CActor*,const oxrmp::managed_metabolism::Snapshot&) noexcept;
    std::optional<u32> OXRMP_CapturePsyHealth(const CActor*,const CCustomOutfit* armor=nullptr) const noexcept;
    bool OXRMP_PsyClockReady(const CActor*,const CCustomOutfit* armor=nullptr) const noexcept;
    bool OXRMP_RestorePsyHealth(CActor*,u32) noexcept;
    std::optional<oxrmp::managed_metabolism::SupplyEffect> OXRMP_PreviewMetabolismSupply(const CActor*,const SMedicineInfluenceValues&,float hp_restore=0.f,float rad_restore=0.f,const CCustomOutfit* armor=nullptr,bool belt_consumable=false) const noexcept;
    bool OXRMP_CommitMetabolismSupply(CActor*,const SMedicineInfluenceValues&,const shared_str&,const oxrmp::managed_metabolism::SupplyEffect&,const CCustomOutfit* armor=nullptr,bool belt_consumable=false) noexcept;
    bool OXRMP_TickWounds(CActor*,float,float bleeding_restore=0.f,float health_restore=0.f,bool metabolism=false,bool psyche=false,float radiation_restore=0.f,const CCustomOutfit* armor=nullptr,float medusa_due=0.f,bool worn_medicine_paid=false,bool worn_radiation_paid=false,bool worn_belt_treatment_paid=false) noexcept;
    std::optional<oxrmp::managed_sleep_condition::Source> OXRMP_ReadSleepCondition(CActor*,const CCustomOutfit* armor=nullptr) noexcept;
    bool OXRMP_CommitSleepCondition(CActor*,const oxrmp::managed_sleep_condition::Source&,u64,const oxrmp::managed_sleep_condition::Result&,const CCustomOutfit* armor=nullptr,float medusa_due=0.f) noexcept;
    bool OXRMP_MedkitWoundReady(const CActor*,float heal,float boost,float health_restore,const CCustomOutfit* armor=nullptr,bool belt_medicine=false) noexcept;
    bool OXRMP_CommitMedkitWounds(CActor*,float hp,float heal,float boost,float health_restore,const CCustomOutfit* armor=nullptr,bool belt_medicine=false) noexcept;
public:""",'only the exact native owner may apply its consumed solver damage')
    path=physics/'PHWorld.h';out[path]=replace(out[path],'struct SGameMtlPair;','struct SGameMtl;\nstruct SGameMtlPair;','contact material declaration')
    path=physics/'PHSimpleCharacterInline.h';data=out[path]
    out[path]=replace(data,'#pragma once','#pragma once\n#include "PHWorld.h"','world methods at actual contact callback')
    # Share the actual commit/last-chance and clamp rules with UpdateCondition.
    # No generic SP tutorial/UI/wound/radiation callback for a managed actor.
    path=game/'EntityCondition.h';data=source(path)
    # Detached CActor conditions intentionally never run stock reinit or
    # scheduled UpdateConditionTime. Their three scratch values must begin
    # at the same actual zero as those ordinary stock initialization paths.
    for field in ('m_fDeltaCircumspection','m_fDeltaEntityMorale','m_fDeltaTime'):
        data=replace(data,'    float '+field+';','    float '+field+'{};','initial condition scratch '+field)
    out[path]=replace(data,'    void UpdateHealth();',"""    void OXRMP_CommitHealthPowerDeltas();
    void OXRMP_ClampHealthPower();
    void UpdateHealth();""",'share exact local health and power commit with stock')
    path=game/'EntityCondition.cpp';data=source(path)
    start=data.index(b'    if (Device.fTimeGlobal > m_fInvulnerableTime)');end=data.index(b'm_fPower += m_fDeltaPower;',start)+len(b'm_fPower += m_fDeltaPower;')
    commit=data[start:end];start=data.index(b'    float l_health = GetHealth();',end)
    end=data.index(b'clamp(m_fPower, 0.0f, m_fPowerMax);',start)+len(b'clamp(m_fPower, 0.0f, m_fPowerMax);');clamps=data[start:end]
    if data.count(commit)!=1 or data.count(clamps)!=1:raise SystemExit('unexpected stock health commit or clamp regions')
    data=data.replace(commit,b'    OXRMP_CommitHealthPowerDeltas();',1).replace(clamps,b'    OXRMP_ClampHealthPower();',1)
    newline=b'\r\n' if b'\r\n' in data else b'\n'
    out[path]=data+newline+b'void CEntityCondition::OXRMP_CommitHealthPowerDeltas()'+newline+b'{'+newline+commit+newline+b'}'+newline+b'void CEntityCondition::OXRMP_ClampHealthPower()'+newline+b'{'+newline+clamps+newline+b'}'+newline
    from patch_cop_factory_pair import edits as factory_pair_edits
    out.update(factory_pair_edits(root, {**prior, **out}))
    return out
