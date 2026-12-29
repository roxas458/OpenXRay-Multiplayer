#pragma once
#include "oxrmp/endpoint.hpp"
#include <functional>

// Narrow owner-thread operations on the actual native host's bridge.
// The menu may not retain, delete, or poll the ordinary Endpoint itself.
// Every operation is tied to a specific current connection epoch and the
// exact local attachment owner. No control lease / gameplay role is minted.
namespace oxrmp::native {
bool attach_remote_checkpoint_listener(std::uint64_t epoch,std::uint16_t port,const Profile& target,
    party_profile::Guid campaign,const bootstrap::BaselineId& exact_native_base,std::uint64_t session,const char* ip,
    const std::vector<remote_member_auth::CredentialPtr>& approved,const lifetime::Mark& listener,bool consent)noexcept;
bool remote_checkpoint_listener_current(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
bool append_remote_checkpoint_member(std::uint64_t epoch,const lifetime::Mark& listener,const lifetime::Mark& writer_source,
    const remote_member_auth::CredentialPtr& approved,bool consent,std::uint64_t pending_pair=0)noexcept;

bool publish_remote_checkpoint_listener(std::uint64_t epoch,const lifetime::Mark& listener,const Profile& target,
    party_profile::Guid campaign,const bootstrap::BaselineId& base,const checkpoint_transfer::Digest& content,
    std::shared_ptr<const Bytes> image,const lifetime::Mark& source)noexcept;
std::vector<remote_member_auth::PairingRequest> pending_remote_checkpoint_ip_pairings(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
bool approve_remote_checkpoint_ip_pairing(std::uint64_t epoch,const lifetime::Mark& listener,std::uint64_t id,
    const remote_member_auth::CredentialPtr&,bool consent)noexcept;
bool decline_remote_checkpoint_ip_pairing(std::uint64_t epoch,const lifetime::Mark& listener,std::uint64_t id,bool consent)noexcept;
bool pump_remote_checkpoint_listener(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
unsigned remote_checkpoint_authenticated_readers(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
unsigned remote_checkpoint_native_active_count(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
unsigned remote_checkpoint_native_waiting(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
// Read-only, synchronous owner-frame visit of the exact current attached
// requests. The callback may not retain an Endpoint pointer/reference.
using RemoteCheckpointRequestVisitor=std::function<bool(const Endpoint&,const checkpoint_transfer::NativeRequest&)>;
bool visit_remote_checkpoint_native_requests(std::uint64_t epoch,const lifetime::Mark& listener,const RemoteCheckpointRequestVisitor&)noexcept;
// Actual native owner-frame callback only; exact attachment + independently
// sealed stock writer source. No persistent raw Endpoint escape.
using RemoteNativeOwnerVisitor=std::function<bool(Endpoint&)>;
bool visit_remote_native_owner(std::uint64_t epoch,const lifetime::Mark& listener,
    const lifetime::Mark& writer_source,const RemoteNativeOwnerVisitor&)noexcept;
// Signed native active-member ballot. The caller retains the actual local
// selected verified save; only this existing baseline value enters ENet.
enum class RemoteLoadVote{unavailable,voting,unanimous,declined,cancelled};
bool remote_load_no_guests()noexcept; // exact current local host sockets only, not a vote
bool begin_remote_load_vote(const bootstrap::BaselineId& target,std::uint64_t ticket,const lifetime::Mark& pin)noexcept;
RemoteLoadVote remote_load_vote_progress(const bootstrap::BaselineId& target,std::uint64_t ticket)noexcept;
bool consume_remote_load_vote(const bootstrap::BaselineId& target,std::uint64_t ticket)noexcept;
void cancel_remote_load_vote(std::uint64_t ticket)noexcept;
void stop_remote_checkpoint_listener(std::uint64_t epoch,const lifetime::Mark& listener)noexcept;
}
