// Exact local native solid geometry ownership, in xrPhysics only. No cap,
// restrictor special-joint geometry, motion ray, foreign shape or peer ID.
bool CPHSimpleCharacter::HostPrimaryGeom(dGeomID g)const noexcept{
    if(!b_exist||!g||!m_body||!m_space||!(g==m_wheel||g==m_shell_transform||g==m_hat_transform)||dGeomGetBody(g)!=m_body)return false;
    const auto* ud=retrieveGeomUserData(g);
    return ud&&ud->ph_object==static_cast<const CPHObject*>(this)&&ud->ph_ref_object==m_phys_ref_object&&
        ud->material<GMLib.CountMaterial()&&GMLib.GetMaterialByIdx(ud->material);
}
