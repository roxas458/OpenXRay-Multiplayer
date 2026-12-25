#pragma once
// Compiled into only the matched body owner/solver, not an ordinary engine ABI.
class CObjectSpace;class CObjectList;class CPHCharacter;class IPhysicsShellHolder;
XRPHYSICS_API bool oxrmp_read_host_foot_path(const CObjectSpace*,const CObjectList*,
    CPHCharacter*,IPhysicsShellHolder*,u64 solved_step,double& distance)noexcept;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
XRPHYSICS_API bool oxrmp_try_host_primary_stance(const CObjectSpace*,const CObjectList*,
    CPHCharacter*,IPhysicsShellHolder*,CPHCharacter* story_body,IPhysicsShellHolder* story_owner,const Fvector& old_size,const Fvector& next_size)noexcept;
#endif
