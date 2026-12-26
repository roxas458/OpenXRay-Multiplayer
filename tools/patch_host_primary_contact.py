"""Explicit actual actor0 primary contact-only native solver fixture."""
from patch_prepared_guest_actor import replace

def edits(root,prior):
    out={};physics=root/'src/xrPhysics'
    path=physics/'IPHWorld.h'
    anchor='XRPHYSICS_API bool oxrmp_destroy_host_participant_body(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*) noexcept;'
    out[path]=replace(prior[path],anchor,anchor+'''
struct OXRMPHostPrimaryContactSample {u64 joints,last_step;};
XRPHYSICS_API bool oxrmp_arm_host_actor0_primary_contact(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,CPHCharacter*,IPhysicsShellHolder*) noexcept;
enum class OXRMPHostContactKind : u8 {stalker,boar,flesh,blind_dog,zombie,snork,pseudodog,fracture,tushkano};
struct OXRMPHostStalkerContact {CPHCharacter* body;IPhysicsShellHolder* owner;OXRMPHostContactKind kind{OXRMPHostContactKind::stalker};u64 cls{};};
XRPHYSICS_API bool oxrmp_set_host_stalker_contacts(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,const OXRMPHostStalkerContact*,u32) noexcept;
XRPHYSICS_API void oxrmp_clear_host_stalker_contacts() noexcept;
XRPHYSICS_API bool oxrmp_read_host_actor0_primary_contact(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,CPHCharacter*,IPhysicsShellHolder*,OXRMPHostPrimaryContactSample&) noexcept;''','actual local actor0 pair only')
    path=physics/'PHWorld.h';data=replace(prior[path],'    bool HostBodyWorldExact(const CObjectSpace*,const CObjectList*) noexcept;', '''    bool HostBodyWorldExact(const CObjectSpace*,const CObjectList*) noexcept;
    struct HostContactPair {u16 id{u16(-1)}; IGameObject* object{}; IPhysicsShellHolder* owner{}; CPHActorCharacter* body{}; dBodyID ode{}; u64 creation{},joints{},last_step{}; const void* story_form{}; const void* story_skin{}; const void* managed_form{}; const void* managed_skin{}; bool cold{},revoked{};};
    HostContactPair oxrmp_host_contact{};
    struct HostStalkerPair {u16 id{u16(-1)};IGameObject* object{};IPhysicsShellHolder* owner{};CPHCharacter* body{};dBodyID ode{};dGeomID space{};u64 creation{};const void* form{};const void* skin{};OXRMPHostContactKind kind{OXRMPHostContactKind::stalker};u64 cls{};};
    HostStalkerPair oxrmp_host_stalkers[8]{};
    u32 oxrmp_host_stalker_frame{};
    u64 oxrmp_host_stalker_step{};
    CPHObject* oxrmp_current_primary_other{};
    bool HostStalkerCurrent(const HostStalkerPair&) noexcept;
    HostStalkerPair* HostStalkerAllowed(CPHObject*) noexcept;
    CPHObject* oxrmp_step_colliding{};
    const dContact* oxrmp_current_primary_contact{};
    bool ArmHostPrimaryPairCore(CPHCharacter*, IPhysicsShellHolder*, bool cold) noexcept;
    bool HostPrimaryBodyCurrent(CPHActorCharacter*, IPhysicsShellHolder*, bool managed,bool cold) noexcept;
    bool HostPrimaryPairResourcesCurrent() noexcept;''','exact private current ordinary actor0 native contact pair')
    data=replace(data,'    bool HostBootstrapPairDenied(const CPHObject*,const CPHObject*) const noexcept;', '''    bool HostBootstrapPairDenied(const CPHObject*,const CPHObject*) const noexcept;
    bool ArmHostPrimaryPair(CPHCharacter*, IPhysicsShellHolder*) noexcept;
    bool TryHostPrimaryStance(const CObjectSpace*,const CObjectList*,CPHCharacter*,IPhysicsShellHolder*,CPHCharacter*,IPhysicsShellHolder*,const Fvector&,const Fvector&) noexcept;
    void ClearHostPrimaryPair() noexcept;
    bool SetHostStalkerContacts(const OXRMPHostStalkerContact*,u32) noexcept;
    void ClearHostStalkerContacts() noexcept;
    void RetireHostStalkerContact(const CPHObject*) noexcept;
    bool HostPrimaryPairAllowed(CPHObject*,CPHObject*,dGeomID,dGeomID) noexcept;
    bool BeginHostPrimaryContact(const dContact*) noexcept;
    void EndHostPrimaryContact(const dContact*) noexcept;
    bool IsHostPrimaryContact(const CPHObject*,const dContact*) const noexcept;
    void RecordHostPrimaryJoint(const dContact*) noexcept;
    bool ReadHostPrimaryPair(CPHCharacter*,IPhysicsShellHolder*,OXRMPHostPrimaryContactSample&) noexcept;''','bounded local native contact owner/receipt')
    out[path]=data
    path=physics/'PHWorld.cpp';data=prior[path]
    anchor='        obj->Collide();';assert data.count(anchor.encode())>=1
    data=data.replace(anchor.encode(),b'''        {if(oxrmp_step_colliding)std::abort();oxrmp_step_colliding=obj;
         struct EndStepContact{CPHObject*& current;~EndStepContact(){current=nullptr;}}end{oxrmp_step_colliding};obj->Collide();}''',1)
    data=replace(data,'    if (oxrmp_host_body || oxrmp_host_body_phase!=HostBodyPhase::empty) std::abort();',
        '    if (oxrmp_host_body || oxrmp_host_body_phase!=HostBodyPhase::empty) std::abort();\n    if(oxrmp_host_contact.body||oxrmp_step_colliding||oxrmp_current_primary_contact||oxrmp_current_primary_other)std::abort();\n    for(const auto& row:oxrmp_host_stalkers)if(row.body)std::abort();','no retained native pair across world destroy')
    out[path]=data+b'\n#include "native_host_primary_contact_world.inc"\n'
    path=physics/'PHSimpleCharacter.h';out[path]=replace(prior[path],'    virtual dGeomID dSpacedGeom() { return (dGeomID)m_space; }',
        '    virtual dGeomID dSpacedGeom() { return (dGeomID)m_space; }\n    bool HostPrimaryGeom(dGeomID) const noexcept;','actual solid primary geom identity only')
    path=physics/'PHSimpleCharacter.cpp';data=replace(prior[path],'void CPHSimpleCharacter::InitContact(dContact* c, bool& do_collide, u16 material_idx_1, u16 material_idx_2)\n{',
        'void CPHSimpleCharacter::InitContact(dContact* c, bool& do_collide, u16 material_idx_1, u16 material_idx_2)\n{\n    const bool suppress_pair_damage=ph_world&&ph_world->IsHostPrimaryContact(this,c);','exact local contact-only scope')
    for call,count in (('UpdateStaticDamage(c, tri_material, bo1);',2),('UpdateDynamicDamage(c, obj_material_idx, b, bo1);',1)):
        raw=call.encode()
        if data.count(raw)!=count:raise SystemExit('Unexpected stock contact damage sites '+call)
        data=data.replace(raw,b'if(!suppress_pair_damage)'+raw,count)
    data=replace(data,'void CPHSimpleCharacter::Destroy()\n{\n    if (!b_exist)\n        return;',
        'void CPHSimpleCharacter::Destroy()\n{\n    if (!b_exist)\n        return;\n    if(ph_world)ph_world->RetireHostStalkerContact(this);','invalidate exact stock body before ODE identity reuse')
    out[path]=data+b'\n#include "native_host_primary_contact_geom.inc"\n'
    path=physics/'Physics.cpp';data=replace(prior[path],'dGeomID o1, dGeomID o2, dJointGroupID jointGroup, CPHIsland* world, const int& MAX_CONTACTS)',
        'dGeomID o1, dGeomID o2, dJointGroupID jointGroup, CPHIsland* world, const int& MAX_CONTACTS, bool managed_pair=false)','ordinary contacts default unchanged')
    data=replace(data,'        dContact& c = contacts[i];', '''        dContact& c = contacts[i];
        struct PrimaryContactEnd {CPHWorld* world{}; const dContact* contact{};~PrimaryContactEnd(){if(world)world->EndHostPrimaryContact(contact);}} primary;
        if(managed_pair){if(!ph_world||!ph_world->BeginHostPrimaryContact(&c))continue;primary.world=ph_world;primary.contact=&c;}''','exact RAII primary contact scope before ordinary callbacks/material mutation')
    for i in (1,2):
        data=replace(data,f'        if (usr_data_{i} && usr_data_{i}->object_callbacks)',f'        if (!managed_pair && usr_data_{i} && usr_data_{i}->object_callbacks)','no generic object callback for positively verified contact-only pair')
    data=replace(data,'            dJointAttach(contact_joint, dGeomGetBody(g1), dGeomGetBody(g2));',
        '            dJointAttach(contact_joint, dGeomGetBody(g1), dGeomGetBody(g2));\n            if(managed_pair&&contact_joint)ph_world->RecordHostPrimaryJoint(&c);','actual ODE joint attached receipt')
    data=replace(data,'    if (ph_world && ph_world->HostBootstrapPairDenied(obj1,obj2)) return;', '''    const bool managed_pair=ph_world&&ph_world->HostBootstrapPairDenied(obj1,obj2);
    if(managed_pair&&!ph_world->HostPrimaryPairAllowed(obj1,obj2,o1,o2))return;''','only positively verified actor0 primary pair can pass bootstrap exclusion')
    data=replace(data,'    obj2->near_callback(obj1);','    if(!managed_pair)obj2->near_callback(obj1);','no generic near callback for exact pair')
    data=replace(data,'    if (CollideIntoGroup(o1, o2, ContactGroup, island1, MAX_CONTACTS) != 0)',
        '    if (CollideIntoGroup(o1, o2, ContactGroup, island1, MAX_CONTACTS,managed_pair) != 0)','actual stock contact joints and island merge')
    out[path]=data
    # xrGame is configured before the xrPhysics target exists. Attach the
    # optional ABI flag in the physics target's own CMake scope instead.
    cmake=physics/'CMakeLists.txt';data=prior[cmake]
    define=b'\ntarget_compile_definitions(xrPhysics PRIVATE OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE=1)\n'
    if define in data:raise SystemExit('Duplicate host contact physics definition')
    out[cmake]=data+define
    return out
