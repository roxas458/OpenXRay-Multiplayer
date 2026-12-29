#!/usr/bin/env python3
"""Reject actual C++ identifiers erased by legacy Win32 headers.

MSVC's Windows headers define the exact preprocessing tokens near and far as
empty and RPC headers define small, even with NOMINMAX. Merely compiling portable tests on Linux misses
native .inc translation units. Audit original OXRMP sources, not upstream.
"""
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
# Ignore comments, raw/ordinary strings, character literals and complete numeric
# literals with digit separators. Leave identifiers as individual tokens.
TOKENS = re.compile(r'''//[^\n]*|/\*[\s\S]*?\*/|(?:u8|u|U|L)?R"(?P<delim>[^\s()\\]{0,16})\([\s\S]*?\)(?P=delim)"|(?:u8|u|U|L)?"(?:\\[\s\S]|[^"\\])*"|(?:u8|u|U|L)?'(?:\\[\s\S]|[^'\\])*'|\b[0-9][0-9a-zA-Z_.']*|(?P<identifier>[A-Za-z_][A-Za-z_0-9]*)''')

def conflicts(source):
    return [(source.count('\n', 0, m.start()) + 1, m.group('identifier'))
            for m in TOKENS.finditer(source) if m.group('identifier') in ('near', 'far', 'small')]

assert conflicts('auto near = contact();\nconst auto far = x;\nint small=0;') == [(1, 'near'), (2, 'far'), (3, 'small')]
assert conflicts('x.near; int distant_far; // near\n/*far*/ "near" R"r(far)r"; auto n=1\'000;') == [(1, 'near')]

# Optional tracked historical tree for a deterministic red regression. The
# default always checks the working tree, including new source files.
ref = sys.argv[1] if len(sys.argv) > 1 else None
prefixes = ('adapters/openxray16', 'core', 'net', 'tests')
if ref:
    names = subprocess.check_output(['git', '-C', str(ROOT), 'ls-tree', '-r', '--name-only', ref, '--', *prefixes], encoding='utf-8').splitlines()
else:
    names = [str(p.relative_to(ROOT).as_posix()) for prefix in prefixes for p in (ROOT / prefix).rglob('*') if p.is_file()]
errors = []
checked = 0
for name in sorted(names):
    if Path(name).suffix not in ('.h', '.hpp', '.hxx', '.c', '.cpp', '.cxx', '.inc'):
        continue
    if ref:
        source = subprocess.check_output(['git', '-C', str(ROOT), 'show', ref + ':' + name], encoding='utf-8-sig')
    else:
        source = (ROOT / name).read_text(encoding='utf-8-sig')
    checked += 1
    errors.extend(f'{name}:{line}: legacy Win32 macro identifier {token}' for line, token in conflicts(source))
if errors:
    raise SystemExit('\n'.join(errors))
if not checked:
    raise SystemExit('No OXRMP native sources checked')
print(f'WINDOWS_LEGACY_MACRO_IDENTIFIERS_OK {checked} OXRMP C/C++ source files')
# The template-rich C++17 debug transport exceeded standard COFF sections in
# actual Windows run 52426681123. Require the extended object format before
# all main project C++ targets are declared, not only the Release artifact.
cmake=(ROOT/'CMakeLists.txt').read_text(encoding='utf-8-sig')
bigobj=re.search(r'if\(MSVC\)\s+add_compile_options\(\$<\$<COMPILE_LANGUAGE:CXX>:/bigobj>\)\s+endif\(\)',cmake)
assert bigobj and bigobj.start()<cmake.index('add_library(oxrmp_core'), 'MSVC C++ targets must use /bigobj'
