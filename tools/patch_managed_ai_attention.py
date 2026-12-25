"""One stock head-only sight reaction; no target or spatial enrollment."""
def edits(engine, prior):
    path=engine/'src/xrGame/sight_action.cpp'
    data=prior.get(path,path.read_bytes())
    nl=b'\r\n' if b'\r\n' in data else b'\n'
    def replace(old,new):
        nonlocal data
        a=old.replace(b'\n',nl);b=new.replace(b'\n',nl)
        if data.count(a)!=1:raise SystemExit('Unexpected stock sight action context')
        data=data.replace(a,b,1)
    include=b'#include "sight_manager.h"'
    replace(include,include+b'\n#include "managed_ai_attention_hooks.hpp"')
    old=b'''void CSightAction::execute_cover()
{
    if (m_torso_look)
        object().sight().SetLessCoverLook(m_object->ai_location().level_vertex(), PI, m_path);
    else
        object().sight().SetLessCoverLook(m_object->ai_location().level_vertex(), m_path);'''
    replace(old,old+b'''
    // Preserve the ordinary cover/body action. Only a verified living hostile
    // guest in this actual stock free-idle sight pass may adjust head target.
    if (m_sight_type == SightManager::eSightTypeCover && !m_torso_look && m_path)
    {
        Fvector oxrmp_point{};
        if (oxrmp::managed_ai_attention_native::look(object(), oxrmp_point))
            object().sight().SetPointLookAngles(oxrmp_point, object().movement().m_head.target.yaw,
                object().movement().m_head.target.pitch, m_object->eye_matrix.c);
    }''')
    return {path:data}
