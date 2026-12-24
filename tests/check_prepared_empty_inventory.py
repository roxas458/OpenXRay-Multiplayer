#!/usr/bin/env python3
"""Actual stock constructor empty-bag ownership source contract, no item grant."""
import argparse,pathlib,subprocess,sys,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
PIN='e973013044fd9afcfa4eb214a811988d14b71a0d'
sys.path.insert(0,str(ROOT/'tools'))
from patch_prepared_empty_inventory import edits

def main():
    p=argparse.ArgumentParser();p.add_argument('--engine',type=pathlib.Path,required=True);a=p.parse_args()
    assert subprocess.check_output(['git','-C',str(a.engine),'rev-parse','HEAD'],text=True).strip()==PIN
    with tempfile.TemporaryDirectory() as d:
        engine=pathlib.Path(d);root=engine/'src/xrGame';root.mkdir(parents=True)
        for n in ('Inventory.h','InventoryOwner.h','InventoryOwner.cpp'):
            (root/n).write_bytes(subprocess.check_output(['git','-C',str(a.engine),'show',PIN+':src/xrGame/'+n]))
        changed=edits(engine)
        assert len(changed)==3 and b'm_pOwner{nullptr}' in changed[root/'Inventory.h']
        h=changed[root/'InventoryOwner.h'].decode('utf-8-sig');beg=h.index('friend class oxrmp::guest_actor::Prepared;')
        assert h.rfind('private:',0,beg)>h.rfind('public:',0,beg)
        end=h.index('public:',beg)
        for name in ('OXRMP_BindPreparedEmptyInventory','OXRMP_PreparedEmptyInventoryOwned','OXRMP_ReleasePreparedEmptyInventory'):
            assert name in h[beg:end]
        native=(ROOT/'adapters/openxray16/prepared_empty_inventory.inc').read_text()
        for invariant in ('m_pOwner!=expected','m_slots.size()','m_blocked_slots','m_all.empty()','m_ruck.empty()','m_belt.empty()','GetActiveSlot()!=NO_ACTIVE_SLOT','slot.m_pIItem','OXRMP_PreparedEmptyInventory(nullptr)','m_inventory->m_pOwner=this','OXRMP_PreparedEmptyInventory(this)','m_inventory->m_pOwner=nullptr'):
            assert invariant in native,invariant
        for unsafe in ('reload(','Clear(','Take(','DropItem(','SetActiveSlot(','Engine.Event','u_EventSend','SetSlotsUseful('):assert unsafe not in native,unsafe
        assert native.count('m_inventory->m_pOwner=')==2
    patch=(ROOT/'tools/patch_openxray.py').read_text();i=patch.index('empty_inventory_files=prepared_empty_inventory.edits')
    assert patch.rfind('if args.prepared_guest_body:',0,i)>patch.rfind('if args.prepared_guest_world:',0,i)
    print('PREPARED_EMPTY_INVENTORY_SOURCE_OK null/same/null, private exact empty owner resource, no stock callbacks or gear')
if __name__=='__main__':main()
