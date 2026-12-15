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
    void close();
    std::uint64_t id() const;
    bool active() const;
private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};
}
