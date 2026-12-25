"""Matched source-only, quiescent stock solver role. No body/solver activation."""
from patch_prepared_guest_actor import replace

def edits(root):
    out={};physics=root/"src/xrPhysics";engine=root/"src/xrEngine"
    # Keep private static ODE data inside its own DLL. Windows MSBuild uses
    # the explicit module definition file, not Linux's default visibility.
    # The snapshot is four gravity components (including padding), ERP/CFM
    # and iteration count; it never creates a world or advances the solver.
    ode=root/"Externals/ode"
    path=ode/"include/ode/objects.h"
    out[path]=replace(path.read_bytes(),"ODE_API void dWorldGetGravity (dWorldID, dVector3 gravity);", """ODE_API void dWorldGetGravity (dWorldID, dVector3 gravity);

/* Private matched OXRMP world snapshot. Implemented in the owning ODE DLL,
   with no world pointer and no solver or object lifecycle side effects. */
typedef struct dOXRMPWorldGlobals {
  dReal gravity[4];
  dReal erp, cfm;
  int iterations;
} dOXRMPWorldGlobals;
ODE_API void dWorldOXRMPGetStaticSettings(dOXRMPWorldGlobals *state);
ODE_API void dWorldOXRMPSetStaticSettings(const dOXRMPWorldGlobals *state);""", "DLL-owned exact ODE global snapshot declarations")
    path=ode/"ode/src/ode.cpp"
    out[path]=replace(path.read_bytes(),"void dWorldSetGravity (dWorldID w, dReal x, dReal y, dReal z)", """void dWorldOXRMPGetStaticSettings(dOXRMPWorldGlobals *state)
{
  if (!state) return;
  for (int i=0;i<4;++i) state->gravity[i]=dxWorld::gravity[i];
  state->erp=dxWorld::global_erp;
  state->cfm=dxWorld::global_cfm;
  state->iterations=dxWorld::qs.num_iterations;
}
void dWorldOXRMPSetStaticSettings(const dOXRMPWorldGlobals *state)
{
  if (!state) return;
  for (int i=0;i<4;++i) dxWorld::gravity[i]=state->gravity[i];
  dxWorld::global_erp=state->erp;
  dxWorld::global_cfm=state->cfm;
  dxWorld::qs.num_iterations=state->iterations;
}

void dWorldSetGravity (dWorldID w, dReal x, dReal y, dReal z)""", "actual ODE static members accessed in ODE module only")
    path=ode/"config/msvcdefs.def"
    out[path]=replace(path.read_bytes(),"dWorldGetGravity\n", "dWorldGetGravity\ndWorldOXRMPGetStaticSettings\ndWorldOXRMPSetStaticSettings\n", "exact Windows ODE DLL exports")
    path=physics/"IPHWorld.h"
    data=replace(path.read_bytes(),"XRPHYSICS_API void destroy_physics_world();", """XRPHYSICS_API void destroy_physics_world();
// Explicit local synchronous proof only. No raw gameplay world handle or
// stock frame registration. Serial is private to the exact native owner.
XRPHYSICS_API u64 oxrmp_prepare_physics_world(CObjectSpace* os, CObjectList* lo);
XRPHYSICS_API bool oxrmp_prepared_world_exact(u64 serial, const CObjectSpace* os, const CObjectList* lo) noexcept;
XRPHYSICS_API bool oxrmp_destroy_prepared_world(u64 serial, const CObjectSpace* os, const CObjectList* lo) noexcept;""", "native prepared world exact owner entry and inverse")
    out[path]=data
    path=engine/"xr_object_list.h"
    out[path]=replace(path.read_bytes(),"    [[nodiscard]]\n    IC u32 o_count() const", """    // Exact registration proof for an empty dormant solver: o_count alone
    // does not detect map_NETID-only rows or delayed/crow work.
    bool OXRMP_EmptyRegistration() const noexcept
    {
        if (!objects_active.empty() || !objects_sleeping.empty() || !destroy_queue.empty() || !m_primary_crows.empty()) return false;
        for (const auto& queue : m_secondary_crows) if (!queue.empty()) return false;
        for (const auto* row : map_NETID) if (row) return false;
        return true;
    }

    [[nodiscard]]
    IC u32 o_count() const""", "actual native empty ObjectList map/schedule rows")
    path=physics/"PHCommander.h"
    out[path]=replace(path.read_bytes(),"    ~CPHCommander();", "    ~CPHCommander();\n    bool OXRMP_PreparedEmpty() const noexcept { return m_calls.empty() && m_callsUpdateDeferred.empty(); }", "prepared commander contains no calls")
    path=physics/"BlockAllocator.h"
    out[path]=replace(path.read_bytes(),"    CBlockAllocator() { init(); }", "    bool OXRMP_PreparedEmpty() const noexcept { return blocks.empty() && !current_block && block_count == 0 && block_position == block_size; }\n    CBlockAllocator() { init(); }", "no prepared contact buffers/allocations")
    path=physics/"PHWorld.h"
    data=replace(path.read_bytes(),"    PhysicsStepTimeCallback* physics_step_time_callback;", "    PhysicsStepTimeCallback* physics_step_time_callback;\n    // Append private role flags; existing stock member offsets stay unchanged.\n    bool oxrmp_prepared_only{};\n    bool oxrmp_initializing{};\n    bool oxrmp_frame_registered{};\n    void CreateCore(bool mt, CObjectSpace* os, CObjectList* lo, bool prepared);", "native role and exact frame callback ownership")
    data=replace(data,"    void Create(bool mt, CObjectSpace* os, CObjectList* lo);", """    void Create(bool mt, CObjectSpace* os, CObjectList* lo);
    void CreatePrepared(CObjectSpace* os, CObjectList* lo);
    bool PreparedOnly() const noexcept { return oxrmp_prepared_only; }
    bool PreparedRetirable(const CObjectSpace* os, const CObjectList* lo) noexcept;
    bool PreparedEmpty(const CObjectSpace* os, const CObjectList* lo) noexcept;""", "native quiescent core and identity proof")
    data=replace(data,"    void set_default_contact_shotmark(ContactCallbackFun* f) { m_default_contact_shotmark = f; }", "    void set_default_contact_shotmark(ContactCallbackFun* f) { R_ASSERT(!PreparedOnly()); m_default_contact_shotmark = f; }", "no prepared contact callbacks")
    data=replace(data,"    void set_default_character_contact_shotmark(ContactCallbackFun* f) { m_default_character_contact_shotmark = f; }", "    void set_default_character_contact_shotmark(ContactCallbackFun* f) { R_ASSERT(!PreparedOnly()); m_default_character_contact_shotmark = f; }", "no prepared character contact callbacks")
    out[path]=replace(data,"    void set_step_time_callback(PhysicsStepTimeCallback* cb) { physics_step_time_callback = cb; }", "    void set_step_time_callback(PhysicsStepTimeCallback* cb) { R_ASSERT(!PreparedOnly()); physics_step_time_callback = cb; }", "no prepared native network step callback")
    path=physics/"PHWorld.cpp"
    data=replace(path.read_bytes(),"    ph_world = xr_new<CPHWorld>();\n    VERIFY(os);", "    R_ASSERT(!ph_world); // never overwrite an existing prepared/active owner\n    ph_world = xr_new<CPHWorld>();\n    VERIFY(os);", "ordinary world singleton guard")
    data=replace(data,"    ph_world->Destroy();\n    xr_delete(ph_world);", "    R_ASSERT(ph_world && !ph_world->PreparedOnly()); // prepared owner uses exact inverse\n    ph_world->Destroy();\n    xr_delete(ph_world);", "ordinary destroy cannot steal prepared owner")
    data=replace(data,"void CPHWorld::Create(bool mt, CObjectSpace* os, CObjectList* lo)\n{", """void CPHWorld::Create(bool mt, CObjectSpace* os, CObjectList* lo)
{
    CreateCore(mt, os, lo, false);
}
void CPHWorld::CreatePrepared(CObjectSpace* os, CObjectList* lo)
{
    CreateCore(false, os, lo, true);
}
void CPHWorld::CreateCore(bool mt, CObjectSpace* os, CObjectList* lo, bool prepared)
{""", "shared pinned core; separate prepared frame role")
    data=replace(data,"    LoadParams();\n    dWorldID phWorld = 0;", "    oxrmp_prepared_only = prepared;\n    oxrmp_initializing = prepared;\n    LoadParams();\n    dWorldID phWorld = 0;", "prepared role before any native solver work")
    # The pinned custom ODE globals are static members; do not invoke its
    # null-world default setter expression for this explicit prepared role.
    data=replace(data,"    dWorldSetGravity(phWorld, 0, -Gravity(), 0);", "    if (prepared) { dOXRMPWorldGlobals g{}; dWorldOXRMPGetStaticSettings(&g); g.gravity[0]=0; g.gravity[1]=-Gravity(); g.gravity[2]=0; dWorldOXRMPSetStaticSettings(&g); } else dWorldSetGravity(phWorld, 0, -Gravity(), 0);", "prepared gravity using actual static ODE state")
    data=replace(data,"    dWorldSetERP(phWorld, ERP(world_spring, world_damping));", "    if (prepared) { dOXRMPWorldGlobals g{}; dWorldOXRMPGetStaticSettings(&g); g.erp=ERP(world_spring, world_damping); dWorldOXRMPSetStaticSettings(&g); } else dWorldSetERP(phWorld, ERP(world_spring, world_damping));", "prepared ERP actual ODE state")
    data=replace(data,"    dWorldSetCFM(phWorld, CFM(world_spring, world_damping));", "    if (prepared) { dOXRMPWorldGlobals g{}; dWorldOXRMPGetStaticSettings(&g); g.cfm=CFM(world_spring, world_damping); dWorldOXRMPSetStaticSettings(&g); } else dWorldSetCFM(phWorld, CFM(world_spring, world_damping));", "prepared CFM actual ODE state")
    data=replace(data,"    Device.AddSeqFrame(this, mt);", "    if (!prepared) { Device.AddSeqFrame(this, mt); oxrmp_frame_registered = true; }", "prepared does not register Device callback")
    data=replace(data,"    SetStep(ph_console::ph_step_time);\n}", "    SetStep(ph_console::ph_step_time);\n    oxrmp_initializing = false;\n}", "core initialization complete, no stepping permission")
    data=replace(data,"    Device.RemoveSeqFrame(this);", "    if (oxrmp_frame_registered) { Device.RemoveSeqFrame(this); oxrmp_frame_registered = false; }", "remove only an actually installed Frame callback")
    # The role is inaccessible to a stock active body/solver; hard fail if a
    # stock gameplay caller somehow tries to cross its explicit boundary.
    for sig in ("void CPHWorld::Step()","void CPHWorld::StepTouch()","void CPHWorld::FrameStep(dReal step)","void CPHWorld::Freeze()","void CPHWorld::UnFreeze()","void CPHWorld::AddObject(CPHObject* object)","void CPHWorld::AddUpdateObject(CPHUpdateObject* object)","void CPHWorld::AddCall(CPHCondition* c,CPHAction* a)","void CPHWorld::NetRelcase(CPhysicsShell* s)","void CPHWorld::CutVelocity(float l_limit, float a_limit)"):
        data=replace(data,sig+"\n{",sig+"\n{\n    R_ASSERT(!PreparedOnly());", "no solver/body/callback mutation in prepared role: "+sig)
    for name in ("AddRecentlyDisabled(CPHObject* object)","AddFreezedObject(CPHObject* obj)","RemoveFromRecentlyDisabled(PH_OBJECT_I i)","RemoveUpdateObject(PH_UPDATE_OBJECT_I i)","RemoveObject(PH_OBJECT_I i)","RemoveFreezedObject(PH_OBJECT_I i)"):
        data=replace(data,"void CPHWorld::"+name+" {", "void CPHWorld::"+name+" { R_ASSERT(!PreparedOnly());", "no prepared private body rows: "+name)
    for sig in ("void CPHWorld::SetStep(float s)","void CPHWorld::SetGravity(float g)"):
        data=replace(data,sig+"\n{",sig+"\n{\n    if (PreparedOnly() && !oxrmp_initializing) return;", "prepared settings frozen after exact core creation: "+sig)
    data=replace(data,"void CPHWorld::StepNumIterations(int num_it) {", "void CPHWorld::StepNumIterations(int num_it) { if (PreparedOnly()) { if (oxrmp_initializing) { dOXRMPWorldGlobals g{}; dWorldOXRMPGetStaticSettings(&g); g.iterations=num_it; dWorldOXRMPSetStaticSettings(&g); } return; }", "prepared solver iterations unchanged")
    data=replace(data,"void CPHWorld::OnFrame()\n{", "void CPHWorld::OnFrame()\n{\n    if (PreparedOnly()) return;", "no prepared frame execution even if unexpectedly invoked")
    data=replace(data,"void CPHWorld::OnRender() {", "void CPHWorld::OnRender() { if (PreparedOnly()) return;", "no prepared debug solver rendering")
    out[path]=data+b'\n#include "prepared_guest_world_native.inc"\n'
    path=physics/"PHSimpleCharacter.cpp"
    data=replace(path.read_bytes(),"void CPHSimpleCharacter::Create(dVector3 sizes)\n{", "void CPHSimpleCharacter::Create(dVector3 sizes)\n{\n    R_ASSERT(!ph_world || !ph_world->PreparedOnly()); // refuse BEFORE body/geometry allocation", "no early character activation in prepared world")
    out[path]=data
    path=physics/"CMakeLists.txt"
    out[path]=path.read_bytes()+b'\n# OXRMP full matched quiescent physics fixture\ntarget_include_directories(xrPhysics PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../../../../adapters/openxray16")\n'
    return out
