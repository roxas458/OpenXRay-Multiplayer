#pragma once
#include "dialogue_view.hpp"
#include "oxrmp/party_identity.hpp"
#include <filesystem>
#include <fstream>
#include <optional>

namespace oxrmp::peer_nick {
// The network and disk are UTF-8. The vanilla editor uses a byte cursor and a
// legacy Russian font. Decode it explicitly; never guess whether two CP1251
// bytes happen to form a valid UTF-8 scalar.
inline std::string edit_bytes(std::string_view utf8) {
    std::string out;
    if(utf8.size()>256)return "?";
    for(std::size_t p=0;p<utf8.size();){
        dialogue_view::Rune c=0;
        auto n=dialogue_view::next(utf8,p,c);if(!n)return "?";
        out.push_back(dialogue_view::legacy(c,true));p+=n;
    }
    return out;
}
inline std::string from_edit(std::string_view bytes) {
    if(bytes.size()>128)return "?";
    std::string out;
    for(unsigned char c:bytes)dialogue_view::append(out,dialogue_view::decode_byte(c,true),384);
    return out;
}
inline std::optional<std::string> normalize(std::string_view text) {
    if(text.size()>128)return {};
    std::string out;bool gap=false;
    for(char c:text){
        if(c==' '){gap=!out.empty();continue;}
        if(gap)out+=' ';
        gap=false;out+=c;
    }
    if(!valid_nickname(out))return {};
    return out;
}
inline std::string read(const std::filesystem::path& path) {
    std::ifstream in(path,std::ios::binary);if(!in)return {};
    char buf[49];in.read(buf,sizeof buf);const auto n=in.gcount();
    if(in.bad()||n>=49)return {};
    std::string text(buf,static_cast<std::size_t>(n));return valid_nickname(text)?text:std::string{};
}
inline bool save(const std::filesystem::path& path,const std::string& value) noexcept {
    try {
        namespace fs=std::filesystem;
        if(!valid_nickname(value)||path.empty())return false;
        fs::create_directories(path.parent_path());
        // Unique temp directory (including concurrent instances); a crash cannot
        // truncate the previous profile. Do not remove another process's file.
        for(unsigned i=0;i<8;++i){
            auto stage=path;stage+=std::string(".edit.")+std::to_string(i);
            if(!fs::create_directory(stage))continue;
            struct Cleanup{fs::path d;~Cleanup(){std::error_code e;fs::remove(d/"new",e);fs::remove(d,e);}} cleanup{stage};
            const auto temp=stage/"new";
            std::ofstream out(temp,std::ios::binary);out.write(value.data(),std::streamsize(value.size()));out.flush();out.close();
            if(!out)return false;
            fs::rename(temp,path);return true;
        }
    }catch(...){}
    return false;
}
}
