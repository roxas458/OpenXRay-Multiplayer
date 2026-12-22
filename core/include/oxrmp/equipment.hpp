#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace oxrmp {
// Observational appearance slots, not authoritative inventory transactions.
enum class EquipmentSlot : unsigned { outfit, helmet, backpack, held, count };
using Equipment = std::array<std::uint64_t,static_cast<unsigned>(EquipmentSlot::count)>;
enum class OutfitState:std::uint8_t {unknown,unequipped,equipped};
struct LoadoutDetail {
 OutfitState outfit=OutfitState::unknown;
 std::uint8_t addons=0;bool addons_known=false;
 std::uint64_t detector=0;bool detector_active=false,torch_on=false;std::uint64_t torch=0;
};
inline bool operator==(const LoadoutDetail& a,const LoadoutDetail& b) noexcept {
 return a.outfit==b.outfit&&a.addons==b.addons&&a.addons_known==b.addons_known&&a.detector==b.detector&&
 a.detector_active==b.detector_active&&a.torch_on==b.torch_on&&a.torch==b.torch;
}
inline bool valid_loadout(const Equipment& e,const LoadoutDetail& d) noexcept {
 return static_cast<unsigned>(d.outfit)<=2 && (d.outfit==OutfitState::unknown || ((d.outfit==OutfitState::equipped)==(e[0]!=0)))
  && d.addons<=7 && (!d.addons||(d.addons_known&&e[3])) && (!d.detector_active||d.detector) && (!d.torch_on||d.torch);
}
inline std::uint64_t section_id(std::string_view input) noexcept {
    if(input.empty() || input.size()>128) return 0;
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned char c:input) {
        if(c>='A'&&c<='Z') c=static_cast<unsigned char>(c-'A'+'a');
        if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.')) return 0;
        hash^=c; hash*=1099511628211ull;
    }
    return hash;
}
}
