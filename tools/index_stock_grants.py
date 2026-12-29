#!/usr/bin/env python3
"""Regenerate provenance metadata from the owner's original CoP configs.zip.
No dialogue, script, quest definitions or original action bodies are emitted.
"""
import argparse
import hashlib
from pathlib import Path
import re
import zipfile
from collections import defaultdict

CALL = re.compile(r'\bgive_task\(([A-Za-z0-9_]+)\)')
NAME = r'[A-Za-z0-9_]+'
ROW = re.compile(r'(on_info\d*)\s*=\s*\{\s*((?:[+-]' + NAME + r'\s*)+)\}\s*('
                 + NAME + '(?:@' + NAME + r')?)?\s*%\s*=give_task\((' + NAME + r')\)(?:\s*\+(' + NAME + r'))?\s*%')
def stamp(data):
    h = 0xcbf29ce484222325
    for byte in data: h = ((h ^ byte) * 1099511628211) & 0xffffffffffffffff
    return h

def generate(archive):
    sources = {}
    pending = defaultdict(list)
    blocked = set()
    calls = []
    for path in sorted(archive.namelist()):
        if not path.startswith('configs/') or not path.endswith('.ltx'): continue
        data = archive.read(path)
        section = ''
        for line in data.decode('cp1251', errors='replace').splitlines():
            line = line.partition(';')[0].strip()
            if line.startswith('['): section = line[1:].partition(']')[0]
            ids = CALL.findall(line)
            if not ids: continue
            calls.extend(ids)
            sources[path] = data
            m = ROW.fullmatch(line)
            if m and (section == 'sr_idle' or re.fullmatch(r'sr_idle@' + NAME, section)):
                key, checks, dest, task, latch = m.groups()
                terms = re.findall(r'([+-])(' + NAME + ')', checks)
                pos = [v for k,v in terms if k == '+']
                neg = [v for k,v in terms if k == '-']
                if (len(terms) <= 8 and len(set(v for _,v in terms)) == len(terms) and len(pos) == 1
                    and (not latch or latch in neg) and (latch or (dest and dest != section and dest != 'never'))):
                    pending[pos[0]].append((task,path,section,key))
                    continue
            for clause in re.findall(r'\{([^}]*)\}', line):
                blocked.update(re.findall(r'\+(' + NAME + ')', clause))
    # A flag shared by different authored task effects cannot identify a grant.
    index = {flag: entries for flag, entries in pending.items()
             if flag not in blocked and len(set(e[0] for e in entries)) == 1}
    rows = []
    keys = set()
    for flag, entries in sorted(index.items()):
        h = stamp(flag.encode('ascii'))
        if h in keys: raise ValueError('ambiguous index key')
        keys.add(h)
        for task,path,section,key in sorted(entries):
            rows.append('    {UINT64_C(0x%016x),%d,"%s","%s"},' % (h, sorted(sources).index(path), section, key))
    out = ['#pragma once','#include "original_cop_surge.hpp"',
           '// Generated value-only source identity metadata; see tools/index_stock_grants.py.',
           '// Numeric trigger keys are lookup hints only. Compare full names in the mounted row.',
           'namespace oxrmp::stock_task_grant::index {',
           'struct Source {const char* path; original_surge_task::cop::Pin pin;};',
           'inline constexpr Source sources[]{']
    for path,data in sorted(sources.items()):
        rel=path[len('configs/'):].replace('/',r'\\')
        digest=','.join('0x%02x'%n for n in hashlib.sha1(data).digest())
        out.append('    {"%s",{%d,{{%s}},UINT64_C(0x%016x)}},'%(rel,len(data),digest,stamp(data)))
    out+=['};','struct Rule {std::uint64_t trigger; unsigned source; const char* section; const char* key;};',
          'inline constexpr Rule rules[]{',*rows,'};','}','']
    return '\n'.join(out), (len(calls),len(set(calls)),len(sources),len(index),len(rows))

if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('archive',type=Path);p.add_argument('--check', action='store_true')
    a = p.parse_args()
    with zipfile.ZipFile(a.archive) as z: content, stats = generate(z)
    dst = Path(__file__).resolve().parents[1] / 'adapters/openxray16/stock_task_grant_index.hpp'
    if a.check:
        if dst.read_text() != content: raise SystemExit('grant catalog does not match installed resources')
    else: dst.write_text(content)
    print('STOCK_GRANT_INDEX_OK calls=%d targets=%d files=%d triggers=%d rows=%d'%stats)
