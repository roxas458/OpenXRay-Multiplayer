#!/usr/bin/env python3
"""Verify optional actual currency owner patch composition and closed receipt boundary."""
import argparse,pathlib,subprocess,sys,tempfile
ROOT=pathlib.Path(__file__).resolve().parents[1]
PIN='e973013044fd9afcfa4eb214a811988d14b71a0d'
sys.path.insert(0,str(ROOT/'tools'))
from patch_personal_currency import edits

def main():
    p=argparse.ArgumentParser();p.add_argument('--engine',type=pathlib.Path,required=True);a=p.parse_args()
    stock=subprocess.check_output(['git','-C',str(a.engine),'show',PIN+':src/xrGame/InventoryOwner.h'])
    with tempfile.TemporaryDirectory() as d:
        engine=pathlib.Path(d);path=engine/'src/xrGame/InventoryOwner.h';path.parent.mkdir(parents=True)
        path.write_bytes(stock);prior={path:stock+b'\n// prior source overlay\n'}
        out=edits(engine,prior)
        assert set(out)=={path}
        data=out[path]
        assert data.count(b'friend class oxrmp::personal_currency::NativeFields;')==1
        assert data.replace(b'    friend class oxrmp::personal_currency::NativeFields;\n',b'',1).replace(b'namespace oxrmp::personal_currency { class NativeFields; }\n',b'',1)==prior[path]
    src=(ROOT/'adapters/openxray16/personal_currency_native.inc').read_text()
    for gate in ('get_money()!=','m_dwMoney','m_money','sim.objects().object','sim.story_objects().object','guest_story::Role::host_participant','verify_restored','load_single','li::native::sample','BalanceFields::prepare_pair','ledger->commit','ledger->finish','ledger->fail','checkpoint_blocked'):
        assert gate in src,gate
    for forbidden in ('set_money(','u_EventSend(','Process_event(','CallScript(','TransferInfo(','GiveMoney(','TransferMoney('):
        assert forbidden not in src,forbidden
    for f in (ROOT/'adapters/openxray16').glob('*'):
        if f.is_file() and f.name!='personal_currency_native.inc':
            assert b'personal_currency::native::Owner::restore(' not in f.read_bytes(),f
    rollback=(ROOT/'adapters/openxray16/party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
    runtime=(ROOT/'adapters/openxray16/runtime_impl.hpp').read_text()
    assert 'typed_stock_quest::native::poisoned()||personal_currency::native::checkpoint_blocked()' in rollback
    assert 'if(menu_session::wants_campaign()&&personal_currency::native::checkpoint_blocked())return true;' in runtime
    print('PERSONAL_CURRENCY_NATIVE_SOURCE_OK optional actual native mirrors, exact group/role/NPC, no stock callback or active installer')
if __name__=='__main__':main()
