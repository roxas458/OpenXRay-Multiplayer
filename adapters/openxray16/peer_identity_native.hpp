#pragma once
#include "peer_nickname.hpp"
#include "peer_identity_transport.hpp"
namespace oxrmp::identity_native {
inline std::filesystem::path settings_file(){
    string_path filename;FS.update_path(filename,"$app_data_root$","oxrmp_nickname.txt");
    convert_path_separators(filename);return std::filesystem::path(filename);
}
inline std::string& desired(){
    static std::string name=[](){try{return peer_nick::read(settings_file());}catch(...){return std::string{};}}();
    return name;
}
inline bool persist(const std::string& utf8){
    if(!valid_nickname(utf8))return false;
    try{if(!peer_nick::save(settings_file(),utf8))return false;}catch(...){return false;}
    desired()=utf8;return true;
}
}
