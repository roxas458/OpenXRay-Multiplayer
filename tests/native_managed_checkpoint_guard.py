#!/usr/bin/env python3
"""Exercise exact owner-frame/pre-writer death code with explicit native doubles.

The stock CActor/solver/ENet observations are doubles. The edge, the runtime's
managed-death dispatch, the recovery coordinator and durable group/files are
actual production implementations. No retail-engine success is inferred.
"""
import argparse
import os
import pathlib
import shlex
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]

def function(text, sig):
    start = text.index(sig)
    begin = text.index('{', start)
    depth = 0
    for end in range(begin, len(text)):
        if text[end] == '{': depth += 1
        elif text[end] == '}':
            depth -= 1
            if depth == 0: return text[start:end+1]
    raise ValueError(sig)

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--compiler', default=os.environ.get('CXX', 'c++'))
parser.add_argument('--flags', default='-std=c++17 -Wall -Wextra -Wpedantic -Werror')
args = parser.parse_args()
read = lambda name: (ROOT/'adapters/openxray16'/name).read_text(encoding='utf-8-sig')
rollback = read('party_rollback_runtime.inc')
functions = {
    '/*NATIVE_LIFE*/': function(read('native_guest_managed_frame.inc'), 'bool sample_managed_life('),
    '/*NATIVE_CHECKPOINT*/': function(read('native_guest_registry.hpp'), 'bool checkpoint_clock_clear(')+'\n'+function(read('native_guest_registry.hpp'), 'bool managed_checkpoint_clear()'),
    '/*NATIVE_DEATH*/': '\n'.join(function(rollback, name) for name in ('void managed_presence(', 'void managed_death(', 'void managed_condition_fault(')),
    '/*NATIVE_WRITE_BLOCKED*/': '\n'.join(function(rollback,name) for name in ('static bool native_checkpoint_inputs_blocked(', 'bool native_write_blocked()', 'bool native_sleep_preflight_blocked()')),
}
source = (ROOT/'tests/native_managed_checkpoint_guard.inc').read_text()
for marker, body in functions.items():
    source=source.replace(marker,body)
with tempfile.TemporaryDirectory(prefix='oxrmp-native-managed-checkpoint-') as name:
    path=pathlib.Path(name); cpp=path/'guard.cpp';cpp.write_text(source);exe=path/'guard'
    files=[str(ROOT/'core/src'/n) for n in ('session.cpp','protocol.cpp','replica.cpp','personal_profile_store.cpp')]
    subprocess.run([args.compiler,*shlex.split(args.flags),'-I'+str(ROOT/'adapters/openxray16'),'-I'+str(ROOT/'core/include'),'-pthread',str(cpp),*files,'-o',str(exe)],check=True)
    for case in ([],['wound-clock'],['synchronous-terminal'],['unverified-clock']):
        subprocess.run([str(exe),*case],check=True)
