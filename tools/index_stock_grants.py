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
                 + NAME + '(?:@' + NAME + r')?)?\s*(%[^%]+%)')
def identifier(word):
    return re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]{0,127}',word) is not None
def number(word):
    return re.fullmatch(r'[0-9]{1,6}',word) is not None
def action_list(text):
    text=re.sub(r'\s+','',text)
    if not text.startswith('%') or not text.endswith('%'):return None
    rest=text[1:-1];out=[]
    while rest:
        if len(out)>=8:return None
        m=re.match(r'([+-])([A-Za-z_][A-Za-z0-9_]*)|=([A-Za-z_][A-Za-z0-9_]*)(?:\(([A-Za-z0-9_:]+)\))?',rest)
        if not m:return None
        sign,flag,fn,args=m.groups()
        if flag:out.append((sign,flag,[]))
        else:
            p=args.split(':') if args else []
            if fn in ('give_task','set_active_task','play_sound','run_postprocess','inc_counter'):
                ok=len(p)==1 and identifier(p[0])
            elif fn=='set_counter':ok=len(p)==2 and identifier(p[0]) and number(p[1])
            elif fn in ('spawn_object','spawn_object_in','create_squad'):ok=len(p)==2 and all(map(identifier,p))
            elif fn=='stop_postprocess':ok=len(p)==1 and number(p[0])
            elif fn in ('enable_ui','jup_b32_pda_check'):ok=not p
            elif fn in ('inc_faction_goodwill_to_actor','dec_faction_goodwill_to_actor'):ok=len(p)==2 and identifier(p[0]) and number(p[1]) and 0<int(p[1])<=1000
            elif fn=='give_treasure':ok=1<=len(p)<=3 and all(map(identifier,p))
            elif fn=='set_squad_goodwill':ok=len(p)==2 and identifier(p[0]) and p[1]=='friend'
            else:ok=False
            if not ok:return None
            out.append(('=',fn,p))
        rest=rest[len(m[0]):]
    return out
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
                key, checks, dest, effects = m.groups()
                terms = re.findall(r'([+-])(' + NAME + ')', checks)
                pos = [v for k,v in terms if k == '+']
                actions=action_list(effects)
                if actions is not None:
                    grants=[(i,p[0]) for i,(kind,fn,p) in enumerate(actions) if kind=='=' and fn=='give_task']
                    latch=any((sign=='+' and ('-',flag) in terms) or (sign=='-' and ('+',flag) in terms) for sign,flag,_ in actions)
                    if (len(terms)<=8 and len(set(v for _,v in terms))==len(terms) and pos and 1<=len(grants)<=4
                        and len(set(t for _,t in grants))==len(grants)
                        and (latch or (dest and dest!=section and dest!='never'))):
                        for flag in pos:
                            if any(not any(k=='-' and f==flag for k,f,_ in actions[:i]) for i,_ in grants):
                                pending[flag].append((path,section,key))
                        continue
            for clause in re.findall(r'\{([^}]*)\}', line):
                blocked.update(re.findall(r'\+(' + NAME + ')', clause))
    # Exact executing row identity and actual native grant target are
    # independently checked. Multiple supported rows for the same positive
    # flag are safe lookup candidates; unsupported sibling routes stay closed.
    index = {flag: sorted(set(entries)) for flag, entries in pending.items() if flag not in blocked}
    rows = []
    keys = set()
    for flag, entries in sorted(index.items()):
        h = stamp(flag.encode('ascii'))
        if h in keys: raise ValueError('ambiguous index key')
        keys.add(h)
        for path,section,key in sorted(entries):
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
