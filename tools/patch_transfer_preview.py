"""Opt-in, visibly disabled native inventory preview; never emits an ownership event."""
def transfer_preview_edits(engine):
    result={}
    def edit(path, replacements):
        p=engine/path;data=p.read_bytes()
        nl=b'\r\n' if b'\r\n' in data else b'\n'
        for old,new in replacements:
            a,b=(s.encode('ascii').replace(b'\n',nl) for s in (old,new))
            if data.count(a)!=1: raise SystemExit('Unexpected transfer preview context: '+str(path))
            data=data.replace(a,b,1)
        result[p]=data
    edit('src/xrGame/ui/UIActorMenuInventory.cpp',[
      ('#include "script_game_object_impl.h"','#include "script_game_object_impl.h"\n#include "coop_transfer_preview.hpp"'),
      ('        if (m_currMenuMode == mmInventory)\n            PropertiesBoxForDrop(cell_item, item, b_show);',
       '''        if (m_currMenuMode == mmInventory)
        {
            PropertiesBoxForDrop(cell_item, item, b_show);
            if (cell_item && oxrmp::transfer_preview::add_rows(*m_UIPropertiesBox, *item, cell_item->ChildsCount() == 0))
                b_show = true;
        }''')])
    return result
