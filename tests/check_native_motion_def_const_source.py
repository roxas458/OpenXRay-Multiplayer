"""Regression for C2662 in the native Windows build: preserve stock finite/loop flags."""
import sys
import re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=Path(sys.argv[1])/'src'
stock=src/'xrCore/Animation'
h=(stock/'SkeletonMotions.hpp').read_text(encoding='utf-8-sig')
cpp=(stock/'SkeletonMotions.cpp').read_text(encoding='utf-8-sig')
m=(stock/'Motion.hpp').read_text(encoding='utf-8-sig')
# The exact pinned engine accessor is non-const but reads a public u16.
# Do not change the engine ABI or cast away const for the same boolean.
assert 'u16 flags;' in h and 'bool StopAtEnd();' in h
assert 'bool CMotionDef::StopAtEnd() { return !!(flags & esmStopAtEnd); }' in cpp
assert 'esmStopAtEnd = 1 << 1,' in m
a=root/'adapters/openxray16'
def check(name,*guards):
    s=(a/name).read_text(encoding='utf-8-sig')
    assert '#include "xrCore/Animation/Motion.hpp"' in s,name
    assert not re.search(r'->\s*StopAtEnd\s*\(',s) and 'const_cast<CMotionDef' not in s,name
    for guard in guards:assert guard in s,(name,guard)
check('stock_party_gait_native.hpp',
    'const auto* def=anim.LL_GetMotionDef(id);',
    'if(!def||def->bone_or_part!=l->bone_or_part||(def->flags&esmStopAtEnd))return {};',
    'if(!def||def->bone_or_part!=t->bone_or_part||(def->flags&esmStopAtEnd))return {};')
check('remote_npc_display.hpp',
    'leg&&torso&&def&&!(def->flags&esmStopAtEnd)&&def->bone_or_part<MAX_PARTS',
    'const auto* def=anim.LL_GetMotionDef(local_action_);',
    'if(!def||def->bone_or_part!=part||!(def->flags&esmStopAtEnd))return false;',
    'if(!def||!(def->flags&esmStopAtEnd)||!root)return false;',
    'np::capture_cycle(row.clip,0.f,root->GetLength(),0.f,def&&(def->flags&esmStopAtEnd))')
check('native_death_capture.hpp',
    'const auto* def=anim->LL_GetMotionDef(motion);',
    'if(!def||!(def->flags&esmStopAtEnd)||!root)return {};')
# Detect a future recurrence wherever the adapters borrow a const
# definition from LL_GetMotionDef and then call the same non-const member.
# Check source text between each declaration and the next declaration of
# this particular variable, preserving legitimate mutable accessor users.
for p in a.glob('*'):
    if p.suffix not in ('.hpp','.inc','.cpp'):continue
    s=p.read_text(encoding='utf-8-sig')
    for matched in re.finditer(r'\bconst\s+auto\s*\*\s*(\w+)\s*=\s*[^;]*?LL_GetMotionDef\([^;]+;',s):
        v=matched.group(1)
        tail=re.split(r'\b(?:const\s+)?auto\s*\*\s*'+v+r'\s*=',s[matched.end():],maxsplit=1)[0]
        assert not re.search(r'\b'+v+r'\s*->\s*StopAtEnd\s*\(',tail),(p,v)
# Check all 16-bit flag words; unrelated flags never alter the stop bit.
for flags in range(1<<16):
    assert bool(flags&2)==((flags>>1)&1==1)
print("NATIVE_MOTION_DEF_CONST_SOURCE_OK pinned read-only stock stop bit, no ABI change, all const animation borrowers")
