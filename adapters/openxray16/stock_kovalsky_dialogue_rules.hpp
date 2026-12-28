#pragma once
#include <array>
#include <initializer_list>
#include <string_view>
// Only interoperability identifiers identifying the original loaded dialog graph.
// Player-facing lines, localization and effects always come from the mounted game.
namespace oxrmp::stock_kovalsky {
inline constexpr char topic[]="pri_a17_military_base_commander_actor_questions_dialog";
inline constexpr char profile[]="pri_a17_military_colonel_kovalski";
inline constexpr char heli[]="pri_a17_kovalski_know_about_heli";
inline constexpr char source_callback[]="dialogs_pripyat.pri_a17_sokolov_is_not_at_base";
struct Vertex{const char* id;std::initializer_list<const char*> next;};
inline const std::array<Vertex,41> vertices{{
    {"0",{"1"}},
    {"1",{"11","12","13","14","15"}},
    {"9",{"91"}},
    {"11",{"111"}},
    {"12",{"121"}},
    {"13",{"131"}},
    {"14",{"141"}},
    {"15",{}},
    {"91",{"111211","111212","111213"}},
    {"111",{"1111","1112","1113","15"}},
    {"121",{"1211","1113","1114"}},
    {"131",{"1311","1113","1114"}},
    {"141",{"1411","1113","1114"}},
    {"1111",{"11111"}},
    {"1112",{"11121","11122","11123"}},
    {"1113",{"1"}},
    {"1114",{}},
    {"1211",{"12111","12112"}},
    {"1311",{"13111"}},
    {"1411",{"14111"}},
    {"11111",{"111111","1113","1114"}},
    {"11121",{"111211","111212","111213","111111","1113","1114"}},
    {"11122",{"111211","111212","111213","111111","1113","1114"}},
    {"11123",{"111211","111212","111213","111111","1113","1114"}},
    {"12111",{"1113","1114"}},
    {"12112",{"1113","1114"}},
    {"13111",{"1113","1114"}},
    {"14111",{"1113","1114"}},
    {"111111",{"111"}},
    {"111211",{"1112111"}},
    {"111212",{"1112121"}},
    {"111213",{"1112131"}},
    {"1112111",{"11121111","9","111111","1113","1114"}},
    {"1112121",{"11121211","9","111111","1113","1114"}},
    {"1112131",{"11121311","9","111111","1113","1114"}},
    {"11121111",{"111211111"}},
    {"11121211",{"111212111"}},
    {"11121311",{"111213111"}},
    {"111211111",{"9","111111","1113","1114"}},
    {"111212111",{"9","111111","1113","1114"}},
    {"111213111",{"9","111111","1113","1114"}},
}};
inline constexpr std::size_t node_limit(std::string_view dialog)noexcept{return dialog==topic?41:24;}
}
