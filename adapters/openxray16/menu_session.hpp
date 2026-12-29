#pragma once
#include <cstdint>
namespace oxrmp::menu_session {
// Owner-thread state. Until the menu is explicitly used, preserve the CLI
// launch configuration, including its manifest. Never modify process/user env.
enum class Role { solo, host, client };
enum class Input { ok, bad_address, bad_port };
enum class Link { waiting, connecting, listening, connected, retrying, rejected, failed, local_load };
struct Settings {
    Role role=Role::solo;
    bool shared_campaign=false;
    char address[16]="127.0.0.1";
    std::uint16_t port=29860;
};
Input parse(Role, const char* ip, const char* port, Settings&) noexcept;
// Editable draft may name a VPN; only the role-specific checkpoint parser
// may authorize the subsequent protected campaign setup.
Input parse_checkpoint_draft(Role,const char* ip,const char* port,Settings&) noexcept;
Input parse_checkpoint(Role,const char* ip,const char* port,Settings&) noexcept;
Settings effective() noexcept;
bool wants_campaign() noexcept;
// An explicit stock menu Host/Shared selection, not inherited launch flags.
bool native_menu_host_requested() noexcept;
// One explicit Create Game route, consumed only by the actual stock new_game.
void native_create_entry(bool) noexcept;
bool take_native_create_entry() noexcept;
// Separate explicit cold Continue; never an automatic new-game request.
void native_continue_entry(bool) noexcept;
bool take_native_continue_entry() noexcept;
Link status() noexcept;
// Title only: restore the previous explicit/launch configuration if the
// stock difficulty or save picker is cancelled before the engine consumes it.
void select_cold_host(const Settings&) noexcept;
void cancel_cold_host_selection() noexcept;
void select(const Settings&) noexcept; // resets transport; game UI clears native world/UI first
const char* launch_value(const char* key) noexcept;
}
