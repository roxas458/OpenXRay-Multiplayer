"""Read-only regressions of exact Windows-only overlay routing and socket fence.

No connection, compiler, Windows invocation, or real VPN is required.
"""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
vpn=read("net/src/checkpoint_vpn.hpp")
ep=read("net/src/endpoint.cpp")
ct=read("net/src/checkpoint_transfer_endpoint.inc")
wire=read("net/src/checkpoint_transfer_impl.inc")
# Existing generic LAN and Free Play never get globally allocated 25/26.
plain=ep.split("bool local_ipv4(",1)[1].split("bool checkpoint_host_ipv4(",1)[0]
assert 'parts[0]==127 || parts[0]==10 || (parts[0]==192 && parts[1]==168)' in plain
assert 'parts[0]==172 && parts[1]>=16 && parts[1]<=31' in plain
assert 'parts[0]==25' not in plain and 'parts[0]==26' not in plain
ordered(vpn,'canonical(', 'count>3','part>255','count>1', 'value&0xffffffu',
        'Famatech Radmin VPN Ethernet Adapter','LogMeIn Hamachi Virtual Ethernet Adapter','GetAdaptersAddresses(AF_INET',
        'adapter_provider(a->Description)','a->OperStatus!=IfOperStatusUp','a->Luid.Value','u->DadState!=IpDadStatePreferred',
        'provider(local)==kind','out.push_back')
assert 'a->FriendlyName' not in vpn
ordered(vpn,'bool route(', 'provider(remote)!=b.kind','remote==b.local',
        'GetBestRoute2(&luid,b.index,&from,&to,0,&row,&best)', 'row.InterfaceLuid.Value!=b.luid',
        'row.InterfaceIndex!=b.index','PrefixLength<8','PrefixLength>32',
        'ntohl(best.Ipv4.sin_addr.s_addr)!=b.local','provider(prefix)!=b.kind','remote&mask',
        'row.DestinationPrefix.PrefixLength>=31')
ordered(vpn,'bool bind(ENetHost* host','host->address.host!=htonl(b.local)','current(b)',
        'IP_IFLIST,on','IP_ADD_IFLIST,index','IP_UNICAST_IF,outgoing','ENET_SOCKOPT_BROADCAST,0',
        'IP_GET_IFLIST','allowed[0]!=index','IP_UNICAST_IF','actual!=index','IP_IFLIST','enabled!=0')
assert 'defined(_WIN32) && defined(IP_IFLIST) && defined(IP_ADD_IFLIST) && defined(IP_GET_IFLIST)' in vpn
assert 'inline bool route(const Binding&,std::uint32_t)noexcept{return false;}' in vpn
assert 'inline bool bind(ENetHost*,const Binding&)noexcept{return false;}' in vpn
ordered(ep,'bool Endpoint::listen_impl(', 'checkpoint&&!local_ipv4(ip)?checkpoint_vpn::local(ip)',
        '(!local_ipv4(ip)&&!vpn)', 'enet_host_create(&address','checkpoint_vpn::bind(p_->host,*vpn)',
        'p_->checkpoint_vpn_scope=vpn')
ordered(ep,'bool Endpoint::connect_with_data(', 'checkpoint&&!local_ipv4(ip)?checkpoint_vpn::peer(ip)',
        '(!local_ipv4(ip)&&!vpn)', 'local.host=ENET_HOST_TO_NET_32(vpn->local)',
        'enet_host_create(vpn?&local:nullptr','checkpoint_vpn::bind(p_->host,*vpn)',
        'checkpoint_vpn::peer_allowed(*vpn,address.host)','enet_host_connect')
ordered(ct,'bool Endpoint::attach_checkpoint_transfer_listener(', 'checkpoint_host_ipv4(ip)',
        'checkpoint_vpn::local(ip)','enet_host_create(&address,bootstrap::max_managed_guests',
        'checkpoint_vpn::bind(listener.get(),*vpn)','checkpoint_vpn_scope=vpn','checkpoint_listener=listener.release()')
ordered(wire,'bool checkpoint_vpn_current(', 'checkpoint_vpn::current(*checkpoint_vpn_scope)',
        'checkpoint_vpn::peer_allowed(*checkpoint_vpn_scope,peer->address.host)','checkpoint_drop(peer)',
        'checkpoint_vpn::peer_allowed(*checkpoint_vpn_scope,remote->address.host)')
