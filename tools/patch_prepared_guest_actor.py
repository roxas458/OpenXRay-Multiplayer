"""Exact pinned stock constructor/resource edits; no generic spawn or game route."""

def replace(data, old, new, label):
    nl=b"\r\n" if b"\r\n" in data else b"\n"
    old=old.encode().replace(b"\n",nl)
    new=new.encode().replace(b"\n",nl)
    if data.count(old)!=1:
        raise SystemExit("Unexpected native guest preparation context: "+label)
    return data.replace(old,new,1)

def actor_cpp(data):
    data=replace(data,"CActor::CActor() : CEntityAlive(), current_ik_cam_shift(0)",
        "CActor::CActor() : CActor(false) {}\nCActor::CActor(bool detached_preparation) : CEntityAlive(detached_preparation), Feel::Touch(detached_preparation), current_ik_cam_shift(0)","constructor")
    data=replace(data,"    // Cameras\n    cameras[eacFirstEye]", "    // Cameras\n    for (auto& camera : cameras) camera = nullptr;\n    cameras[eacFirstEye]","camera slots")
    # Preserve the exact stock branch (including camera order and PSP policy).
    start='    if (strstr(Core.Params, "-psp"))'
    end='    cameras[eacFixedLookAt]->Load("actor_look_cam");'
    nl=b"\r\n" if b"\r\n" in data else b"\n"
    if data.count(start.encode())!=1 or data.count(end.encode())!=1: raise SystemExit("Unexpected ordinary actor camera context")
    a=data.index(start.encode());b=data.index(end.encode(),a)+len(end)
    block=data[a:b].decode().replace("\r\n","\n")
    data=replace(data,block,"    if (!detached_preparation)\n    {\n"+"\n".join("    "+line if line else "" for line in block.splitlines())+"\n    }","ordinary cameras")
    data=replace(data,'    Device.seqRender.Add(this, REG_PRIORITY_LOW);','    if (!detached_preparation) Device.seqRender.Add(this, REG_PRIORITY_LOW);',"debug renderer")
    data=replace(data,'    m_pPhysicsShell = NULL;\n\n    m_fFeelGrenadeRadius', '    m_pPhysicsShell = NULL;\n    m_pPhysics_support = nullptr;\n\n    m_fFeelGrenadeRadius',"physics pointer")
    data=replace(data,'    m_memory = GEnv.isDedicatedServer ? 0 : xr_new<CActorMemory>(this);',
        '    // CActorMemory immediately registers its vision_client scheduler.\n    m_memory = (GEnv.isDedicatedServer || detached_preparation) ? 0 : xr_new<CActorMemory>(this);',"actor memory")
    data=replace(data,'    Device.seqRender.Remove(this);','    // A prepared actor owns only first eye; it never registered.\n    if (cameras[eacLookAt]) Device.seqRender.Remove(this);',"debug teardown")
    return data+b"\n#include \"prepared_guest_actor.inc\"\n"

def game_object_cpp(data):
    data=replace(data,'CGameObject::CGameObject() : SpatialBase(g_pGamePersistent->SpatialSpace), scriptBinder(this)',
        'CGameObject::CGameObject() : CGameObject(false) {}\nCGameObject::CGameObject(bool detached_preparation) : SpatialBase(g_pGamePersistent->SpatialSpace), scriptBinder(this)',"stock object constructor")
    data=replace(data,'    m_ai_location = !GEnv.isDedicatedServer ? xr_new<CAI_ObjectLocation>() : 0;',
        '    // The location ctor lazily initializes CAI_Space and EF assets.\n    m_ai_location = (!GEnv.isDedicatedServer && !detached_preparation) ? xr_new<CAI_ObjectLocation>() : 0;',"detached native object location")
    data=replace(data,'    m_ini_file = 0;\n    m_spawned = false;\n}', '    m_ini_file = 0;\n    m_spawned = false;\n    m_story_id = ALife::_STORY_ID(-1);\n}',"invalid unspawned story identity")
    return replace(data,'        GEnv.Render->model_Delete(renderable.visual);\n        NameVisual = nullptr;',
        '        if (renderable.visual) GEnv.Render->model_Delete(renderable.visual);\n        NameVisual = nullptr;',"empty model teardown")

