#pragma once
#include "oxrmp/world_state.hpp"
#include <string>
#include <string_view>
#include <cstdint>
#include <map>
#include <vector>
namespace oxrmp {
// Exact stable identity in the shared level manifest, not a local engine ID.
// FNV-1a is a lookup fingerprint, not authentication.
struct WorldBinding {
    std::string level,name,section,visual;
    ObjectKind kind=ObjectKind::door;
    bool reverse=false;
    bool operator==(const WorldBinding& o) const {
        return level==o.level && name==o.name && section==o.section && visual==o.visual && kind==o.kind && reverse==o.reverse;
    }
};
inline bool valid_binding_field(std::string_view s) {
    if(s.empty() || s.size()>160) return false;
    for(unsigned char c:s) if(c<33 || c>126 || c=='|' || c==';') return false;
    return true;
}
inline std::uint64_t binding_id(const WorldBinding& b) {
    if(!valid_binding_field(b.level)||!valid_binding_field(b.name)||!valid_binding_field(b.section)||!valid_binding_field(b.visual)
        || (b.kind!=ObjectKind::door && b.kind!=ObjectKind::container) || (b.kind==ObjectKind::container && b.reverse)) return 0;
    std::uint64_t h=14695981039346656037ull;
    auto byte=[&](unsigned char c){h^=c;h*=1099511628211ull;};
    byte(static_cast<unsigned char>(b.kind)); byte(b.reverse?1:0);
    for(const auto* s:{&b.level,&b.name,&b.section,&b.visual}) {
        for(unsigned char c:*s) byte(c);
        byte(0);
    }
    return h;
}
inline std::vector<WorldBinding> parse_bindings(std::string_view text) {
    std::vector<WorldBinding> out;
    if(text.size()>8192) return out;
    std::map<std::uint64_t,WorldBinding> seen;
    std::size_t start=0;
    while(start<text.size()) {
        auto end=text.find(';',start);
        auto row=text.substr(start,end==std::string_view::npos?end:end-start);
        std::vector<std::string> fields;
        std::size_t i=0;
        for(;;) {
            auto j=row.find('|',i); fields.emplace_back(row.substr(i,j==std::string_view::npos?j:j-i));
            if(j==std::string_view::npos) break;
            i=j+1;
        }
        if(fields.size()!=5 || out.size()>=32) return {};
        WorldBinding b{fields[0],fields[2],fields[3],fields[4]};
        if(fields[1]=="door") b.kind=ObjectKind::door;
        else if(fields[1]=="door-reverse") { b.kind=ObjectKind::door; b.reverse=true; }
        else if(fields[1]=="container") b.kind=ObjectKind::container;
        else return {};
        const auto id=binding_id(b);
        if(!id || seen.count(id)) return {};
        for(const auto& old:out) if(old.level==b.level && old.name==b.name) return {};
        seen.emplace(id,b); out.push_back(std::move(b));
        if(end==std::string_view::npos) break;
        start=end+1;
    }
    return out;
}
// Bind to the current local object ID and revision. Rebinding after unload or
// reconnect forces an initial application, even at the same host revision.
class AppliedWorldRevision {
    std::uint64_t epoch_=0;
    std::uint16_t local_=0;
    std::uint32_t revision_=0;
    bool bound_=false;
public:
    bool needs(std::uint64_t epoch,std::uint16_t local,std::uint32_t revision) const {
        return revision && (!bound_ || epoch!=epoch_ || local!=local_ || revision>revision_);
    }
    void applied(std::uint64_t epoch,std::uint16_t local,std::uint32_t revision) {
        epoch_=epoch; local_=local; revision_=revision; bound_=true;
    }
    void clear() { bound_=false; }
};
}
