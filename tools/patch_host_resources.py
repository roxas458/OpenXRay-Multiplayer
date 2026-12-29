"""Explicit host-only native resources; no body/solver/AI publication."""
from patch_prepared_guest_actor import replace

def armor_preview_edits(data):
    # One original stock armor implementation for both actual hits and a
    # private preview. Preserve the existing public virtual Hit call, branch
    # order, early returns, formulas and original stock callers. Only the
    # nonmutating preview supplies a local condition accumulator.
    armor_signature='float CCustomOutfit::HitThroughArmor(float hit_power, s16 element, float ap, bool& add_wound, ALife::EHitType hit_type)\n{'
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    signature=armor_signature.encode().replace(b'\n',nl)
    start=data.index(signature);end=data.index(b'bool CCustomOutfit::BonePassBullet',start)
    body=data[start:end]
    if body.count(b'        Hit(hit_power, hit_type);')!=2 or body.count(b'        Hit(NewHitPower, hit_type);')!=1:
        raise SystemExit('Unexpected stock outfit armor wear call sites')
    body=body.replace(b'        Hit(hit_power, hit_type);',b'        apply_wear(hit_power);').replace(b'        Hit(NewHitPower, hit_type);',b'        apply_wear(NewHitPower);')
    body=replace(body,armor_signature,armor_signature+'''
    return OXRMP_HitThroughArmor(hit_power, element, ap, add_wound, hit_type, nullptr, nullptr);
}

float CCustomOutfit::OXRMP_HitThroughArmor(float hit_power, s16 element, float ap, bool& add_wound, ALife::EHitType hit_type, float* preview_condition, float* preview_wear_input)
{
    if (preview_condition) *preview_condition=GetCondition();
    if (preview_wear_input) *preview_wear_input=-1.f;
    const auto apply_wear=[&](float power)
    {
        if (!preview_condition) { Hit(power, hit_type); return; }
        // Stock CCustomOutfit::Hit followed by CInventoryItem::ChangeCondition,
        // same float multiply, negate, addition and clamp. Do not call Hit,
        // SetCondition or any event while computing the private preview.
        if (preview_wear_input) *preview_wear_input=power;
        power *= GetHitImmunity(hit_type);
        *preview_condition += -power;
        clamp(*preview_condition, 0.f, 1.f);
    };''','same original effective hit and single stock wear operation')
    return data[:start]+body+data[end:]


def private_model_owner_edits(data):
    # The detached Medusa owns the same validated renderer pointer and name
    # pair as the existing managed stock gear classes. A template friend is
    # necessary for both supported stock client implementations. Do not
    # expose NameVisual publicly or invoke the ordinary model reloader.
    data=replace(data,'namespace oxrmp::guest_actor { class PreparedView; }','namespace oxrmp::guest_actor { class PreparedView; }\nnamespace oxrmp::native_guest { class HostParticipant; }\nnamespace oxrmp::managed_supply { class LocalPM; template<class> class LocalStock; class LocalJacket; class LocalEcho; template<class> class LocalMedusa; }','native model+AI resource owner')
    return replace(data,'    friend class oxrmp::guest_actor::PreparedView;', '    friend class oxrmp::guest_actor::PreparedView;\n    friend class oxrmp::native_guest::HostParticipant;\n    friend class oxrmp::managed_supply::LocalPM;\n    template<class> friend class oxrmp::managed_supply::LocalStock;\n    friend class oxrmp::managed_supply::LocalJacket;\n    friend class oxrmp::managed_supply::LocalEcho;\n    template<class> friend class oxrmp::managed_supply::LocalMedusa;','private exact model and AI location')


