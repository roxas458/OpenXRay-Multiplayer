#include "Common/Common.hpp"
#include "xrCore/xrCore.h"
#include "handoff_save_chunks.hpp"
#include <cstdio>
using namespace oxrmp;
int main(){
 using namespace handoff_receipts;
 if(!handoff_runtime::audit_enabled())return 1;
 Batch b;w::Packet p{w::Stage::consented,4,0xabcdef01234567ull,2,3,111,handoff::Section::bandage,0x3f123456u,1,1};
 // Model ordinary native root chunks using real OpenXRay reader/writer.
 CMemoryWriter save;save.open_chunk(100);save.w_u32(71);save.close_chunk();
 auto before=save.size();remember(p,2);handoff_runtime::save_chunk(save);if(save.size()<=before)return 2;
 IReader file(save.pointer(),save.size());if(file.find_chunk(100)!=4||file.r_u32()!=71)return 3;
 auto pos=file.tell();replace({},false);handoff_runtime::load_chunk(file);
 if(file.tell()!=pos||snapshot().count!=1||snapshot().rows[0].p.tx!=p.tx||restored_state()!=Restored::valid)return 4;
 handoff_runtime::checkpoint_saved(18);handoff_runtime::checkpoint_loaded(11);if(restored_state()!=Restored::stale)return 5;
 // Crash before write completes: damaged tail is quarantined, not replayed.
 IReader torn(save.pointer(),save.size()-3);handoff_runtime::load_chunk(torn);if(snapshot().count||restored_state()!=Restored::invalid)return 6;
 // Restoring an older vanilla save, or compressing an untrusted chunk, is not
 // a reason to synthesize a replacement item in either inventory.
 IReader old(save.pointer(),before);handoff_runtime::load_chunk(old);if(snapshot().count||restored_state()!=Restored::none)return 7;
 std::vector<std::uint8_t> corrupt(save.pointer(),save.pointer()+save.size());corrupt[before+3]|=0x80;
 IReader broken(corrupt.data(),corrupt.size());handoff_runtime::load_chunk(broken);if(snapshot().count||restored_state()!=Restored::invalid)return 8;
 std::puts("native handoff: original chunk still readable; consent roundtrip; older/torn/foreign data quarantined");return 0;
}
