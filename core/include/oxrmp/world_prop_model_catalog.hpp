#pragma once
#include "oxrmp/native_world_props.hpp"
#include <array>
#include <chrono>
#include <map>
#include <string>
#include <string_view>

namespace oxrmp::native_world_props {
// Unlike actors/monsters, several stock prop roots are optional. The
// native caller first witnesses a complete local parent-folder listing;
// only genuinely absent roots may be skipped. Never publish a prefix
// when a present directory's native enumeration fails or exceeds budget.
class LocalModelCatalog final {
    std::map<std::uint64_t,std::string> files_;
    Clock::time_point retry_{};bool built_{};
    static char lower(char c)noexcept{return c>='A'&&c<='Z'?char(c-'A'+'a'):c;}
    static bool root_equal(std::string_view folder,std::string_view root)noexcept{
        if(folder.size()!=root.size())return false;
        for(std::size_t n=0;n<folder.size();++n)
            if((folder[n]=='/'?'\\':lower(folder[n]))!=root[n])return false;
        return true;
    }
    static bool ogf(std::string_view leaf)noexcept{
        if(leaf.size()<5)return false;
        const auto n=leaf.size();
        return leaf[n-4]=='.'&&lower(leaf[n-3])=='o'&&lower(leaf[n-2])=='g'&&lower(leaf[n-1])=='f';
    }
public:
    // The existing total file budget is shared across all allowed roots,
    // including non-OGF entries. The separate parent census is also bounded.
    static constexpr std::size_t max_files=32768,max_folders=32768;
    void clear(){files_.clear();retry_={};built_=false;}
    void withdraw(Clock::time_point now){files_.clear();built_=false;retry_=now+std::chrono::seconds(2);}
    bool built()const noexcept{return built_;}
    // ScanRoots(offer) returns only a complete parent listing. ScanFiles
    // receives the remaining total budget before traversing a present root.
    template<class ScanRoots,class ScanFiles>
    std::string get(std::uint64_t hash,Clock::time_point now,ScanRoots scan_roots,ScanFiles scan_files){
        if(!hash)return {};
        if(built_){const auto it=files_.find(hash);if(it!=files_.end())return it->second;}
        if(now<retry_)return {};
        withdraw(now);
        try{
            std::map<std::uint64_t,std::string> staged;
            std::array<bool,model_roots.size()> present{};
            std::size_t folders=0;bool rejected=false;
            const bool roots_complete=scan_roots([&](std::string_view folder){
                if(++folders>max_folders){rejected=true;return false;}
                for(std::size_t n=0;n<model_roots.size();++n)
                    if(root_equal(folder,model_roots[n]))present[n]=true;
                return true;
            });
            if(!roots_complete||rejected)return {};
            std::size_t remaining=max_files;
            for(std::size_t n=0;n<model_roots.size();++n){
                if(!present[n])continue;
                const bool complete=scan_files(model_roots[n],remaining,[&](std::string_view leaf){
                    if(!remaining){rejected=true;return false;}--remaining;
                    if(!ogf(leaf)||leaf.size()>160-std::string_view(model_roots[n]).size())return true;
                    const auto name=model(std::string(model_roots[n])+std::string(leaf));if(name.empty())return true;
                    const auto h=model_id(name);if(!h)return true;
                    auto i=staged.emplace(h,name);
                    if(!i.second&&i.first->second!=name)i.first->second.clear();
                    return true;
                });
                if(!complete||rejected)return {};
            }
            files_.swap(staged);built_=true;retry_=now+std::chrono::seconds(10);
            const auto it=files_.find(hash);return it==files_.end()?std::string{}:it->second;
        }catch(...){return {};}
    }
};
}