def artifact_party_edits(root,prior):
    out={};game=root/'src/xrGame';server=root/'src/xrServerEntities'
    def read(path):return prior[path] if path in prior else path.read_bytes()
    path=game/'Artefact.h'
    out[path]=replace(read(path),'    virtual void shedule_Update(u32 dt);',
        '    virtual void shedule_Update(u32 dt);\n    float shedule_Scale() const override;','preserve original stock artifact scheduler interface')
    path=game/'Artefact.cpp'
    data=replace(read(path),'#include "Artefact.h"','#include "Artefact.h"\n#include "managed_artifact_hooks.hpp"','actual owner-only artifact proximity')
    data=replace(data,'void CArtefact::shedule_Update(u32 dt)',"""float CArtefact::shedule_Scale() const
{
    return oxrmp::managed_artifact_world::schedule_scale(*this,inherited::shedule_Scale());
}

void CArtefact::shedule_Update(u32 dt)""",'stock scheduling scale, no new artifact workload or fast-mode switch')
    out[path]=replace(data,'if (m_parent->Position().distance_to(Device.vCameraPosition) > 40.0f)',
        'if (m_parent->Position().distance_to(Device.vCameraPosition) > 40.0f &&\n            !oxrmp::managed_artifact_world::guest_inside_blink_distance(*m_parent,40.0f))',
        'exact original distance to rare stock hidden artifact blink')
    path=server/'xrServer_Objects_ALife_Items.h'
    out[path]=replace(read(path),'class CSE_ALifeItemPDA : public CSE_ALifeItem',"""// Exact existing stock Luabind server artifact wrapper, no ABI/layout change.
#define OXRMP_ARTIFACT_WRAPPER_WITNESS_PRESENT 1
namespace oxrmp::managed_artifact_stock {
bool OXRMP_ManagedArtefactScriptWrapper(const CSE_ALifeItemArtefact&) noexcept;
}
class CSE_ALifeItemPDA : public CSE_ALifeItem""",'actual compiled original artifact wrapper query')
    path=server/'xrServer_Objects_ALife_Items_script.cpp'
    data=replace(read(path),'#include "xrServer_script_macroses.h"','#include "xrServer_script_macroses.h"\n#include <typeinfo>','exact artifact RTTI query')
    out[path]=replace(data,'void CSE_ALifeItemArtefact::script_register(lua_State* luaState)',"""namespace oxrmp::managed_artifact_stock {
bool OXRMP_ManagedArtefactScriptWrapper(const CSE_ALifeItemArtefact& entity) noexcept
{
    return typeid(entity)==typeid(CWrapperAbstractItem<CSE_ALifeItemArtefact>);
}
}
void CSE_ALifeItemArtefact::script_register(lua_State* luaState)""",'query exact type at actual Lua wrapper registration translation unit')
    return out


