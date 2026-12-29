"""Add stateless OXRMP HUD/PDA drawing at pinned map hooks; no object IDs."""
def coop_marker_edits(engine):
    result={}
    def edit(path, replacements):
        p=engine/path
        data=p.read_bytes()
        nl=b'\r\n' if b'\r\n' in data else b'\n'
        for old,new in replacements:
            a,b=(s.encode('ascii').replace(b'\n',nl) for s in (old,new))
            if data.count(a)!=1: raise SystemExit('Unexpected coop marker context: '+str(path))
            data=data.replace(a,b,1)
        result[p]=data
    edit('src/xrGame/ui/UIMap.h',[('    shared_str m_name;', '    shared_str m_name;\n    ui_shader m_coopMarkerShader;\n    bool m_oxrmpDetachedGuest{};'),
        ('    bool Locked() const', '    void OXRMP_SetDetachedGuestPresentation() { m_oxrmpDetachedGuest=true; SetLocked(true); }\n    bool OXRMP_DetachedGuestPresentation() const { return m_oxrmpDetachedGuest; }\n    bool Locked() const')])
    edit('src/xrGame/ui/UIMap.cpp',[
        ('#include "UIMapWnd.h"','#include "UIMapWnd.h"\n#include "coop_map_draw.hpp"'),
        ('    if (!Locked())\n        UpdateSpots();', '    if (!Locked()&&!OXRMP_DetachedGuestPresentation())\n        UpdateSpots();'),
        ('    inherited::Draw();\n}\n\nbool CUILevelMap::Init_internal',
         '    inherited::Draw();\n    oxrmp::coop_map::draw(*this,m_coopMarkerShader,false,true);\n}\n\nbool CUILevelMap::Init_internal'),
        ('        inherited::Draw();\n        return;', '        inherited::Draw();\n        if(!OXRMP_DetachedGuestPresentation())oxrmp::coop_map::draw(*this,m_coopMarkerShader,false,false);\n        return;'),
        ('    CUIWindow::Draw(); // draw childs','    CUIWindow::Draw(); // draw childs\n    if(!OXRMP_DetachedGuestPresentation())oxrmp::coop_map::draw(*this,m_coopMarkerShader,true,false);')])
    return result
