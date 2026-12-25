#pragma once
// Included only in the pinned local xrGame console implementation. Export the
// effective mounted bytes of two named CoP resources, never arbitrary files.
#include "xrCore/LocatorAPI.h"
#include "xrCore/FS.h"
#include "xrEngine/xr_ioc_cmd.h"
#include "xrEngine/IGame_Level.h"
#include "xrEngine/defines.h"
#include <algorithm>
#include <array>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace oxrmp::surge_source_export {
namespace fs=std::filesystem;
constexpr std::size_t max_bytes=2u*1024u*1024u;
struct Resource {const char* alias;const char* source;const char* leaf;};
constexpr std::array<Resource,2> resources{{
    {"$game_scripts$","surge_manager.script","surge_manager.script"},
    {"$game_config$","misc\\surge_manager.ltx","surge_manager.ltx"}
}};
using Bytes=std::vector<char>;
struct Reader {
    IReader* stream;
    ~Reader(){if(stream)FS.r_close(stream);}
};

inline std::optional<Bytes> read_resource(const Resource& resource){
    string_path filename{};
    if(!FS.path_exist(resource.alias)||!FS.update_path(filename,resource.alias,resource.source,false))return {};
    // Bound the already registered entry before the native archive decompressor
    // is called. No generic external-file registration or raw DB parsing.
    const auto* entry=FS.GetFileDesc(filename);
    if(!entry||!entry->size_real||entry->size_real>max_bytes||
       !entry->size_compressed||entry->size_compressed>max_bytes)return {};
    const auto expected=entry->size_real;
    Reader reader{FS.r_open(filename)};
    auto* stream=reader.stream;
    if(!stream||stream->length()!=expected||!stream->pointer())return {};
    const auto* data=static_cast<const char*>(stream->pointer());
    return Bytes(data,data+expected);
}

inline bool write_new(const fs::path& path,const Bytes& bytes){
    if(bytes.empty()||bytes.size()>max_bytes)return false;
#if defined(_WIN32)
    // CREATE_NEW (not CREATE_ALWAYS) rejects an existing file or link, even
    // if another process wrote to the new diagnostic directory concurrently.
    HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0;
    const bool ok=WriteFile(file,bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)&&
        written==bytes.size()&&FlushFileBuffers(file);
    return CloseHandle(file)&&ok;
#else
    const int file=::open(path.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
    if(file<0)return false;
    std::size_t offset=0;
    while(offset<bytes.size()){
        const auto count=::write(file,bytes.data()+offset,bytes.size()-offset);
        if(count<0&&errno==EINTR)continue;
        if(count<=0)break;
        offset+=static_cast<std::size_t>(count);
    }
    const bool ok=offset==bytes.size()&&::fsync(file)==0;
    return ::close(file)==0&&ok;
#endif
}

inline bool verify_exact(const fs::path& path,const Bytes& expected){
    std::ifstream in(path,std::ios::binary);
    Bytes check(expected.size());
    return in.read(check.data(),static_cast<std::streamsize>(check.size()))&&check==expected&&
        in.peek()==std::char_traits<char>::eof()&&!in.bad();
}

inline void run() noexcept {
    try {
        // A cold local CoP main menu only. No level, peer command, actor or
        // campaign state is used or modified. Refuse debug FS build-copy mode.
        if(g_pGameLevel||GEnv.isDedicatedServer||!CallOfPripyatMode||!xr_FS||
           !FS.m_Flags.test(CLocatorAPI::flReady)||
           FS.m_Flags.test(CLocatorAPI::flBuildCopy)){
            Msg("! OXRMP surge export: start the local CoP main menu before loading a game.");return;
        }
        std::array<Bytes,resources.size()> contents;
        std::size_t index=0;
        for(const auto& resource:resources){
            auto value=read_resource(resource);
            if(!value){Msg("! OXRMP surge export: unavailable or oversized mounted resource %s %s; nothing exported.",resource.alias,resource.source);return;}
            contents[index++]=std::move(*value);
        }
        string_path output{};
        if(!FS.path_exist("$app_data_root$")||!FS.update_path(output,"$app_data_root$","oxrmp-surge-source",false)){
            Msg("! OXRMP surge export: no local app-data directory.");return;
        }
        std::string spelling=output;
#if !defined(_WIN32)
        std::replace(spelling.begin(),spelling.end(),'\\','/');
#endif
        const auto directory=fs::absolute(fs::path(spelling)).lexically_normal();
        // Existing diagnostic folders are never reused; a failed write leaves
        // an explicitly incomplete directory and requires the owner to rename it.
        if(!fs::create_directory(directory)){
            Msg("! OXRMP surge export: existing directory, will not overwrite: %s",directory.string().c_str());return;
        }
        for(std::size_t i=0;i<contents.size();++i){
            const auto destination=directory/resources[i].leaf;
            if(!write_new(destination,contents[i])||!verify_exact(destination,contents[i])){
                Msg("! OXRMP surge export: incomplete output, do not use; rename %s before retry.",directory.string().c_str());return;
            }
        }
        Msg("OXRMP surge export: two exact mounted resources saved locally in %s",directory.string().c_str());
        Msg("OXRMP surge export: for private diagnostics only; not installed, not uploaded.");
    } catch(...) {
        Msg("! OXRMP surge export: failed. No complete source export confirmed; check for an incomplete local output folder.");
    }
}
}

class CCC_OXRMPExportSurgeSource final : public IConsole_Command {
public:
    explicit CCC_OXRMPExportSurgeSource(pcstr name):IConsole_Command(name){bEmptyArgsHandled=true;}
    void Execute(pcstr args) override {
        if(args&&*args){InvalidSyntax();return;}
        oxrmp::surge_source_export::run();
    }
    void Save(IWriter*) override {}
};
