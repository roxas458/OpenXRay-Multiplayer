#!/usr/bin/env python3
"""Compile the exact adapter's route decisions with explicit stock/transport doubles.

This does not simulate or claim actual map loading, stock saving or networking.
The map route and save result are independently supplied observations.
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

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--compiler', default=os.environ.get('CXX', 'c++'))
    parser.add_argument('--flags', default='-std=c++17 -Wall -Wextra -Wpedantic -Werror')
    args = parser.parse_args()
    runtime = (ROOT / 'adapters/openxray16/checkpoint_runtime.inc').read_text()
    defs = '\n'.join(function(runtime, s) + ';' for s in ('struct Exit', 'struct State'))
    funcs = '\n'.join(function(runtime, s) for s in (
        'std::string slot_for(', 'bool matches(', 'void release_fence(', 'bool freeze(',
        'const char* travel_slot()', 'bool requires_shared_world()', 'bool gate_exit(',
        'bool confirmed_route(', 'bool begin_native_route(', 'void travel_outcome('))
    source = (ROOT / 'tests/native_shared_alone_route.inc').read_text().replace('/*NATIVE_DEFS*/', defs).replace('/*NATIVE_FUNCS*/', funcs)
    with tempfile.TemporaryDirectory(prefix='oxrmp-native-alone-route-') as tmp:
        src = pathlib.Path(tmp) / 'route.cpp'
        exe = pathlib.Path(tmp) / 'route'
        src.write_text(source)
        subprocess.run([args.compiler, *shlex.split(args.flags), '-I'+str(ROOT/'core/include'), str(src), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
if __name__ == '__main__': main()
