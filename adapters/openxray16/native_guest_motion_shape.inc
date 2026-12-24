// Actual stock CPHSimpleCharacter geometry readback in xrPhysics itself.
#include "native_guest_body_shape.hpp"
// Expected dimensions are the exact current native controller Box, never
// a peer's desired stance/size. Stock SetBox uses these same formulas.
bool CPHSimpleCharacter::OXRMP_MotionGeometry(const Fvector& expected,float& wheel)const noexcept{
    const auto finite=[](float v){return std::isfinite(v);};
    const auto close=[&](float a,float b){return finite(a)&&finite(b)&&std::abs(a-b)<=.0005f;};
    if(!b_exist||!m_body||!m_geom_shell||!m_wheel||!m_hat||!m_cap||!m_shell_transform||!m_hat_transform||!m_cap_transform)return false;
    const auto shape=oxrmp::guest_motion::shape::expected({expected.x,expected.y,expected.z});if(!shape)return false;
    float r{},h{};dGeomCylinderGetParams(m_geom_shell,&r,&h);
    if(!close(m_radius,shape->wheel)||!close(m_cyl_hight,shape->cylinder)||!close(r,shape->shell_radius)||!close(h,shape->shell_height)||
       !close(dGeomSphereGetRadius(m_wheel),shape->wheel)||!close(dGeomSphereGetRadius(m_hat),shape->hat)||!close(dGeomSphereGetRadius(m_cap),shape->cap))return false;
    for(auto* attached:{m_wheel,m_shell_transform,m_hat_transform,m_cap_transform})if(dGeomGetBody(attached)!=m_body)return false;
    wheel=float(dGeomSphereGetRadius(m_wheel));return true;
}
