#pragma once
#include "oxrmp/checkpoint_transfer.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace oxrmp::remote_join_menu {
// Value-only local choice. The actual verified offered campaign, mounted
// content and title owner must be rechecked by Probe before staging and
// consuming. No invitation secret, private key, credential or network
// authorization is read or retained by this picker.
class SavedGuestProfiles final{
    using Guid=personal::Guid;
    using Selection=checkpoint_transfer::Selection;
    std::optional<Selection> offer_;
    std::uint64_t owner_{};
    std::vector<Guid> members_;
    std::optional<Guid> selected_;
    static bool valid(const std::vector<Guid>& ids){
        return ids.size()>1&&ids.size()<=bootstrap::max_managed_guests&&std::is_sorted(ids.begin(),ids.end())&&
            std::adjacent_find(ids.begin(),ids.end())==ids.end()&&std::find(ids.begin(),ids.end(),Guid{})==ids.end();
    }
public:
    bool staged()const noexcept{return offer_.has_value();}
    void clear()noexcept{offer_.reset();members_.clear();selected_.reset();owner_=0;}
    bool begin(std::uint64_t owner,const Selection& offer,std::vector<Guid> members){
        if(staged()||!owner||!checkpoint_transfer::valid(offer)||!valid(members)||
           std::find(members.begin(),members.end(),offer.offer.campaign)!=members.end())return false;
        offer_=offer;owner_=owner;members_=std::move(members);return true;
    }
    bool current(std::uint64_t owner,const Selection& offer)const noexcept{
        return offer_&&owner_==owner&&checkpoint_transfer::same(*offer_,offer);
    }
    std::vector<Guid> choices(std::uint64_t owner,const Selection& offer)const{
        return current(owner,offer)&&!selected_?members_:std::vector<Guid>{};
    }
    bool choose(std::uint64_t owner,const Selection& offer,Guid selected,const std::vector<Guid>& locally_rechecked,bool consent){
        if(!consent||selected_||!current(owner,offer)||members_!=locally_rechecked||
           !std::binary_search(members_.begin(),members_.end(),selected))return false;
        selected_=selected;return true;
    }
    std::optional<Guid> selected(std::uint64_t owner,const Selection& offer,const std::vector<Guid>& locally_rechecked)const noexcept{
        return current(owner,offer)&&members_==locally_rechecked?selected_:std::nullopt;
    }
    bool has_choice()const noexcept{return selected_.has_value();}
};
// Default IP-only title Connect is also the normal returning-player path.
// A protected vault with no exact campaign member is the ONLY way to open
// a fresh pairing. Unknown/unreadable isn't empty, and after the first real
// read a changed roster/offer/owner cannot turn an old identity into a new one.
// This classifier stores only local public GUIDs, never a key or admission.
class IpGuestProfiles final{
    using Guid=personal::Guid;
    using Selection=checkpoint_transfer::Selection;
    std::optional<Selection> offer_;
    std::uint64_t owner_{};
    std::vector<Guid> members_;
    bool fault_{};
public:
    enum class Decision:std::uint8_t {waiting,fresh,single,multiple,changed};
    void clear()noexcept{offer_.reset();owner_=0;members_.clear();fault_=false;}
    Decision observe(std::uint64_t owner,const Selection& offer,
                     const std::optional<std::vector<Guid>>& locally_observed){
        const auto refuse=[&](){fault_=true;return Decision::changed;};
        if(fault_||!owner||!checkpoint_transfer::valid(offer)||
           (offer_&&(owner_!=owner||!checkpoint_transfer::same(*offer_,offer))))return refuse();
        if(!locally_observed)return Decision::waiting; // bounded wait, never interpret as empty
        const auto& ids=*locally_observed;
        if(ids.size()>bootstrap::max_managed_guests||!std::is_sorted(ids.begin(),ids.end())||
           std::adjacent_find(ids.begin(),ids.end())!=ids.end()||std::find(ids.begin(),ids.end(),Guid{})!=ids.end()||
           std::find(ids.begin(),ids.end(),offer.offer.campaign)!=ids.end())return refuse();
        if(offer_){if(members_!=*locally_observed)return refuse();}
        else{offer_=offer;owner_=owner;members_=ids;}
        if(members_.empty())return Decision::fresh;
        return members_.size()==1?Decision::single:Decision::multiple;
    }
    std::optional<Guid> single()const noexcept{
        return !fault_&&offer_&&members_.size()==1?std::optional<Guid>(members_.front()):std::nullopt;
    }
    bool returning()const noexcept{return !fault_&&offer_&&!members_.empty();}
};
// Match the first 12 hex characters of the stable public member portion of
// the invitation, NOT its private key. Ordinal buttons remain independent,
// and exact full identities (not these display strings) are selected.
inline std::string profile_display_code(personal::Guid id){
    constexpr char hex[]="0123456789ABCDEF";std::string code;code.reserve(12);
    for(int n=60;n>=16;n-=4)code.push_back(hex[(id[0]>>n)&15]);
    return code;
}
}