def edits(root):
    out={}
    path=root/"src/xrGame/Actor.h"
    data=replace(path.read_bytes(),"class CActor : public CEntityAlive,",
        "namespace oxrmp::guest_actor { class Prepared; class PreparedView; }\n\nclass CActor : public CEntityAlive,","friend declaration")
    out[path]=replace(data,"    friend class CActorCondition;",
        "    friend class CActorCondition;\n    friend class oxrmp::guest_actor::Prepared;\n    friend class oxrmp::guest_actor::PreparedView;\n    explicit CActor(bool detached_preparation);","private staging constructor")
    # Explicit protected constructor propagation avoids any global/thread-local
    # suppression which an unrelated native factory could accidentally inherit.
    for stem,cls in (("GameObject","CGameObject"),("PhysicsShellHolder","CPhysicsShellHolder"),
                     ("Entity","CEntity"),("entity_alive","CEntityAlive")):
        path=root/("src/xrGame/"+stem+".h")
        data=path.read_bytes()
        old="    "+cls+"();"
        data=replace(data,old,"protected:\n    explicit "+cls+"(bool detached_preparation);\npublic:\n"+old,cls+" constructor access")
        if cls=="CGameObject":
            data=replace(data,"class CGameObject : public IGameObject,",
                "namespace oxrmp::guest_actor { class PreparedView; }\n\nclass CGameObject : public IGameObject,","explicit private visual owner")
            data=replace(data,"    shared_str NameVisual;", "    shared_str NameVisual;\n    friend class oxrmp::guest_actor::PreparedView;","exact private model name owner")
        if cls=="CEntity":
            data=replace(data,"    CEntityConditionSimple* m_entity_condition;",
                "    CEntityConditionSimple* m_entity_condition{};","partial condition teardown")
        out[path]=data
    path=root/"src/xrGame/PhysicsShellHolder.cpp"
    out[path]=replace(path.read_bytes(),"CPhysicsShellHolder::CPhysicsShellHolder()\n{\n    init();\n}",
        "CPhysicsShellHolder::CPhysicsShellHolder() : CPhysicsShellHolder(false) {}\nCPhysicsShellHolder::CPhysicsShellHolder(bool detached_preparation) : CGameObject(detached_preparation)\n{\n    if (!detached_preparation) init();\n    else\n    {\n        // CPHSoundPlayer teardown requires a real sound manager even unloaded.\n        m_pPhysicsShell = nullptr;\n        m_phSoundPlayer = nullptr;\n        b_sheduled = false;\n    }\n}","physics holder")
    path=root/"src/xrGame/Entity.cpp"
    out[path]=replace(path.read_bytes(),"CEntity::CEntity() { m_registered_member = false; }",
        "CEntity::CEntity() : CEntity(false) {}\nCEntity::CEntity(bool detached_preparation) : CPhysicsShellHolder(detached_preparation) { m_registered_member = false; if (detached_preparation) { m_level_death_time=0; m_game_death_time=0; m_killer_id=u16(-1); } }","entity")
    path=root/"src/xrGame/entity_alive.cpp"
    out[path]=replace(path.read_bytes(),"CEntityAlive::CEntityAlive()\n    : m_bMobility",
        "CEntityAlive::CEntityAlive() : CEntityAlive(false) {}\nCEntityAlive::CEntityAlive(bool detached_preparation)\n    : CEntity(detached_preparation), m_bMobility","alive entity")
    path=root/"src/xrEngine/pure_relcase.h"
    data=replace(path.read_bytes(),"    pure_relcase(void (class_type::*function_to_bind)(IGameObject*))\n    {",
        "    pure_relcase(void (class_type::*function_to_bind)(IGameObject*), bool register_callback = true) : m_ID(-1)\n    {\n        if (!register_callback) return;","unregistered relcase")
    out[path]=data
    path=root/"src/xrEngine/pure_relcase.cpp"
    out[path]=replace(path.read_bytes(),"    if (g_pGameLevel)\n", "    if (g_pGameLevel && m_ID >= 0)\n","relcase sentinel teardown")
    path=root/"src/xrEngine/Feel_Touch.h"
    out[path]=replace(path.read_bytes(),"    Touch();", "protected:\n    explicit Touch(bool detached_preparation) : pure_relcase(&Touch::feel_touch_relcase, !detached_preparation) {}\npublic:\n    Touch();","explicit unregistered touch")
    path=root/"src/xrEngine/IRenderable.cpp"
    out[path]=replace(path.read_bytes(),"    GEnv.Render->model_Delete(renderable.visual);",
        "    if (renderable.visual) GEnv.Render->model_Delete(renderable.visual);","empty native renderable teardown")
    return out
