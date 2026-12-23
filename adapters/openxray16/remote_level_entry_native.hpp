#pragma once
#include "remote_level_entry.hpp"
#include "menu_text.hpp"
namespace oxrmp::remote_entry {
// Call on stock UI thread only after polling the exact host offer and file.
// Unlike IGame_Persistent::Level_ID(name,ver,false), never calls LoadArchive,
// Level_Scan, Level_Set or OnAssetsChanged.
inline Assets inspect_mounted(std::string_view target){
    if(g_pGameLevel||!component(target)||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_levels$"))return Assets::unsupported;
    auto* list=FS.file_list_open("$game_levels$",FS_ListFolders|FS_RootOnly);
    if(!list)return Assets::not_mounted;
    struct Close {decltype(list) p;~Close(){FS.file_list_close(p);}} close{list};
    return mounted(target,*list,[](const std::string& p){return FS.exist("$game_levels$",p.c_str()).Exists;});
}
inline const char* text(Assets s,bool ru){
#define OXRMP_ASSET_LINE(v,r,e) case Assets::v:{static constexpr auto msg=menu_text::russian(u##r);return ru?msg.data():e;}
    switch(s){
    OXRMP_ASSET_LINE(present,"Четыре файла карты доступны в этой копии.","All four map files are visible in this copy.")
    OXRMP_ASSET_LINE(not_mounted,"Карта пока не видна в файлах этой копии.","This copy has no mounted folder for that map.")
    OXRMP_ASSET_LINE(incomplete,"В этой копии не хватает файлов карты.","One or more map files are missing in this copy.")
    OXRMP_ASSET_LINE(ambiguous,"У карты два совпадающих каталога.","Two matching map folders were found.")
    OXRMP_ASSET_LINE(unsupported,"Проверить файлы этой карты не удалось.","Cannot check this map's local files.")
    }
#undef OXRMP_ASSET_LINE
    return "";
}
}
