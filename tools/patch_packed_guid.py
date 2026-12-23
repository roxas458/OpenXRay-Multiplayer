"""Optional bounded decompression exported by xrCore. The one-DLL overlay has no hard import."""
def packed_guid_edits(engine):
    source = engine / "src/xrCore/Compression/rt_compressor.cpp"
    data = source.read_bytes()
    nl = b"\r\n" if b"\r\n" in data else b"\n"
    if data.count(b'#include "lzo/lzo1x.h"') != 1 or data.count(b'size_t rtc_decompress(') != 1 or b'oxrmp_local_lzo_exact_v1' in data:
        raise ValueError("Unexpected pinned xrCore archive codec")
    extra = b"""
// Optional OXRMP read-only world identity check. Kept in the original LZO-using
// module; ordinary assets still use the stock path. Not a network entry point.
extern "C" XRCORE_API bool oxrmp_local_lzo_exact_v1(const void* input, u32 packed, void* output, u32 real)
{
    if (!input || !output || !packed || packed >= real || packed > 32u*1024u*1024u ||
        real > 64u*1024u*1024u || u64(real) > u64(packed)*128u) return false;
    lzo_uint written = real;
    const int code = lzo1x_decompress_safe(static_cast<const lzo_byte*>(input), packed,
        static_cast<lzo_byte*>(output), &written, nullptr);
    return code == LZO_E_OK && written == real;
}
"""
    return {source: data + extra.replace(b"\n", nl)}
