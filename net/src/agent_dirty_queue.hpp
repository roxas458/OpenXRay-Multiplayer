#pragma once
#include "oxrmp/campaign.hpp"
#include <array>
#include <cassert>

namespace oxrmp {
// Per recipient, at most one current full incarnation per campaign slot.
// Storage is fixed: 256 captures per scan should not allocate 256 tree nodes.
// Only the two NPC streams use slot indexing; quest IDs have no such contract.
class AgentDirtyQueue final {
    static constexpr std::size_t capacity=max_campaign_agents;
    std::array<std::uint64_t,capacity> ring_{}, queued_{};
    std::size_t head_=0,size_=0;
    std::size_t index(std::size_t i) const noexcept { return (head_+i)%capacity; }
public:
    bool empty() const noexcept { return !size_; }
    std::size_t size() const noexcept { return size_; }
    std::uint64_t operator[](std::size_t i) const noexcept {
        assert(i<size_);return ring_[index(i)];
    }
    void note(std::uint64_t id) noexcept {
        if(!id)return;
        auto& current=queued_[campaign_agent_slot(id)];
        if(id<=current)return;
        if(current)erase(current);
        assert(size_<capacity);
        ring_[index(size_)]=current=id;
        ++size_;
    }
    void erase(std::uint64_t id) noexcept {
        if(!id)return;
        auto& current=queued_[campaign_agent_slot(id)];
        if(current!=id)return;
        // Exact lifetime retirement is rare. Preserve order for every other
        // live actor, including when both the source and output wrap.
        std::size_t i=0;
        while(i<size_&&(*this)[i]!=id)++i;
        assert(i<size_);
        for(;i+1<size_;++i)ring_[index(i)]=(*this)[i+1];
        --size_;current=0;
    }
    void pop(std::size_t n) noexcept {
        assert(n<=size_);
        for(std::size_t i=0;i<n;++i)queued_[campaign_agent_slot((*this)[i])]=0;
        head_=index(n);size_-=n;
    }
};
}
