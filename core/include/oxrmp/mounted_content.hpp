#pragma once
#include "oxrmp/party_profile.hpp"
#include "oxrmp/checkpoint_digest.hpp"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace oxrmp::mounted_content {
// This identity is separate from the durable campaign manifest. It is an
// installed gameplay-content compatibility check, not a save hash, user
// identity, authentication secret, or proof of a genuine retail purchase.
using checkpoint_digest::Digest;
using checkpoint_digest::Sha256;
struct Witness {party_profile::World world;Digest digest{};};
using checkpoint_digest::valid;
inline bool valid(const Witness& w)noexcept{return w.world.valid()&&valid(w.digest);}
inline bool operator==(const Witness& a,const Witness& b)noexcept{return a.world==b.world&&a.digest==b.digest;}

inline constexpr std::size_t max_files=8192,max_name=240;
inline constexpr std::uint64_t max_file=1024ull*1024*1024,max_total=2ull*1024*1024*1024;
// Canonical virtual names are relative to one fixed local mounted alias.
// Only path separator and ASCII case are normalized, never content bytes.
// No disk roots, traversals, ambiguous aliases, or arbitrary peer paths.
inline std::optional<std::string> canonical_name(std::string_view raw){
    if(raw.empty()||raw.size()>max_name)return {};
    std::string name;name.reserve(raw.size());std::size_t begin=0;
    const auto component=[&]{const auto part=std::string_view(name).substr(begin);return !part.empty()&&part!="."&&part!=".."&&part.back()!='.'&&part.back()!=' ';};
    for(char c:raw){
        if(c=='\\'||c=='/'){
            if(!component())return {};
            name.push_back('/');begin=name.size();continue;
        }
        if(static_cast<unsigned char>(c)<32||static_cast<unsigned char>(c)>126||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|')return {};
        name.push_back(c>='A'&&c<='Z'?char(c-'A'+'a'):c);
    }
    return component()?std::optional<std::string>(std::move(name)):std::nullopt;
}
struct Entry {std::string name;std::uint64_t size{};Digest bytes{};};
inline bool put(Sha256& hash,std::uint64_t value,unsigned n)noexcept{
    std::array<std::uint8_t,8> octets{};if(n>octets.size())return false;
    for(unsigned j=0;j<n;++j)octets[j]=std::uint8_t(value>>(j*8u));
    return hash.update(octets.data(),n);
}
// Portable canonical digest of all selected effective resources. Every leaf
// includes its exact byte length and SHA-256 of unpacked content. Sorted
// virtual names bind file identity without absolute path, archive order,
// compression format, timestamps, physical file identifiers or raw bytes.
inline std::optional<Digest> manifest(std::vector<Entry> rows){
    if(rows.empty()||rows.size()>max_files)return {};
    for(const auto& row:rows){const auto name=canonical_name(row.name);if(!name||*name!=row.name||row.size>max_file||!valid(row.bytes))return {};}
    std::sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.name<b.name;});
    Sha256 hash;constexpr std::string_view domain="OXRMP-COP-MOUNTED-CONTENT-V1";
    if(!hash.update(domain.data(),domain.size())||!put(hash,rows.size(),4))return {};
    std::uint64_t total=0;std::string_view previous;
    for(const auto& row:rows){
        if(row.name==previous||row.size>max_total-total)return {};
        previous=row.name;total+=row.size;
        if(!put(hash,row.name.size(),2)||!hash.update(row.name.data(),row.name.size())||!put(hash,row.size,8)||!hash.update(row.bytes.data(),row.bytes.size()))return {};
    }
    const auto digest=hash.finish();return valid(digest)?std::optional<Digest>(digest):std::nullopt;
}
}
