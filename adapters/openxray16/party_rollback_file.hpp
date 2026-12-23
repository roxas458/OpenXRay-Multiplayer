#pragma once
#include "checkpoint_file.hpp"
#include <memory>
#include <vector>

namespace oxrmp::party_disk {
// A receipt identifies the local bytes on the wire. Exact disk and load
// validation below is byte-for-byte, NOT just a comparison of the receipt.
struct Image {
    std::vector<std::uint8_t> bytes;
    std::uint64_t receipt=0;
};
using Pinned=std::shared_ptr<const Image>;
inline Pinned capture(const std::uint32_t* header,const void* compressed,std::size_t n) noexcept {
    constexpr std::size_t cap=128u*1024u*1024u;
    if(!header||!compressed||!n||n>cap||header[0]!=UINT32_MAX||!header[1]||!header[2]||header[2]>512u*1024u*1024u)return {};
    try {
        auto image=std::make_shared<Image>();
        image->bytes.resize(sizeof(checkpoint_file::Header)+n);
        std::memcpy(image->bytes.data(),header,sizeof(checkpoint_file::Header));
        std::memcpy(image->bytes.data()+sizeof(checkpoint_file::Header),compressed,n);
        image->receipt=checkpoint_file::fingerprint(image->bytes.data(),image->bytes.size());
        return image->receipt?image:Pinned{};
    }catch(...){return {};}
}
inline std::string slot_name(std::uint64_t session,std::uint32_t generation,std::uint64_t member) {
    // Extra constant component distinguishes party16 from legacy cp_<nonce>_<tx>_<peer>.
    if(!session||!generation||!member)return {};
    return "oxrmp_cp_16_"+std::to_string(session)+"_"+std::to_string(generation)+"_"+std::to_string(member);
}
inline bool disk_op(bool create,const std::filesystem::path& dir,const std::string& slot,const Image& image) noexcept {
    if(slot.compare(0,12,"oxrmp_cp_16_")||!checkpoint_file::valid_slot(slot)||image.bytes.size()<=sizeof(checkpoint_file::Header))return false;
    try {
        checkpoint_file::Header h{};
        std::memcpy(h.data(),image.bytes.data(),sizeof(h));
        const auto* body=image.bytes.data()+sizeof(h);
        const auto n=image.bytes.size()-sizeof(h);
        if(create)return checkpoint_file::publish(dir,slot,h,body,n);
        const auto file=dir/(slot+".scop");
        if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(file)))return false;
        return checkpoint_file::verify(file,h,body,n);
    }catch(...){return false;}
}
inline bool publish(const std::filesystem::path& dir,const std::string& slot,const Image& image) noexcept {return disk_op(true,dir,slot,image);}
inline bool matches_disk(const std::filesystem::path& dir,const std::string& slot,const Image& image) noexcept {return disk_op(false,dir,slot,image);}
// Short-lived fallback while a newer checkpoint is being sealed. Restore only after
// a fresh host challenge for exactly this member's previous slot, never by scanning
// a directory for an old save. A receipt alone is not proof of the local bytes.
struct Previous {
    std::string slot; Pinned held;
    Pinned challenge(const std::filesystem::path& dir,const std::string& expected,
                     std::uint64_t receipt) const noexcept {
        if(!receipt||!held||slot!=expected||held->receipt!=receipt||!matches_disk(dir,slot,*held))return {};
        return held;
    }
};

}
