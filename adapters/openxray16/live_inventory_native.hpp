#pragma once
#include "live_inventory_capture.hpp"
#include "guest_story_native.hpp"
namespace oxrmp::live_inventory::native {
// No active caller: current prepared actors fail actual role verification.
// This read is legal only within the independently proven host native owner
// stack; Map is supplied by its actual child-lifetime owner, never a peer.
struct Snapshot {guest_story::Scope owner;personal::State state;};
using Proof=guest_story::Book::Witness;
std::optional<Snapshot> sample(const guest_story::Book::Ticket&,const Proof& admission_current,const Map&)noexcept;
// The checkpoint witness must attest an exact stock loaded/published prior
// save and frozen live inventory owner on EVERY invocation. No disk write,
// item creation, starter fallback or authority promotion in these helpers.
// Issued only by exact real restored inventory verification. Current narrow
// stage keeps the same native child mapping; a future typed transfer owner
// must supply a separate verified mapping transition before item adds/removes.
class Restored final {
    guest_story::Scope owner_;Map map_;Source source_;
    Restored(guest_story::Scope owner,Map map,Source source):owner_(std::move(owner)),map_(std::move(map)),source_(std::move(source)){}
    friend std::optional<Restored> verify_restored(const guest_story::Book::Ticket&,const Proof&,const Map&,const personal::Store&,personal::CheckpointKey,const Proof&)noexcept;
public:
    bool matches(const guest_story::Scope& scope,const Map& map,const Source& source)const{
        return same_scope(owner_,scope)&&same_map(map_,map)&&source_for(source_,scope)&&source_for(source,scope)&&
            source_.key.level==source.key.level&&source_.key.receipt==source.key.receipt&&source_.key.byte_count==source.key.byte_count&&
            source_.expected_revision==source.expected_revision&&source_.state==source.state;
    }
};
std::optional<Restored> verify_restored(const guest_story::Book::Ticket&,const Proof&,const Map&,const personal::Store&,personal::CheckpointKey,const Proof& checkpoint_current)noexcept;
std::optional<personal_checkpoint_native::Capture> stage_checkpoint(const guest_story::Book::Ticket&,const Proof&,const Map&,const Restored&,const personal::Store&,personal::CheckpointKey,const Proof& frozen_checkpoint_current)noexcept;
}
