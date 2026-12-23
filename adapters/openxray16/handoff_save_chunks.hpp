#pragma once
#include "oxrmp/handoff_receipts.hpp"
#include "oxrmp/party_reserve_store.hpp"
#include "xrCore/FS.h"
#include <cstdlib>
namespace oxrmp::handoff_runtime {
inline bool audit_enabled(){const char* v=std::getenv("OXRMP_TRANSFER_PREVIEW");return v&&std::string_view(v)=="1";}
// An uncompressed, optional TLV after all original root chunks. Existing
// readers select their own IDs with find_chunk; no vanilla layout is changed.
inline constexpr u32 receipt_chunk=0x46584f48u;
inline void save_chunk(IWriter& stream){
 // One save writer composes both chunks. The reserve contains annotations,
 // never executable item/quest actions. Solo/guest stores have no active world.
 auto reserve_bytes=reserve::local_store().save();
 if(!reserve_bytes.empty())stream.w_chunk(reserve::chunk_tag,reserve_bytes.data(),reserve_bytes.size());
 // Preserve a previously saved audit history when a user later plays with
 // previews off. Ordinary vanilla games have no receipt and write no chunk.
 if(!audit_enabled()&&handoff_receipts::restored_state()==handoff_receipts::Restored::none)return;
 auto data=handoff_receipts::encode(handoff_receipts::snapshot());
 if(!data.empty())stream.w_chunk(receipt_chunk,data.data(),data.size());
}
inline void load_chunk(IReader& stream){
 // Inspect the bounded top-level TLV sequence ourselves: do not ask open_chunk
 // to allocate or decompress an unknown format. Preserve the native read cursor.
 const auto size=stream.length();const auto* base=static_cast<const std::uint8_t*>(stream.begin());
 reserve::local_store().loaded(reserve::load_chunk(base,size));
 std::optional<handoff_receipts::Batch> value;bool present=false,malformed=false;
 for(std::size_t pos=0;pos<size;){
   if(size-pos<8){malformed=true;break;}
   auto u32at=[&](std::size_t k){return std::uint32_t(base[k])|(std::uint32_t(base[k+1])<<8)|
    (std::uint32_t(base[k+2])<<16)|(std::uint32_t(base[k+3])<<24);};
   auto tag=u32at(pos);auto n=u32at(pos+4);pos+=8;if(n>size-pos){malformed=true;break;}
   if((tag&0x7fffffffu)==receipt_chunk){
     if(present||tag!=receipt_chunk){malformed=true;break;}
     present=true;value=handoff_receipts::decode(base+pos,n);
   }
   pos+=n;
 }
 handoff_receipts::replace(malformed?std::nullopt:value,present||malformed);
}
inline void checkpoint_loaded(std::uint64_t content_id){handoff_receipts::loaded_content(content_id);}
inline void checkpoint_saved(std::uint64_t content_id){handoff_receipts::saved_content(content_id);}
}
