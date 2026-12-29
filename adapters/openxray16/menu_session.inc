// Compiled once, inside the portable bridge's translation unit.
namespace oxrmp::menu_session {
namespace {
Settings selected{};
char service[6]="29860";
bool explicitly_selected=false,guest_load_quarantine=false,native_create_pending=false,native_continue_pending=false;
Settings cold_previous{};
bool cold_staged=false,cold_previous_explicit=false,cold_previous_quarantine=false;
Link current_link=Link::waiting;
}
namespace {
enum class AddressKind{ordinary,checkpoint_draft,checkpoint_verified};
Input parse_endpoint(Role role,const char* ip,const char* raw,Settings& out,AddressKind kind) noexcept {
    Settings result;
    result.role=role;
    if(role!=Role::solo) {
        const bool valid=kind==AddressKind::ordinary?local_ipv4(ip):
            kind==AddressKind::checkpoint_draft?checkpoint_ipv4_candidate(ip):
            role==Role::host?checkpoint_host_ipv4(ip):checkpoint_guest_ipv4(ip);
        if(!valid) return Input::bad_address;
        if(!raw || !*raw || *raw=='0') return Input::bad_port;
        unsigned n=0;
        for(const char* p=raw;*p;++p) {
            if(*p<'0'||*p>'9') return Input::bad_port;
            n=n*10+unsigned(*p-'0');
            if(n>65535) return Input::bad_port;
        }
        result.port=static_cast<std::uint16_t>(n);
        std::snprintf(result.address,sizeof result.address,"%s",ip);
    }
    out=result;
    return Input::ok;
}
}
Input parse(Role role,const char* ip,const char* raw,Settings& out) noexcept{
    return parse_endpoint(role,ip,raw,out,AddressKind::ordinary);
}
Input parse_checkpoint_draft(Role role,const char* ip,const char* raw,Settings& out) noexcept{
    return role==Role::solo?Input::bad_address:parse_endpoint(role,ip,raw,out,AddressKind::checkpoint_draft);
}
Input parse_checkpoint(Role role,const char* ip,const char* raw,Settings& out) noexcept{
    return role==Role::solo?Input::bad_address:parse_endpoint(role,ip,raw,out,AddressKind::checkpoint_verified);
}
const char* launch_value(const char* key) noexcept {
    if(!explicitly_selected) return std::getenv(key);
    if(std::strcmp(key,"OXRMP_MODE")==0)
        return selected.role==Role::host?"host":(selected.role==Role::client?"client":nullptr);
    if(std::strcmp(key,"OXRMP_GAME")==0) return "cop";
    if(std::strcmp(key,"OXRMP_MANIFEST")==0) {
        // The isolated launcher chooses a stable label for BOTH installations.
        // Selecting Host again must not rename that campaign. The normal
        // profile builder still validates the supplied label and both GUIDs.
        const char* probe=std::getenv("OXRMP_LOCAL_DROPIN");
        if(selected.shared_campaign&&selected.role!=Role::solo&&probe&&!std::strcmp(probe,"1"))
            if(const char* label=std::getenv(key))return label;
        return "cop-local-test";
    }
    if(std::strcmp(key,"OXRMP_ADDRESS")==0) return selected.address;
    if(std::strcmp(key,"OXRMP_PORT")==0) return service;
    return std::getenv(key);
}
bool native_menu_host_requested() noexcept {
    const auto* legacy=std::getenv("OXRMP_LOCAL_DROPIN");
    return explicitly_selected&&selected.role==Role::host&&selected.shared_campaign&&(!legacy||!*legacy);
}
void native_create_entry(bool requested) noexcept {native_create_pending=requested&&native_menu_host_requested();}
bool take_native_create_entry() noexcept {
    const bool requested=native_create_pending&&native_menu_host_requested();
    if(requested)cold_staged=false; // the stock engine accepted the selection
    native_create_pending=false;return requested;
}
void native_continue_entry(bool requested) noexcept {native_continue_pending=requested&&native_menu_host_requested();}
bool take_native_continue_entry() noexcept {
    const bool requested=native_continue_pending&&native_menu_host_requested();
    if(requested)cold_staged=false; // the stock engine accepted the selection
    native_continue_pending=false;return requested;
}
bool wants_campaign() noexcept {
    if(explicitly_selected) return selected.role!=Role::solo && selected.shared_campaign;
    const char* mode=std::getenv("OXRMP_MODE"),*flag=std::getenv("OXRMP_SHARED_CAMPAIGN");
    return mode && (!std::strcmp(mode,"host")||!std::strcmp(mode,"client")) && flag&&!std::strcmp(flag,"1");
}
Settings effective() noexcept {
    if(explicitly_selected) return selected;
    Settings result;
    const char* role=std::getenv("OXRMP_MODE"),*ip=std::getenv("OXRMP_ADDRESS"),*port=std::getenv("OXRMP_PORT");
    if(role && (!std::strcmp(role,"host") || !std::strcmp(role,"client")))
        parse(!std::strcmp(role,"host")?Role::host:Role::client,ip?ip:"127.0.0.1",port?port:"29860",result);
    result.shared_campaign=wants_campaign();
    return result;
}
Link status() noexcept { return current_link; }
void select(const Settings& config) noexcept {
    cold_staged=false;guest_load_quarantine=false;native_create_pending=false;native_continue_pending=false;
    native::stop(); // release even when retry was latched by a rejected handshake
    selected=config; explicitly_selected=true;
    std::snprintf(service,sizeof service,"%u",unsigned(selected.port));
}
void cancel_cold_host_selection() noexcept {
    if(!cold_staged)return;
    cold_staged=false;native_create_pending=false;native_continue_pending=false;
    selected=cold_previous;explicitly_selected=cold_previous_explicit;
    guest_load_quarantine=cold_previous_quarantine;current_link=guest_load_quarantine?Link::local_load:Link::waiting;
    std::snprintf(service,sizeof service,"%u",unsigned(selected.port));
    // Called only at the title, before a native world or an invitation.
    // Back must never stop an active hosted world or touch any save.
}
void select_cold_host(const Settings& config) noexcept {
    cancel_cold_host_selection();
    cold_previous=selected;cold_previous_explicit=explicitly_selected;cold_previous_quarantine=guest_load_quarantine;
    select(config);
    cold_staged=native_menu_host_requested();
}
}
