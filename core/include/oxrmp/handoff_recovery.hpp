#pragma once
#include "oxrmp/handoff_receipts.hpp"
namespace oxrmp::handoff_receipts {
// Recovery classification for an eventual authoritative checkpoint adapter.
// Nothing here can convert permission, a lost ACK, or a token into an item.
// The shipped native adapter only supplies consent, so it CANNOT report applied.
enum class NativeEvidence { unknown, unchanged, debit_recorded, credit_recorded };
enum class Recovery { no_item_change, quarantine_unproven, quarantine_restore, quarantine_source_debited,
                     quarantine_receiver_credited, verified_both };
struct Stamp {std::uint64_t tx{},snapshot{};NativeEvidence observed{};bool independently_verified{};};
inline Recovery classify(const Receipt& r,const Stamp& from,const Stamp& to,std::uint64_t loaded_from,std::uint64_t loaded_to){
 if(r.p.stage!=w::Stage::consented||!w::valid(true,r.local,r.p) || !from.independently_verified||!to.independently_verified||
    from.tx!=r.p.tx||to.tx!=r.p.tx||!from.snapshot||!to.snapshot)return Recovery::quarantine_unproven;
 if(from.snapshot!=loaded_from||to.snapshot!=loaded_to)return Recovery::quarantine_restore;
 bool debited=from.observed==NativeEvidence::debit_recorded,credited=to.observed==NativeEvidence::credit_recorded;
 if(debited&&credited)return Recovery::verified_both;
 if(debited)return Recovery::quarantine_source_debited;
 if(credited)return Recovery::quarantine_receiver_credited;
 if(from.observed==NativeEvidence::unchanged&&to.observed==NativeEvidence::unchanged)return Recovery::no_item_change;
 return Recovery::quarantine_unproven;
}
}
