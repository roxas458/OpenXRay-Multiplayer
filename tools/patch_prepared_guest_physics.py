"""Optional pinned detached character resources; never creates physics world/body."""
from patch_prepared_guest_actor import replace

def edits(root, prior):
    out={};game=root/"src/xrGame";physics=root/"src/xrPhysics"
    path=game/"CharacterPhysicsSupport.h"
    data=replace(path.read_bytes(),"class CCharacterPhysicsSupport : public CPHSkeleton, public CPHDestroyable", "namespace oxrmp::guest_actor { class Prepared; }\n\nclass CCharacterPhysicsSupport : public CPHSkeleton, public CPHDestroyable", "prepared physics friend")
    data=replace(data,"private:\n    EType m_eType;", "private:\n    friend class oxrmp::guest_actor::Prepared;\n    enum class PreparedRole : u8 { ordinary, single_resource };\n    static CCharacterPhysicsSupport* prepare_detached_single(CEntityAlive* actor);\n    EType m_eType;", "explicit single resource role, no global GameType")
    data=replace(data,"    CCharacterPhysicsSupport(EType atype, CEntityAlive* aentity);", "    CCharacterPhysicsSupport(EType atype, CEntityAlive* aentity);\n    CCharacterPhysicsSupport(EType atype, CEntityAlive* aentity, PreparedRole role);", "private-tag stock constructor overload")
    out[path]=data
    path=game/"CharacterPhysicsSupport.cpp"
    data=replace(path.read_bytes(),"CCharacterPhysicsSupport::CCharacterPhysicsSupport(EType atype, CEntityAlive* aentity)\n    :", "CCharacterPhysicsSupport::CCharacterPhysicsSupport(EType atype, CEntityAlive* aentity)\n    : CCharacterPhysicsSupport(atype, aentity, PreparedRole::ordinary) {}\n\nCCharacterPhysicsSupport* CCharacterPhysicsSupport::prepare_detached_single(CEntityAlive* actor)\n{\n    R_ASSERT(actor && !physics_world());\n    return xr_new<CCharacterPhysicsSupport>(etActor, actor, PreparedRole::single_resource);\n}\n\nCCharacterPhysicsSupport::CCharacterPhysicsSupport(EType atype, CEntityAlive* aentity, PreparedRole role)\n    :", "ordinary stock constructor remains default")
    data=replace(data,"    m_pPhysicsShell = NULL;\n    switch (atype)", """    m_pPhysicsShell = NULL;
    if (role == PreparedRole::single_resource)
    {
        R_ASSERT(atype == etActor && !physics_world());
        m_PhysicMovementControl->AllocatePreparedSingleActorCharacter();
        m_PhysicMovementControl->SetRestrictionType(rtActor);
        m_PhysicMovementControl->SetPhysicsRefObject(aentity);
        return;
    }
    switch (atype)""", "dormant explicit physics support resources only")
    out[path]=data
    path=game/"PHMovementControl.h"
    data=replace(path.read_bytes(),"    void AllocateCharacterObject(CharacterType type);", "    void AllocateCharacterObject(CharacterType type);\n    bool prepared_dormant_single(const CPhysicsShellHolder* owner) const noexcept;\nprivate:\n    friend class CCharacterPhysicsSupport;\n    void AllocatePreparedSingleActorCharacter();\npublic:", "explicit bound dormant native controller allocator")
    out[path]=data
    path=game/"PHMovementControl.cpp"
    data=replace(path.read_bytes(), '#include "xrPhysics/PHCharacter.h"', '#include "xrPhysics/PHCharacter.h"\n#include "xrPhysics/PHActorCharacter.h"\n#include "xrEngine/IGame_Persistent.h"', "actual native character proof includes")
    data=replace(data,"void CPHMovementControl::AllocateCharacterObject(CharacterType type)", """void CPHMovementControl::AllocatePreparedSingleActorCharacter()
{
    R_ASSERT(!m_character && !physics_world());
    // Explicit single-role controller, not IsGameTypeSingle() (persistent
    // world type may not yet be installed). No SetPosition: its debug path
    // reads not-yet-loaded CFORM/physics boundaries even before b_exist.
    m_character = create_actor_character(true);
    eCharacterType = actor;
    m_character->SetMas(fMass); // empty body: stores the scalar only
}

bool CPHMovementControl::prepared_dormant_single(const CPhysicsShellHolder* owner) const noexcept
{
    if (!owner || pObject != static_cast<const IGameObject*>(owner) || eCharacterType != actor || !m_character || physics_world()) return false;
    auto* actor_resource = m_character->CastActorCharacter();
    return actor_resource && actor_resource->prepared_single_mode() &&
        !m_character->b_exist && !m_character->get_body() && !m_character->dSpace() && !m_character->is_active() &&
        m_character->RestrictionType() == rtActor && m_character->PhysicsRefObject() == owner && !m_capture &&
        !m_character->GetSpatialData().node_ptr && g_pGamePersistent &&
        m_character->GetSpatialData().space == &g_pGamePersistent->SpatialSpacePhysic;
}

void CPHMovementControl::AllocateCharacterObject(CharacterType type)""", "actual native controller exists, no ODE or spatial registration")
    out[path]=data
    path=physics/"PHActorCharacter.h"
    out[path]=replace(path.read_bytes(),"    CPHActorCharacter(bool single_game);", "    CPHActorCharacter(bool single_game);\n    bool prepared_single_mode() const noexcept { return b_single_game; }", "verify actual single-game native character choice")
    path=game/"PHSoundPlayer.h"
    out[path]=replace(path.read_bytes(),"    virtual ~CPHSoundPlayer();", "    virtual ~CPHSoundPlayer();\n    bool prepared_empty_for(const CPhysicsShellHolder* owner) const noexcept { return m_object == owner && !m_sound._get(); }", "actual holder/embedded sound owner and empty handle")
    path=game/"PHSoundPlayer.cpp"
    out[path]=replace(path.read_bytes(),"    m_sound.stop();\n    m_object = NULL;", "    // A genuinely empty detached resource with no sound manager has nothing to stop.\n    // Keep ordinary sound-manager checks and all real source teardown unchanged.\n    if (GEnv.Sound || m_sound._get()) m_sound.stop();\n    m_object = NULL;", "empty sound resource teardown with absent sound manager")
    path=game/"material_manager.h"
    out[path]=replace(path.read_bytes(),"    virtual ~CMaterialManager();", "    virtual ~CMaterialManager();\n    bool prepared_for(const IGameObject* owner,const CPHMovementControl* movement) const noexcept\n    { return m_object == owner && m_movement_control == movement && m_my_material_idx == GAMEMTL_NONE_IDX; }", "real material manager owner/movement without loading material")
    path=game/"entity_alive.h"
    out[path]=replace(prior[path],"    virtual CEntityConditionSimple* create_entity_condition(CEntityConditionSimple* ec);", "    virtual CEntityConditionSimple* create_entity_condition(CEntityConditionSimple* ec);\n    bool prepare_detached_material();\n    bool prepared_material_intact() const noexcept;", "separate material init, never rerun condition constructor")
    path=game/"entity_alive.cpp"
    out[path]=replace(prior[path],"IFactoryObject* CEntityAlive::_construct()", """bool CEntityAlive::prepare_detached_material()
{
    auto* support = character_physics_support();
    if (m_material_manager || !support || !support->movement()) return false;
    m_material_manager = xr_new<CMaterialManager>(this, support->movement());
    return prepared_material_intact();
}

bool CEntityAlive::prepared_material_intact() const noexcept
{
    const auto* support = character_physics_support();
    return m_material_manager && support && m_material_manager->prepared_for(this, support->movement());
}

IFactoryObject* CEntityAlive::_construct()""", "separate one-time actor material init, preserve prior detached constructor")
    path=game/"step_manager.h"
    data=replace(path.read_bytes(),"    CEntityAlive* m_object;", "    CEntityAlive* m_object{};", "detached unbound step resource")
    out[path]=replace(data,"    virtual IFactoryObject* _construct();", "    virtual IFactoryObject* _construct();\n    bool prepared_for(const CEntityAlive* owner) const noexcept { return m_object == owner; }", "verify actual step resource one-time owner")
    return out