def edits(root,prior):
    out={};game=root/'src/xrGame';physics=root/'src/xrPhysics';engine=root/'src/xrEngine'
    def source(path):return prior[path] if path in prior else path.read_bytes()
    path=game/'CharacterPhysicsSupport.h';data=replace(source(path),'namespace oxrmp::guest_actor { class Prepared; }',
        'namespace oxrmp::guest_actor { class Prepared; }\nnamespace oxrmp::native_guest { class HostParticipant; }','native private host controller friend')
    data=replace(data,'    friend class oxrmp::guest_actor::Prepared;\n    enum class PreparedRole : u8 { ordinary, single_resource };',
        '    friend class oxrmp::guest_actor::Prepared;\n    friend class oxrmp::native_guest::HostParticipant;\n    enum class PreparedRole : u8 { ordinary, single_resource, host_resource };','separate actual host resource role')
    out[path]=replace(data,'    static CCharacterPhysicsSupport* prepare_detached_single(CEntityAlive* actor);',
        '    static CCharacterPhysicsSupport* prepare_detached_single(CEntityAlive* actor);\n    static CCharacterPhysicsSupport* prepare_host_single(CEntityAlive* actor);','private active-world resource allocation')
    path=game/'CharacterPhysicsSupport.cpp';data=replace(source(path),'CCharacterPhysicsSupport::CCharacterPhysicsSupport(EType atype, CEntityAlive* aentity, PreparedRole role)',
        '''CCharacterPhysicsSupport* CCharacterPhysicsSupport::prepare_host_single(CEntityAlive* actor)
{
    if (!actor || !physics_world() || physics_world()->Processing()) return nullptr;
    return xr_new<CCharacterPhysicsSupport>(etActor, actor, PreparedRole::host_resource);
}

CCharacterPhysicsSupport::CCharacterPhysicsSupport(EType atype, CEntityAlive* aentity, PreparedRole role)''','actual host native controller constructor')
    out[path]=replace(data,'    if (role == PreparedRole::single_resource)\n    {', '''    if (role == PreparedRole::host_resource)
    {
        R_ASSERT(atype==etActor && physics_world() && !physics_world()->Processing());
        m_PhysicMovementControl->AllocatePreparedHostActorCharacter();
        m_PhysicMovementControl->SetRestrictionType(rtActor);
        m_PhysicMovementControl->SetPhysicsRefObject(aentity);
        return;
    }
    if (role == PreparedRole::single_resource)
    {''','no legacy origin SetPosition or body creation')
    path=game/'PHMovementControl.h';data=replace(source(path),'    friend class oxrmp::guest_actor::Prepared;',
        '''    friend class oxrmp::guest_actor::Prepared;
    friend class oxrmp::native_guest::HostParticipant;
    bool host_resource_dormant(const CPhysicsShellHolder* owner,const Fvector& foot) const noexcept;
    bool refresh_host_resource_position(const CPhysicsShellHolder* owner,const Fvector& foot) noexcept;''','private exact host dormant controller evidence')
    data=replace(data,'namespace oxrmp::guest_actor { class Prepared; namespace body_config { struct Config; } }',
        'namespace oxrmp::guest_actor { class Prepared; namespace body_config { struct Config; } }\nnamespace oxrmp::native_guest { class HostParticipant; }','host owner declaration')
    out[path]=replace(data,'    void AllocatePreparedSingleActorCharacter();','    void AllocatePreparedSingleActorCharacter();\n    void AllocatePreparedHostActorCharacter();','explicit native host allocator')
    path=game/'PHMovementControl.cpp';out[path]=replace(source(path),'bool CPHMovementControl::prepared_dormant_single(const CPhysicsShellHolder* owner) const noexcept', '''void CPHMovementControl::AllocatePreparedHostActorCharacter()
{
    R_ASSERT(!m_character && physics_world() && !physics_world()->Processing());
    m_character=create_actor_character(true);
    eCharacterType=actor;
    m_character->SetMas(fMass); // no native ODE body, no origin SetPosition
}

bool CPHMovementControl::host_resource_dormant(const CPhysicsShellHolder* owner,const Fvector& foot) const noexcept
{
    if (!owner || pObject!=static_cast<const IGameObject*>(owner) || eCharacterType!=actor || !m_character || !physics_world() ||
        m_capture || m_character->PhysicsRefObject()!=owner || m_character->RestrictionType()!=rtActor ||
        m_character->b_exist || m_character->get_body() || m_character->dSpace() || m_character->is_active() ||
        m_character->GetSpatialData().node_ptr || !g_pGamePersistent ||
        m_character->GetSpatialData().space!=&g_pGamePersistent->SpatialSpacePhysic) return false;
    const auto* actor_resource=m_character->CastActorCharacter();
    return actor_resource && actor_resource->prepared_single_mode() &&
        _valid(foot) && _valid(vPosition) && vPosition.distance_to_sqr(foot)<=.0005f*.0005f;
}

bool CPHMovementControl::refresh_host_resource_position(const CPhysicsShellHolder* owner,const Fvector& foot) noexcept
{
    if (!host_resource_dormant(owner,vPosition) || !_valid(foot)) return false;
    vPosition.set(foot);vVelocity.set(0,0,0);fActualVelocity=0.f;
    trying_times[0]=trying_times[1]=trying_times[2]=trying_times[3]=u32(-1);
    for(auto& pose:trying_poses)pose.set(vPosition);
    return host_resource_dormant(owner,foot);
}

bool CPHMovementControl::prepared_dormant_single(const CPhysicsShellHolder* owner) const noexcept''','real host controller cache, no empty native body position read')
    path=physics/'IPHWorld.h';out[path]=replace(source(path),'XRPHYSICS_API void destroy_physics_world();',
        'XRPHYSICS_API void destroy_physics_world();\nXRPHYSICS_API bool OXRMP_host_resource_world_exact(const IPHWorld*,const CObjectSpace*,const CObjectList*) noexcept;','actual non-prepared current host world proof')
    path=physics/'PHWorld.h';out[path]=replace(source(path),'    bool PreparedOnly() const noexcept { return oxrmp_prepared_only; }',
        '    bool PreparedOnly() const noexcept { return oxrmp_prepared_only; }\n    bool OXRMP_HostResourcesExact(const CObjectSpace* os,const CObjectList* lo) const noexcept\n    { return !PreparedOnly() && b_exist && oxrmp_frame_registered && !b_processing && !b_world_freezed && os && lo && m_object_space==os && m_level_objects==lo; }','exact existing ordinary solver identity')
    path=physics/'PHWorld.cpp';out[path]=source(path)+b'\nbool OXRMP_host_resource_world_exact(const IPHWorld* world,const CObjectSpace* os,const CObjectList* lo) noexcept\n{ return ph_world && world==ph_world && ph_world->OXRMP_HostResourcesExact(os,lo); }\n'
    path=game/'GameObject.h';out[path]=private_model_owner_edits(source(path))
    # Real passive outfit parameters are the same original native loader
    # body. Generic object/scripting, actor visual swap, HUD and bone reload
    # remain outside the protected local item resource constructor.
    path=game/'CustomOutfit.h';out[path]=replace(source(path),'    using inherited = CInventoryItemObject;',
        '    using inherited = CInventoryItemObject;\nprotected:\n    void OXRMP_LoadOutfitParameters(LPCSTR section);\n    float OXRMP_HitThroughArmor(float power, s16 element, float ap, bool& add_wound, ALife::EHitType type, float* preview_condition, float* preview_wear_input);','share original local outfit parameters and stock armor effect preview')
    path=game/'CustomOutfit.cpp';out[path]=replace(source(path),'    inherited::Load(section);\n\n    m_HitTypeProtection[ALife::eHitTypeBurn]',
        '    inherited::Load(section);\n    OXRMP_LoadOutfitParameters(section);\n}\n\nvoid CCustomOutfit::OXRMP_LoadOutfitParameters(LPCSTR section)\n{\n    m_HitTypeProtection[ALife::eHitTypeBurn]','ordinary and private load use the exact same original values')
    out[path]=armor_preview_edits(out[path])
    # Passive protected Echo detector owns no global Feel::Touch relcase,
    # detector HUD, sound or reveal operation. Ordinary stock constructors
    # and Load retain their original registration and active behavior.
    path=engine/'pure_relcase.h';out[path]=replace(source(path),'    virtual ~pure_relcase();',
        'protected:\n    bool OXRMP_UnregisteredRelcase() const noexcept { return m_ID < 0; }\npublic:\n    virtual ~pure_relcase();','detached detector relcase readback')
    path=engine/'Feel_Touch.h';out[path]=replace(source(path),'    explicit Touch(bool detached_preparation) : pure_relcase(&Touch::feel_touch_relcase, !detached_preparation) {}',
        '    explicit Touch(bool detached_preparation) : pure_relcase(&Touch::feel_touch_relcase, !detached_preparation) {}\n    bool OXRMP_UnregisteredTouch() const noexcept { return OXRMP_UnregisteredRelcase(); }','detached detector touch readback')
    path=game/'CustomDetector.h';data=replace(source(path),'public:\n    xr_map<K*, ITEM_INFO> m_ItemInfos;',
        'public:\n    CDetectList() = default;\n    explicit CDetectList(bool detached) : Feel::Touch(detached) {}\n    xr_map<K*, ITEM_INFO> m_ItemInfos;\n    bool OXRMP_DetachedEmpty() const noexcept { return OXRMP_UnregisteredTouch() && m_TypesMap.empty() && m_ItemInfos.empty() && feel_touch.empty() && q_nearest.empty() && feel_touch_disable.empty(); }','exact inert detector list constructor and inverse')
    data=replace(data,'const std::function<ITEM_TYPE(const shared_str&)>& custom_defaults_handler = {})',
        'const std::function<ITEM_TYPE(const shared_str&)>& custom_defaults_handler = {}, bool load_sounds = true)','reviewed detached detector metadata-only stock load')
    data=replace(data,'            HUD_SOUND_ITEM::LoadSound(sect, temp, item_type.detect_snds, SOUND_TYPE_ITEM);',
        '            if (load_sounds) HUD_SOUND_ITEM::LoadSound(sect, temp, item_type.detect_snds, SOUND_TYPE_ITEM);','no private global sound playback resources')
    data=replace(data,'    void destroy()\n    {',"""    bool OXRMP_DetachedConfigured() const noexcept
    {
        if (!OXRMP_UnregisteredTouch() || m_TypesMap.empty() || !m_ItemInfos.empty() ||
            !feel_touch.empty() || !q_nearest.empty() || !feel_touch_disable.empty()) return false;
        for (const auto& pair : m_TypesMap) if (!pair.second.detect_snds.sounds.empty()) return false;
        return true;
    }
    void OXRMP_ClearDetachedMetadata() { VERIFY(OXRMP_UnregisteredTouch() && m_ItemInfos.empty()); m_TypesMap.clear(); }
    void destroy()
    {""",'exact detached metadata inverse')
    data=replace(data,'public:\n    void scan(Fvector detector_position, const IGameObject* parent);',
        'public:\n    CZoneList() = default;\n    explicit CZoneList(bool detached) : CDetectList<CCustomZone>(detached) {}\n    void scan(Fvector detector_position, const IGameObject* parent);','ordinary or detached zone list')
    data=replace(data,'public:\n    // returns nearest artefact and relative detector signal power',
        'public:\n    CAfList() = default;\n    explicit CAfList(bool detached) : CDetectList<CArtefact>(detached) {}\n    bool OXRMP_DetachedContact(CArtefact* a) { return OXRMP_DetachedConfigured() && a && feel_touch_contact(a); }\n    std::pair<CArtefact*,float> OXRMP_ScanDetached(Fvector, const IGameObject*, float, const xr_vector<CArtefact*>&);\n    // returns nearest artefact and relative detector signal power','ordinary or detached artefact list')
    data=replace(data,'protected:\n    CUIArtefactDetectorBase* m_ui{};',
        'protected:\n    explicit CCustomDetector(bool detached) : m_artefacts(detached), m_zones(detached) {}\n    void OXRMP_LoadDetectorParameters(LPCSTR section);\n    CUIArtefactDetectorBase* m_ui{};','private detached detector original numeric loader')
    data=replace(data,'public:\n    virtual ~CCustomDetector();',
        'public:\n    CCustomDetector() = default;\n    virtual ~CCustomDetector();\n    bool OXRMP_StockLooseDetectorOff(float af, float zone, float visible, float decay) const noexcept\n    { return !m_bWorking && !m_ui && !m_bNeedActivation && IsHidden() && m_artefacts.m_af_rank==1 && m_artefacts.m_ItemInfos.empty() && m_zones.m_ItemInfos.empty() && m_artefacts.feel_touch.empty() && m_zones.feel_touch.empty() && m_fAfDetectRadius==af && m_fRadius==zone && m_fAfVisRadius==visible && m_fDecayRate==decay; }','read actual ordinary detector idle stock fields')
    out[path]=data
    path=game/'CustomDetector.cpp';data=replace(source(path),'    m_fAfDetectRadius = pSettings->read_if_exists(section, "af_radius", 30.0f);\n    m_fRadius = pSettings->read_if_exists(section, "radius", m_fAfDetectRadius);\n    m_fAfVisRadius = pSettings->read_if_exists(section, "af_vis_radius", 3.0f);\n\n    m_fDecayRate = pSettings->read_if_exists(section, "decay_rate", 0.0f); //Alundaio',
        '    OXRMP_LoadDetectorParameters(section);','stock calls identical original detector numeric load')
    out[path]=replace(data,'void CCustomDetector::shedule_Update(u32 dt)',
        'void CCustomDetector::OXRMP_LoadDetectorParameters(LPCSTR section)\n{\n    m_fAfDetectRadius = pSettings->read_if_exists(section, "af_radius", 30.0f);\n    m_fRadius = pSettings->read_if_exists(section, "radius", m_fAfDetectRadius);\n    m_fAfVisRadius = pSettings->read_if_exists(section, "af_vis_radius", 3.0f);\n    m_fDecayRate = pSettings->read_if_exists(section, "decay_rate", 0.0f);\n}\n\nvoid CCustomDetector::shedule_Update(u32 dt)','same actual detector numeric values, no HUD/sound/list load')
    # Transient checked native contact list; no registration, callbacks,
    # map markers, sounds or persistent raw artefact pointers.
    path=game/'CustomDetector.cpp';data=out[path]
    out[path]=data+b"""
std::pair<CArtefact*,float> CAfList::OXRMP_ScanDetached(Fvector position,const IGameObject* owner,float visibility,const xr_vector<CArtefact*>& actual)
{
    if (!OXRMP_DetachedConfigured() || !owner || actual.size()>64) return {};
    struct Clear { CAfList& list; ~Clear(){list.m_ItemInfos.clear();} } clear{*this};
    for (auto* a : actual)
    {
        if (!a || a->H_Parent() || !feel_touch_contact(a)) return {};
        auto found=m_TypesMap.find(a->cNameSect());
        if (found==m_TypesMap.end()) return {};
        auto inserted=m_ItemInfos.try_emplace(a);
        if (!inserted.second) return {};
        inserted.first->second.curr_ref=&found->second;
    }
    // Same native nearest distance/radius and stock SwitchVisibility(true)
    // code. update_sound sees no loaded sound rows and simply returns.
    return scan(position,owner,visibility);
}
"""
    path=game/'SimpleDetector.h';out[path]=replace(source(path),'protected:\n    void Scan() override;',
        'protected:\n    explicit CSimpleDetector(bool detached) : CCustomDetector(detached) { m_artefacts.m_af_rank = 1; }\n    void Scan() override;','native detached Echo subtype')
    path=game/'ParticlesPlayer.h';out[path]=replace(source(path),'    void net_SpawnParticles();',
        '    void net_SpawnParticles();\n    bool OXRMP_ParticleOwner(const IGameObject* expected) const noexcept { return expected && m_self_object==expected; }','exact stock artifact particle owner')
    path=game/'Artefact.h';out[path]=replace(source(path),'    bool CanBeInvisible();',
        '    bool CanBeInvisible();\n    bool OXRMP_DetectorRevealOwner() const noexcept;\n    bool OXRMP_PassiveLootOwner(const IGameObject* owner,bool lights,float range,float r,float g,float b) const noexcept;\n    const shared_str& OXRMP_DetectorIdleParticles() const noexcept { return m_sParticlesName; }','exact actual stock artefact reveal resource witness')
    path=game/'Artefact.cpp';data=replace(source(path),'#include "Artefact.h"','#include "Artefact.h"\n#include <cmath>','finite stock reveal resource check');out[path]=replace(data,'bool CArtefact::CanBeInvisible() { return (m_detectorObj != NULL); }',
        """bool CArtefact::CanBeInvisible() { return (m_detectorObj != NULL); }
bool CArtefact::OXRMP_DetectorRevealOwner() const noexcept
{
    return !H_Parent() && !m_activationObj && m_detectorObj && m_detectorObj->m_parent==this &&
        OXRMP_ParticleOwner(static_cast<const IGameObject*>(this)) &&
        (getVisible() || (!m_bLightsEnabled || (!m_pTrailLight && GEnv.Render &&
            std::isfinite(m_fTrailLightRange) && m_fTrailLightRange>0.f && m_fTrailLightRange<=100.f &&
            std::isfinite(m_TrailLightColor.r) && std::isfinite(m_TrailLightColor.g) && std::isfinite(m_TrailLightColor.b))));
}
// Actual stock OnH_A_Chield cleared the detector path, stopped its
// lights/particles. The normal just-before-destroy detach restarts them;
// require the original native owner and safe loaded recreation fields.
bool CArtefact::OXRMP_PassiveLootOwner(const IGameObject* owner,bool lights,float range,float r,float g,float b) const noexcept
{
    return owner && H_Parent()==owner && GetState()==eHidden && !IsPending() && !m_activationObj &&
        m_detectorObj && m_detectorObj->m_parent==this && !m_detectorObj->m_currPatrolPath &&
        !m_detectorObj->m_currPatrolVertex && !m_pTrailLight && m_CarringBoneID==UINT16_MAX &&
        OXRMP_ParticleOwner(static_cast<const IGameObject*>(this)) && m_bLightsEnabled==lights &&
        (!lights || (GEnv.Render && std::isfinite(range) && range>0.f && range<=100.f &&
            m_fTrailLightRange==range && std::isfinite(r) && std::isfinite(g) && std::isfinite(b) &&
            m_TrailLightColor.r==r && m_TrailLightColor.g==g && m_TrailLightColor.b==b));
}""",'no detached/scripted artifact reveal or unsafe light recreation')
    path=game/'Artefact.h';out[path]=replace(out[path],'    virtual void CreateArtefactActivation();',
        '    virtual void CreateArtefactActivation();\n    void OXRMP_LoadPassiveArtefactParameters(LPCSTR section);','shared original numeric artifact loader')
    path=game/'Artefact.cpp';out[path]=replace(out[path],
        'void CArtefact::Load(LPCSTR section)\n{\n    inherited::Load(section);',
        'void CArtefact::Load(LPCSTR section)\n{\n    inherited::Load(section);\n    OXRMP_LoadPassiveArtefactParameters(section);\n}\nvoid CArtefact::OXRMP_LoadPassiveArtefactParameters(LPCSTR section)\n{',
        'ordinary original CArtefact parameters and private passive owner')
    path=game/'GraviArtifact.h';out[path]=replace(source(path),'    virtual void Load(LPCSTR section);','    virtual void Load(LPCSTR section);\n    float OXRMP_PassiveJumpHeight() const noexcept { return m_fJumpHeight; }','exact original passive gravitation parameter readback')
    path=game/'ShootingObject.h';out[path]=replace(source(path),'class CShootingObject : public IAnticheatDumpable\n{',
        'namespace oxrmp::managed_supply { class LocalPM; template<class> class LocalStock; }\nclass CShootingObject : public IAnticheatDumpable\n{\n    friend class oxrmp::managed_supply::LocalPM;\n    template<class> friend class oxrmp::managed_supply::LocalStock;','private stock PM fire resource initialization only')
    path=engine/'xr_collide_form.h';data=replace(source(path),'class ENGINE_API CCF_Skeleton : public ICollisionForm',
        'namespace oxrmp::native_guest { class HostParticipant; }\nclass ENGINE_API CCF_Skeleton : public ICollisionForm','native private CForm owner declaration')
    data=replace(data,'    void BuildState();\n    void BuildTopLevel();',
        '    void BuildState();\n    void BuildTopLevel();\n    friend class oxrmp::native_guest::HostParticipant;\n    bool OXRMP_PrepareHostOwned(IGameObject* expected);','private explicit native CForm preflight')
    out[path]=replace(data,'    u32 dwFrame; // The model itself\n    u32 dwFrameTL; // Top level','    u32 dwFrame{u32(-1)}; // The model itself\n    u32 dwFrameTL{u32(-1)}; // Top level','initialize native CForm frame sentinels in matched build')
    path=engine/'xr_collide_form.cpp';data=source(path)
    data=replace(data,'#include "xrCore/Animation/Bone.hpp"','#include "xrCore/Animation/Bone.hpp"\n#include "ICollidable.h"\n#include <cmath>','actual local CForm ownership and finite bounds')
    out[path]=replace(data,'bool CCF_Skeleton::_RayQuery(const collide::ray_defs& Q, collide::rq_results& R)', '''bool CCF_Skeleton::OXRMP_PrepareHostOwned(IGameObject* expected)
{
    if (!expected || expected!=owner || owner->getReady() || owner->getDestroy() || owner->getEnabled() ||
        owner->getVisible() || owner->processing_enabled() || owner->H_Parent()) return false;
    auto* collidable=dynamic_cast<ICollidable*>(owner);
    auto* visual=owner->Visual();auto* k=visual?PKinematics(visual):nullptr;
    if (!collidable || collidable->GetCForm()!=this || !k || !k->LL_BoneCount() || k->LL_BoneCount()>64) return false;
    const auto& vis=visual->getVisData();
    if (!_valid(vis.box.vMin)||!_valid(vis.box.vMax)||!_valid(vis.sphere)||vis.sphere.R<=0.f ||
        vis.box.vMin.x>=vis.box.vMax.x||vis.box.vMin.y>=vis.box.vMax.y||vis.box.vMin.z>=vis.box.vMax.z) return false;
    auto det=[](const Fmatrix& m){return m.i.dotproduct(Fvector().crossproduct(m.j,m.k));};
    auto matrix_ok=[&](const Fmatrix& m){return _valid(m)&&std::isfinite(det(m))&&det(m)>EPS;};
    if (!matrix_ok(owner->XFORM())) return false;
    unsigned shapes=0;
    for(u16 i=0;i<k->LL_BoneCount();++i){
        if(!k->LL_GetBoneVisible(i))continue;
        const auto& shape=k->LL_GetData(i).shape;
        if(shape.type==SBoneShape::stNone||shape.flags.is(SBoneShape::sfNoPickable))continue;
        if(!matrix_ok(k->LL_GetTransform(i)))return false;
        if(shape.type==SBoneShape::stBox){ Fmatrix m;shape.box.xform_get(m);const auto& h=shape.box.m_halfsize;
            if(!matrix_ok(m)||!_valid(h)||h.x<=0.f||h.y<=0.f||h.z<=0.f)return false; }
        else if(shape.type==SBoneShape::stSphere){if(!_valid(shape.sphere)||shape.sphere.R<=0.f)return false;}
        else if(shape.type==SBoneShape::stCylinder){const auto& c=shape.cylinder;
            if(!_valid(c.m_center)||!_valid(c.m_direction)||c.m_direction.square_magnitude()<EPS||
                !std::isfinite(c.m_height)||!std::isfinite(c.m_radius)||c.m_height<=0.f||c.m_radius<=0.f)return false;}
        else return false;
        ++shapes;
    }
    if(!shapes)return false;
    // Real stock skeleton shapes built synchronously without a ray query or
    // spatial publication. Exact finite inputs have been checked above.
    vis_mask=0;elements.clear(); // rebuild exact current shape set, not prior mask cache
    BuildTopLevel();BuildState();
    if(elements.size()!=shapes||!_valid(bv_sphere)||bv_sphere.R<=0.f)return false;
    for(const auto& e:elements)if(!e.valid()||e.elem_id>=k->LL_BoneCount())return false;
    return true;
}

bool CCF_Skeleton::_RayQuery(const collide::ray_defs& Q, collide::rq_results& R)''','actual native CForm initialized without stock callbacks or spatial publication')
    out.update(artifact_party_edits(root,{**prior,**out}))
    return out
