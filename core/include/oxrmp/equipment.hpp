#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace oxrmp {
// Observational appearance slots, not authoritative inventory transactions.
enum class EquipmentSlot : unsigned { outfit, helmet, backpack, held, count };
using Equipment = std::array<std::uint64_t,static_cast<unsigned>(EquipmentSlot::count)>;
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
