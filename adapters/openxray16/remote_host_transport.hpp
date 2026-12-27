#pragma once
#include "oxrmp/endpoint.hpp"

// Narrow owner-thread operations on the actual native host's bridge.
// The menu may not retain, delete, or poll the ordinary Endpoint itself.
// Every operation is tied to a specific current connection epoch and the
// exact local attachment owner. No control lease / gameplay role is minted.
namespace oxrmp::native {
bool attach_remote_checkpoint_listener(std::uint64_t epoch,std::uint16_t port,const Profile& target,
    party_profile::Guid campaign,const bootstrap::BaselineId& exact_native_base,std::uint64_t session,const char* ip,
    const std::vector<remote_member_auth::CredentialPtr>& approved,const lifetime::Mark& listener,bool consent)noexcept;
bool remote_checkpoint_listener_current(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
bool publish_remote_checkpoint_listener(std::uint64_t epoch,const lifetime::Mark& listener,const Profile& target,
    party_profile::Guid campaign,const bootstrap::BaselineId& base,const checkpoint_transfer::Digest& content,
    std::shared_ptr<const Bytes> image,const lifetime::Mark& source)noexcept;
bool pump_remote_checkpoint_listener(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
unsigned remote_checkpoint_native_waiting(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
void stop_remote_checkpoint_listener(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
}
