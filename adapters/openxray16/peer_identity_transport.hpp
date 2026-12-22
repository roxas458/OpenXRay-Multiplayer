#pragma once
#include "oxrmp/party_identity.hpp"
#include <map>
#include <string>
namespace oxrmp::native {
void publish_identity(const PartyIdentity& local);
std::map<std::uint64_t,PartyIdentity> peer_identities();
std::string peer_name(std::uint64_t id);
std::string session_latency(); // empty until a measured live link exists, ms "RTT / jitter"
}
