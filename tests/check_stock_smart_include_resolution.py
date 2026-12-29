"""Resolve actual composed CSE TUs without a compiler or changing pinned source."""
from pathlib import Path
import contextlib,io,sys

root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
import patch_openxray as patch

engine=Path(sys.argv[1]).resolve()
patch.ENGINE=engine
real=patch.verify_smart_binding_include_routes
audited=False

def verify(engine,root,sources,cmake):
    global audited
    real(engine,root,sources,cmake)
    # Reproduce the exact previous Windows C1083 in the same composed
    # source images and same actual generated project include roots.
    broken=dict(sources)
    expected=(engine/'src/xrServerEntities/xrServer_Objects_ALife_Monsters_script4.cpp').resolve()
    matches=[p for p in broken if p.resolve()==expected];assert len(matches)==1
    key=matches[0]
    old=b'#include "stock_smart_dialogue_binding.hpp"'
    new=b'#include "../xrGame/stock_smart_dialogue_binding.hpp"'
    assert broken[key].count(old)==1
    broken[key]=broken[key].replace(old,new,1)
    try:real(engine,root,broken,cmake)
    except SystemExit as error:
        assert 'does not resolve' in str(error),error
    else:raise AssertionError('Previous C1083 include unexpectedly resolved')
    audited=True

patch.verify_smart_binding_include_routes=verify
flags='--prepared-guest-actor --native-guest-lifecycle-fixture --prepared-guest-game-context --prepared-guest-physics --native-guest-runtime-fixture --prepared-guest-world --prepared-guest-body --persistent-guest-frontend --native-guest-host-participant-fixture --native-guest-host-resources-fixture --native-guest-host-body-fixture --native-guest-host-contact-fixture'.split()
sys.argv=['patch_openxray.py','--check',*flags]
patch.main()
assert audited
print('STOCK_SMART_INCLUDE_ROUTES_OK both actual generated CSE TUs resolve; old Windows C1083 path rejected')
