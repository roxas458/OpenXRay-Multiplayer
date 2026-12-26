#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>
// Synthetic canonical registry metadata only. The native source hook uses
// the actual CALifeObjectRegistry map; this fixture never creates engine CSEs.
struct SavedRegistryFixtureRow {
    std::uint16_t ID{},ID_Parent=UINT16_MAX,m_tSpawnID=UINT16_MAX;
    std::string s_name;
    std::vector<std::uint16_t> children;
    bool saveable=true,redundant_root=false;
    bool can_save()const noexcept{return saveable;}
    bool redundant()const noexcept{return redundant_root;}
};
using SavedRegistryFixture=std::map<std::uint16_t,SavedRegistryFixtureRow*>;
