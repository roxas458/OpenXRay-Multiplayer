#pragma once
#include "menu_session.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>
#include <optional>
#include <string>
#include <string_view>

namespace oxrmp::menu_preferences {
// Local form draft only, never a saved connection, role, invitation or
// authority receipt. The actual Host/Join buttons still verify the adapter,
// transport and content independently, even when these fields are restored.
inline constexpr std::string_view magic="OXRMP-MENU-1\n";
inline std::optional<menu_session::Settings> decode(std::string_view bytes){
    if(bytes.size()>64||bytes.substr(0,magic.size())!=magic)return {};
    bytes.remove_prefix(magic.size());
    const auto one=bytes.find('\n');
    if(one!=1|| (bytes[0]!='0'&&bytes[0]!='1'))return {};
    const bool shared=bytes[0]=='1';bytes.remove_prefix(2);
    const auto split=bytes.find('\n');
    if(split==std::string_view::npos||split==0||split>15)return {};
    const std::string ip(bytes.substr(0,split));
    bytes.remove_prefix(split+1);
    if(bytes.size()<2||bytes.size()>6||bytes.back()!='\n')return {};
    bytes.remove_suffix(1);
    if(ip.find_first_not_of("0123456789.")!=std::string::npos||bytes.find_first_not_of("0123456789")!=std::string_view::npos)return {};
    const std::string port(bytes);
    menu_session::Settings result;
    const auto parsed=shared?menu_session::parse_checkpoint_draft(menu_session::Role::client,ip.c_str(),port.c_str(),result):
        menu_session::parse(menu_session::Role::client,ip.c_str(),port.c_str(),result);
    if(parsed!=menu_session::Input::ok)return {};
    result.shared_campaign=shared;
    result.role=menu_session::Role::solo; // UI draft cannot select a transport role
    return result;
}
inline std::optional<std::string> encode(const menu_session::Settings& draft){
    const auto end=std::find(std::begin(draft.address),std::end(draft.address),'\0');
    if(end==std::end(draft.address))return {};
    std::string bytes(magic);
    bytes+=draft.shared_campaign?"1\n":"0\n";
    bytes.append(draft.address,end);
    bytes+='\n';bytes+=std::to_string(draft.port);bytes+='\n';
    return decode(bytes)?std::optional<std::string>{std::move(bytes)}:std::nullopt;
}
inline std::optional<menu_session::Settings> read(const std::filesystem::path& path)noexcept{
    try{
        std::ifstream in(path,std::ios::binary);if(!in)return {};
        char buf[65];in.read(buf,sizeof buf);const auto n=in.gcount();
        if(in.bad()||n>=65)return {};
        return decode(std::string_view(buf,static_cast<std::size_t>(n)));
    }catch(...){return {};}
}
inline bool save(const std::filesystem::path& path,const menu_session::Settings& draft)noexcept{
    try{
        namespace fs=std::filesystem;
        const auto bytes=encode(draft);if(!bytes||path.empty()||path.parent_path().empty())return false;
        fs::create_directories(path.parent_path());
        for(unsigned n=0;n<8;++n){
            auto stage=path;stage+=std::string(".edit.")+std::to_string(n);
            if(!fs::create_directory(stage))continue;
            struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove(d/"new",e);fs::remove(d,e);}} cleanup{stage};
            const auto temp=stage/"new";
            std::ofstream out(temp,std::ios::binary);out.write(bytes->data(),std::streamsize(bytes->size()));out.flush();out.close();
            if(!out)return false;
            fs::rename(temp,path);return true;
        }
    }catch(...){}
    return false;
}
}
