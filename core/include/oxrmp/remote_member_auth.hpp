#pragma once
#include "oxrmp/dropin_bootstrap_wire.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/personal_profile.hpp"
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <thread>

namespace oxrmp::remote_member_auth {
// Windows-only opt-in cryptographic dependency for remote checkpoint
// preflight, not a native gameplay admission or a stock Session member.
using Digest=std::array<std::uint8_t,32>;
// Public non-secret challenge from the same CNG provider; no fallback.
std::optional<Digest> fresh_challenge()noexcept;
enum class Role:std::uint8_t { host=1,guest=2 };
enum class Direction:std::uint8_t { host_to_guest=1,guest_to_host=2 };
struct Access;
class Secret final {
    Digest bytes_{};
    explicit Secret(Digest&&)noexcept;
    friend struct Access;
public:
    Secret()=default;
    ~Secret();
    Secret(const Secret&)=delete;Secret& operator=(const Secret&)=delete;
    Secret(Secret&&)noexcept;Secret& operator=(Secret&&)noexcept;
};
struct Invitation {personal::Guid member{};Secret secret;};
class Credential final {
    personal::Binding binding_;
    Role role_;
    bool durable_{};
    Secret secret_;
    Credential(personal::Binding,Role,bool,Secret&&);
    friend struct Access;
public:
    Credential(const Credential&)=delete;Credential& operator=(const Credential&)=delete;
    const personal::Binding& binding()const noexcept{return binding_;}
    Role role()const noexcept{return role_;}
    bool durable()const noexcept{return durable_;}
};
using CredentialPtr=std::shared_ptr<const Credential>;
class Grant;
// Explicit owner consent only. Store uses current-user Windows Credential
// Manager, never a transfer/cache/save file or command-line/environment secret.
// Host enrollment creates a new random stable member and stores its secret.
// Display invitation ONLY to local consenting owner for out-of-band delivery.
std::optional<Invitation> enroll_host(const Profile&,personal::Guid campaign,bool locally_confirmed)noexcept;
std::optional<std::string> export_invitation(const Invitation&,bool locally_confirmed)noexcept;
CredentialPtr load(Role,const Profile&,personal::Guid campaign,personal::Guid member,bool locally_confirmed)noexcept;
// No credential material is returned by discovery. A malformed record for
// this exact role/campaign denies the roster; a proven empty roster is empty.
std::optional<std::vector<personal::Guid>> members(Role,const Profile&,personal::Guid campaign,bool locally_confirmed)noexcept;
// Deliberate local re-copy of an EXISTING durable host member's invitation.
// Never allocate a replacement/rotate a secret for a returning member.
std::optional<Invitation> recover_host_invitation(const Profile&,personal::Guid campaign,personal::Guid member,bool locally_confirmed)noexcept;
bool revoke(Role,const Profile&,personal::Guid campaign,personal::Guid member,bool locally_confirmed)noexcept;
// First import is ephemeral. Only after the exact mutual host/guest proof
// can the local owner explicitly persist it. Never overwrite another record.
CredentialPtr import_invitation(const Profile&,personal::Guid campaign,std::string_view code,bool locally_confirmed)noexcept;
CredentialPtr enroll_guest(const Profile&,personal::Guid campaign,personal::Guid member,const Secret&,bool locally_confirmed)noexcept;
bool persist_guest(const CredentialPtr&,const Grant&,bool locally_confirmed)noexcept;
// Read-only proof that this exact authenticated guest key was actually
// retained in the protected local vault. Matching member IDs alone are not
// sufficient. No implicit enrollment, rewrite or new grant.
bool guest_persisted_current(const CredentialPtr&,const Grant&)noexcept;

struct Scope {bootstrap::Offer offer;Digest content{};}; // actual selected content SHA-256
bool valid(const Scope&)noexcept;
bool same(const Scope&,const Scope&)noexcept;
enum class Op:std::uint8_t { hello=1,challenge=2,response=3,finish=4 };
struct Frame {
    Op op{};
    bootstrap::Token token{};
    personal::Guid member{};
    Digest guest_nonce{},host_nonce{},tag{};
};
namespace wire {
inline constexpr std::size_t frame_bytes=148;
bool prefix(const std::uint8_t*,std::size_t)noexcept;
Bytes encode(const Frame&);
std::optional<Frame> decode(const std::uint8_t*,std::size_t)noexcept;
}
// Optional IP pairing: comparison fingerprint only, never a secret to
// type or copy. Host consent must confirm the same fingerprint on the
// intended guest's display. The selected checkpoint still needs ordinary OM.
struct PairingRequest {std::uint64_t id{};std::string address,code;};
namespace pairing {
enum class Op:std::uint8_t {request=1,challenge,ready,approve};
using PublicKey=std::array<std::uint8_t,64>;
using AeadTag=std::array<std::uint8_t,16>;
struct Frame {
    Op op{};bootstrap::Token token{};
    Digest guest_nonce{},host_nonce{};PublicKey guest_key{},host_key{};
    personal::Guid member{};Digest proof{},encrypted{};AeadTag tag{};
};
namespace wire {
inline constexpr std::size_t frame_bytes=4+32+64+128+16+32+32+16;
bool prefix(const std::uint8_t*,std::size_t)noexcept;
Bytes encode(const Frame&);
std::optional<Frame> decode(const std::uint8_t*,std::size_t)noexcept;
}
inline constexpr std::uint64_t window_ms=90000;
class Exchange final {
    struct State;std::unique_ptr<State> state_;
public:
    Exchange(Role,Scope,Digest image,lifetime::Mark,std::uint64_t now);
    ~Exchange();
    Exchange(const Exchange&)=delete;Exchange& operator=(const Exchange&)=delete;
    bool live(std::uint64_t now)const noexcept;
    std::optional<Frame> request(std::uint64_t now)noexcept;
    std::optional<Frame> challenge(const Frame&,std::uint64_t now)noexcept;
    std::optional<Frame> ready(const Frame&,std::uint64_t now)noexcept;
    bool accept_ready(const Frame&,std::uint64_t now)noexcept;
    std::string comparison(std::uint64_t now)const;
    std::optional<Frame> approve(const CredentialPtr&,bool consent,std::uint64_t now)noexcept;
    CredentialPtr accepted(const Frame&,std::uint64_t now)noexcept;
};
}
class Host;class Guest;
class Grant final {
    CredentialPtr credential_;
    Scope scope_;
    lifetime::Mark link_;
    Secret key_;
    const std::thread::id owner_;
    Grant(CredentialPtr,Scope,lifetime::Mark,Secret&&);
    friend class Host;friend class Guest;
    friend bool persist_guest(const CredentialPtr&,const Grant&,bool)noexcept;
    friend bool guest_persisted_current(const CredentialPtr&,const Grant&)noexcept;
    bool live()const noexcept;
public:
    Grant(const Grant&)=delete;Grant& operator=(const Grant&)=delete;
    const personal::Binding& binding()const noexcept{return credential_->binding();}
    bool current(const Scope&,const lifetime::Mark&)const noexcept;
    // Authentication of each exact canonical transfer packet (including its
    // own protocol opcode/fields) under a fresh direction-separated key.
    // The transfer owner must additionally enforce its exact sequence/high
    // water and expected packet type. Raw ENet frames have no such proof.
    std::optional<Digest> sign(Direction,std::uint64_t serial,const std::uint8_t*,std::size_t)const noexcept;
    bool verify(Direction,std::uint64_t serial,const std::uint8_t*,std::size_t,const Digest&)const noexcept;
};
inline constexpr std::uint64_t handshake_ms=15000;
inline constexpr std::size_t authenticated_body_limit=64*1024;
class Host final {
    CredentialPtr credential_;
    Scope scope_;
    lifetime::Mark link_;
    const std::thread::id owner_;
    std::uint64_t started_{};
    unsigned stage_{};
    Frame held_{};
    std::unique_ptr<Grant> grant_;
    bool open(std::uint64_t)const noexcept;
public:
    // Only the local approved credential for this member is passed here.
    // A client claim cannot create or select a credential by itself.
    Host(CredentialPtr,Scope,lifetime::Mark,bool consent,std::uint64_t now);
    Host(const Host&)=delete;Host& operator=(const Host&)=delete;
    std::optional<Frame> challenge(const Frame&,std::uint64_t now)noexcept;
    std::optional<Frame> confirm(const Frame&,std::uint64_t now)noexcept;
    const Grant* grant(const Scope&,const lifetime::Mark&)const noexcept;
};
class Guest final {
    CredentialPtr credential_;
    Scope scope_;
    lifetime::Mark link_;
    const std::thread::id owner_;
    std::uint64_t started_{};
    unsigned stage_{};
    Frame held_{};
    std::unique_ptr<Grant> grant_;
    bool open(std::uint64_t)const noexcept;
public:
    Guest(CredentialPtr,Scope,lifetime::Mark,bool consent,std::uint64_t now);
    Guest(const Guest&)=delete;Guest& operator=(const Guest&)=delete;
    std::optional<Frame> hello(std::uint64_t now)noexcept;
    std::optional<Frame> answer(const Frame&,std::uint64_t now)noexcept;
    bool finish(const Frame&,std::uint64_t now)noexcept;
    const Grant* grant(const Scope&,const lifetime::Mark&)const noexcept;
};
}
