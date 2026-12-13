#pragma once
#include "oxrmp/protocol.hpp"
#include <memory>
namespace oxrmp {
// Single owner thread only. Experimental loopback transport; no Internet exposure.
class Endpoint {
public:
    Endpoint();
    ~Endpoint();
    Endpoint(const Endpoint&)=delete;
    Endpoint& operator=(const Endpoint&)=delete;
    bool listen(std::uint16_t port, const Profile&);
    bool connect(std::uint16_t port, const Profile&);
    std::vector<Message> poll();
    bool ready();
    bool publish(const Pose&);
    void close();
    std::uint64_t id() const;
    bool active() const;
private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};
}
