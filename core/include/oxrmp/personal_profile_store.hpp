#pragma once
#include "oxrmp/personal_profile.hpp"
#include <filesystem>

namespace oxrmp::personal {
// Only a future trusted enrollment decision may select first. An absent,
// corrupted or foreign record on reconnect is NEVER a reason to grant a kit.
enum class Arrival { first,returning };
enum class Status { created,restored,updated,missing,conflict,invalid,unreadable,unavailable,full };
struct Result {Status status;std::optional<Record> record{};};
class Store {
    std::filesystem::path root_; // locally configured private application directory
    Result access(const Binding&,Arrival,const State*,std::uint32_t) const noexcept;
public:
    explicit Store(std::filesystem::path trusted_local_root):root_(std::move(trusted_local_root)){}
    std::filesystem::path file_for(const Binding&) const;
    Result join(const Binding& key,Arrival arrival) const noexcept{return access(key,arrival,nullptr,0);}
    // Caller presents the revision it actually observed. This API has no reset,
    // undo or "overwrite whatever exists" mode.
    Result update(const Binding& key,std::uint32_t expected,const State& state) const noexcept{
        return access(key,Arrival::returning,&state,expected);
    }
};
}