ordered(wire,'bool checkpoint_peer_address(', 'checkpoint_vpn::current(*checkpoint_vpn_scope)',
        'checkpoint_vpn::peer_allowed(*checkpoint_vpn_scope,peer->address.host)','checkpoint_local_ipv4(address)')
ordered(wire,'if(e.type==ENET_EVENT_TYPE_CONNECT)','e.data!=ct::capability',
        '!checkpoint_peer_address(e.peer)','checkpoint_peers.size()>=bootstrap::max_managed_guests')
ordered(wire,'row.auth->confirm','checkpoint_host_grant(row)','reserve_checkpoint_member')
ordered(wire,'void poll_attached_checkpoint_transfer()','checkpoint_vpn_current(Clock::now())','enet_host_service(checkpoint_listener')
assert 'checkpoint_guest_ipv4(std::string(host).c_str())' in read("adapters/openxray16/remote_join_probe.hpp")
assert 'checkpoint_host_ipv4(std::string(ip).c_str())' in read("adapters/openxray16/remote_checkpoint_host.hpp")
# Actual menu paths, not just endpoint implementation. Per-frame editing
# checks syntax only; explicit buttons revalidate the exact host/guest role.
menu=read("adapters/openxray16/coop_menu.hpp")
parser=read("adapters/openxray16/menu_session.inc")
ordered(parser,'AddressKind::ordinary?local_ipv4(ip)','AddressKind::checkpoint_draft?checkpoint_ipv4_candidate(ip)',
        'role==Role::host?checkpoint_host_ipv4(ip):checkpoint_guest_ipv4(ip)','if(!valid) return Input::bad_address',
        "if(!raw || !*raw || *raw=='0')",'n>65535','Input parse(Role','AddressKind::ordinary',
        'Input parse_checkpoint_draft(Role','AddressKind::checkpoint_draft','Input parse_checkpoint(Role','AddressKind::checkpoint_verified')
draft=menu.split("bool remote_endpoint(",1)[1].split("void remote_controls()",1)[0]
assert 'parse_checkpoint_draft(Role::client' in draft and 'checkpoint_guest_ipv4' not in draft
assert 'substr(0,4)!="127."' not in draft # exact checkpoint parser accepts 127.0.0.1
ordered(ep,'bool checkpoint_local_ipv4(','local_ipv4(address)','std::strncmp(address,"127.",4)!=0',
    'std::strcmp(address,"127.0.0.1")==0','bool checkpoint_ipv4_candidate(','checkpoint_local_ipv4(address)',
    'bool checkpoint_host_ipv4(','checkpoint_local_ipv4(address)','bool checkpoint_guest_ipv4(','checkpoint_local_ipv4(address)')
ordered(menu,'void start_remote_guest','if(!remote_endpoint(cfg))','if(!checkpoint_guest_ipv4(cfg.address))','if(remote_flow_.verified_only())')
ordered(menu,'void remote_host_button()','parse_checkpoint(Role::host',
        'host.start(cfg.address,cfg.port)')
ordered(menu,'void submit(Role role)','native_host=role==Role::host&&campaign_&&!g_pGameLevel&&(!legacy||!*legacy)',
        'native_host?menu_session::parse_checkpoint(Role::host','menu_session::select_cold_host(next)')
ordered(read("adapters/openxray16/bridge.cpp"),'if(menu_session::native_menu_host_requested())address="127.0.0.1";',
        'if(!local_ipv4(address.c_str())','OXRMP: invalid local connection configuration')

assert 'target_link_libraries(oxrmp_net PRIVATE iphlpapi)' in read("CMakeLists.txt")
assert ';iphlpapi.lib;%(AdditionalDependencies)' in read("tools/patch_windows.py")
assert '("check_checkpoint_vpn_source.py", "")' in read("tools/check_managed_sources.py")
# Pinned ENet binds before processing any receive and never sends before
# the newly created client receives our socket fence.
ordered(read("third_party/enet/host.c"),'enet_socket_create (ENET_SOCKET_TYPE_DATAGRAM)',
        'address != NULL && enet_socket_bind','enet_socket_get_address (host -> socket, & host -> address)')
print("CHECKPOINT_VPN_SOURCE_OK exact adapter, nondefault same-interface unicast, verified Windows socket ingress/egress; generic LAN unchanged")
