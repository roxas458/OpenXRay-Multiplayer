#pragma once
#include "oxrmp/level_env_modifiers.hpp"
#include "xrEngine/Environment.h"
namespace oxrmp::guest_level_modifiers {
// This Viewer alone owns stock modifier values for the already mounted map.
// No environment audio reload, script, scheduler, ALife or network field.
class Owner final {
    friend class Scope;
    xr_vector<CEnvModifier> rows_;bool captured_=false;
public:
    bool available()const noexcept{return captured_;}
    bool capture(){
        if(captured_||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||FS.m_Flags.test(CLocatorAPI::flBuildCopy)||!FS.path_exist("$level$"))return false;
        string_path path{};
        if(!FS.exist(path,"$level$","level.env_mod")){captured_=true;return true;}
        const auto* entry=FS.GetFileDesc(path);
        if(!entry||entry->size_real>level_env_modifiers::max_bytes||entry->size_compressed>level_env_modifiers::max_bytes)return false;
        const auto expected=entry->size_real;
        auto* file=FS.r_open(path);if(!file)return false;
        struct Close{IReader*& r;~Close(){FS.r_close(r);}} close{file};
        if(file->length()!=expected)return false;
        const auto layout=level_env_modifiers::scan(file->begin(),file->length());if(!layout)return false;
        xr_vector<CEnvModifier> exact;exact.reserve(layout->rows.size());
        for(const auto& row:layout->rows){
            IReader payload(static_cast<std::uint8_t*>(file->begin())+row.offset,row.size);
            exact.emplace_back();exact.back().load(&payload,layout->version);
            if(payload.elapsed()!=0)return false;
        }
        rows_.swap(exact);captured_=true;return true;
    }
};
// Only the actual one Environment::OnFrame pass sees this local map's rows.
// Old title or ordinary SP modifier values are restored even on exceptions.
class Scope final {
    CEnvironment& env;xr_vector<CEnvModifier>& rows;
public:
    Scope(CEnvironment& view,Owner& owner):env(view),rows(owner.rows_){rows.swap(env.Modifiers);}
    Scope(const Scope&)=delete;Scope& operator=(const Scope&)=delete;
    ~Scope(){rows.swap(env.Modifiers);}
};
}
