"""A closed constructor tag skips reading retail actor custom_data into a private resident.
Stock actor/entity construction is otherwise unchanged, including standalone game/tools.
"""
from patch_remote_authority import edit
def resident_edits(engine):
    p=engine/'src/xrServerEntities/xrServer_Object_Base.cpp'
    data=p.read_bytes()
    data=edit(data,b'#include "StdAfx.h"',b'#include "StdAfx.h"\n#ifdef XRGAME_EXPORTS\n#include "resident_section.hpp"\n#endif')
    old=b'    if (pSettings->line_exist(caSection, "custom_data"))'
    return {p:edit(data,old,b'    if (\n#ifdef XRGAME_EXPORTS\n        caSection != oxrmp::resident::stock_actor_section() &&\n#endif\n        pSettings->line_exist(caSection, "custom_data"))')}
