"""Actual generated C++ particle fingerprint literals survive LF and CRLF."""
import re
import sys
import tempfile
from pathlib import Path
root = Path(__file__).resolve().parents[1]
pin = Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
from patch_spectator_render import renderer_edits, idle_library_edits

def generated(engine):
    library = engine/'src/Layers/xrRender/PSLibrary.cpp'
    return idle_library_edits(engine,renderer_edits(engine))[library]

def fingerprint(data):
    start=data.index(b'std::uint64_t oxrmp_idle_fingerprint(')
    stop=data.index(b'} // namespace',start)
    return data[start:stop].replace(b'\r\n',b'\n')

# A single path separator character literal requires TWO literal backslash
# bytes in emitted C++; searching for adjacent separators requires FOUR.
# Exact raw byte assertions catch the broken C++ previously emitted by
# Python escaping, rather than merely verifying the generator's own text.
def check(data):
    block=fingerprint(data)
    backslash=bytes([92])
    single=b"'" + backslash*2 + b"'"
    double=b'"' + backslash*4 + b'"'
    assert b'name.front() == '+single+b' ||' in block
    assert b'name.back() == '+single+b' ||' in block
    assert b'name.find('+double+b') != std::string_view::npos' in block
    assert b'c == '+single+b'))' in block
    assert block.count(single)==3
    assert block.count(double)==1
    # Match the core hash's C++ literal domain as well, not merely an
    # alternative syntactically valid but incompatible empty separator.
    core=(root/'core/include/oxrmp/native_atmosphere.hpp').read_bytes()
    core=core[core.index(b'inline std::uint64_t idle_asset('):core.index(b'struct IdleParticle{')]
    normalized=lambda x: re.sub(rb'\s+',b'',x)
    core=normalized(core); block=normalized(block)
    for condition in (b'name.front()=='+single,b'name.back()=='+single,
                      b'name.find('+double+b')!=std::string_view::npos', b'c=='+single):
        assert condition in core and condition in block

# Construct a minimally populated, byte-for-byte pinned overlay target in
# a temporary directory, exercising the real generator entrypoints for
# both checkout variants. Read-only with respect to the pinned source.
actual=generated(pin)
check(actual)
with tempfile.TemporaryDirectory() as working:
    engine=Path(working)
    sources=set(renderer_edits(pin))|{pin/'src/Layers/xrRender/PSLibrary.cpp',pin/'src/Layers/xrRender/PSLibrary.h'}
    for nl in (b'\n',b'\r\n'):
        for original in sources:
            local=engine/original.relative_to(pin)
            local.parent.mkdir(parents=True,exist_ok=True)
            data=original.read_bytes().replace(b'\r\n',b'\n')
            local.write_bytes(data.replace(b'\n',nl))
        emitted=generated(engine)
        check(emitted)
        assert emitted.replace(b'\r\n',b'\n')==actual.replace(b'\r\n',b'\n')
        if nl==b'\r\n':
            assert b'\n' not in emitted.replace(b'\r\n',b'')
        else:
            assert b'\r' not in emitted
print('PARTICLE_CPP_ESCAPES_SOURCE_OK exact emitted C++ literals and core fingerprint agree on both LF and CRLF')
