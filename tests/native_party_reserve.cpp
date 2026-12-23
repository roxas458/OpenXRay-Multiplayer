// Exercise the real pinned ALife chunk writer and compressed byte stream. The
// inventory reader below is an explicit fixture, not a loaded retail actor.
#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "xrCore/Compression/rt_compressor.h"
#include "handoff_save_chunks.hpp"
#include <cstdio>
using namespace oxrmp;
#define CHECK(b) do{if(!(b)){std::fprintf(stderr,"reserve native: %d\n",__LINE__);return 1;}}while(false)
static int run(){
    reserve::Item item{300,handoff::Section::bandage,0x3f800000u,1,1};
    auto have=[&](uint16_t id)->std::optional<reserve::Item>{return id==300?std::optional<reserve::Item>(item):std::nullopt;};
    auto& store=reserve::local_store();store.refresh("native-stock",have);CHECK(store.mark(item,{}));
    CMemoryWriter output;std::uint32_t marker=0x1234;output.w_chunk(0x24,&marker,sizeof marker);
    handoff_runtime::save_chunk(output);CHECK(output.tell()>12);
    std::vector<std::uint8_t> compressed(rtc_csize(static_cast<u32>(output.tell()))),plain(output.tell());
    auto n=rtc_compress(compressed.data(),compressed.size(),output.pointer(),output.tell());CHECK(n && n<=compressed.size());
    CHECK(rtc_decompress(plain.data(),plain.size(),compressed.data(),n)==plain.size());
    IReader restored(plain.data(),plain.size());CHECK(restored.find_chunk(0x24)==4 && restored.r_u32()==marker);
    const auto pos=restored.tell();store.loaded({});handoff_runtime::load_chunk(restored);CHECK(restored.tell()==pos&&!store.marked(300));
    CHECK(store.refresh("native-stock",have).general[0]==1);
    handoff_runtime::load_chunk(restored);CHECK(store.refresh("other-save",have).general[0]==0);
    handoff_runtime::load_chunk(restored);CHECK(store.refresh("native-stock",[](uint16_t)->std::optional<reserve::Item>{return {};}).general[0]==0);
    return 0;
}
int main(){Memory._initialize();rtc_initialize();auto rc=run();Memory._destroy();return rc;}
