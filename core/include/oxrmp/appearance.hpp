#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <map>
#include <vector>
namespace oxrmp {
// Only locally supplied mesh names are registered. Network peers send IDs, never paths.
// FNV-1a is a lookup fingerprint, not a cryptographic identity or proof of ownership.
inline std::string normalize_model(std::string_view input) {
    if(input.empty() || input.size()>160) return {};
    std::string out; out.reserve(input.size());
    for(unsigned char c:input) {
        if(c>='A' && c<='Z') c=static_cast<unsigned char>(c-'A'+'a');
        if(c=='/') c='\\';
        if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='\\')) return {};
        out.push_back(static_cast<char>(c));
    }
    if(out.size()>=4 && out.compare(out.size()-4,4,".ogf")==0) out.resize(out.size()-4);
    if(out.empty() || out.front()=='\\' || out.back()=='\\' || out.find("..")!=std::string::npos
        || out.find('.')!=std::string::npos || out.find("\\\\")!=std::string::npos) return {};
    return out;
}
inline std::uint64_t model_id(std::string_view input) {
    const auto name=normalize_model(input);
    if(name.empty()) return 0;
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned char c:name) { hash^=c; hash*=1099511628211ull; }
    return hash;
}
class AppearanceCatalog {
    std::map<std::uint64_t,std::string> entries_;
    std::vector<std::uint64_t> order_; // preserve locally configured preference, not hash order
public:
    bool add(std::string_view local) {
        auto name=normalize_model(local);
        auto id=model_id(name);
        if(!id) return false;
        auto found=entries_.find(id);
        if(found!=entries_.end()) {
            if(found->second==name) return true;
            found->second.clear(); // ambiguous collision: refuse both
            return false;
        }
        if(entries_.size()>=64) return false;
        entries_.emplace(id,name); order_.push_back(id); return true;
    }
    std::string resolve(std::uint64_t id) const {
        auto it=entries_.find(id);
        return it==entries_.end()?std::string{}:it->second;
    }
    std::string fallback() const {
        for(const auto id:order_) {
            const auto& local=entries_.at(id);
            if(!local.empty()) return local; // never resurrect an ambiguous entry
        }
        return {};
    }
    void clear() { entries_.clear(); order_.clear(); }
};
}
