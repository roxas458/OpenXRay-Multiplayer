#pragma once
#include "oxrmp/protocol.hpp"
#include <memory>
namespace oxrmp {
// Single owner thread only. Experimental private LAN transport; no Internet exposure.
bool local_ipv4(const char* address);
class Endpoint {
public:
    Endpoint();
    ~Endpoint();
    Endpoint(const Endpoint&)=delete;
    Endpoint& operator=(const Endpoint&)=delete;
    bool listen(std::uint16_t port, const Profile&, const char* address="127.0.0.1");
    bool connect(std::uint16_t port, const Profile&, const char* address="127.0.0.1");
    std::vector<Message> poll();
    bool ready();
    bool publish(const Pose&);
    bool publish_action(const Action&);
    // Host-only registration of explicitly selected test/catalog objects.
    bool register_world_object(std::uint64_t,ObjectKind,const std::array<std::int32_t,3>&,bool open=false,bool locked=false,bool requestable=true);
    bool observe_world_object(std::uint64_t,bool open,bool locked);
    bool interact(const Interaction&);
    // Explicit synthetic entries only; not connected to native inventory ownership.
    bool register_item(const ItemState&,const std::array<std::int32_t,3>& position);
    bool transfer_item(const ItemTransfer&);
    std::optional<ItemState> item_state(std::uint64_t) const;
    bool observe_contents(std::uint64_t,const std::vector<SectionCount>&);
    std::optional<ContentsSnapshot> container_contents(std::uint64_t) const;
    std::optional<WorldObject> world_object(std::uint64_t) const;
    bool observe_native_item(const NativeItem&);
    std::optional<NativeItem> native_item(std::uint64_t) const;
    std::vector<NativeItem> native_item_snapshots() const;
    // Host-only, unversioned game observations. Guests can only read the mirror.
    bool observe_agent(const AgentState&);
    bool observe_quest(const QuestState&);
    std::vector<AgentState> agent_snapshots() const;
    std::vector<QuestState> quest_snapshots() const;
    void close();
    std::uint64_t id() const;
    bool active() const;
    bool is_ready() const;
private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};
}
