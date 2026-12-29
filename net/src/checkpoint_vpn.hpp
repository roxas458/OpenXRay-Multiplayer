#pragma once
#include <enet/enet.h>
#include <optional>
#include <cstdint>
#include <vector>
#if defined(_WIN32)
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <cwchar>
#endif

namespace oxrmp::checkpoint_vpn {
// These globally allocated IPv4 prefixes are NOT private IPv4. They become
// eligible only via the exact Windows overlay adapter and socket below.
enum class Provider{none,radmin,hamachi};
inline Provider provider(std::uint32_t ip)noexcept{
    switch(ip>>24){case 26:return Provider::radmin;case 25:return Provider::hamachi;default:return Provider::none;}
}
inline std::optional<std::uint32_t> canonical(const char* ip)noexcept{
    if(!ip)return {};
    std::uint32_t value=0;
    for(unsigned n=0;n<4;++n){
        const auto* begin=ip;unsigned count=0,part=0;
        while(*ip>='0'&&*ip<='9'){if(++count>3)return {};part=part*10+unsigned(*ip++-'0');}
        if(!count||part>255||(count>1&&*begin=='0'))return {};
        value=(value<<8)|part;
        if(n<3){if(*ip!='.')return {};++ip;}
    }
    if(*ip||!value||!(value&0xffffffu)||(value&0xffffffu)==0xffffffu)return {};
    return value;
}
struct Binding{
    std::uint32_t local{},index{};std::uint64_t luid{};Provider kind=Provider::none;
    bool same(const Binding& b)const noexcept{return local==b.local&&index==b.index&&luid==b.luid&&kind==b.kind;}
};
#if defined(_WIN32) && defined(IP_IFLIST) && defined(IP_ADD_IFLIST) && defined(IP_GET_IFLIST)
inline Provider adapter_provider(const wchar_t* description)noexcept{
    if(!description)return Provider::none;
    if(!std::wcscmp(description,L"Famatech Radmin VPN Ethernet Adapter"))return Provider::radmin;
    if(!std::wcscmp(description,L"LogMeIn Hamachi Virtual Ethernet Adapter")||
       !std::wcscmp(description,L"Hamachi Network Interface")||
       !std::wcscmp(description,L"Hamachi Network Adapter"))return Provider::hamachi;
    return Provider::none;
}
inline std::vector<Binding> adapters(){
    // No FriendlyName (user-editable alias), no DNS, no public IP discovery.
    ULONG size=15*1024;
    for(unsigned retry=0;retry<3&&size<=1024*1024;++retry){
        std::vector<unsigned char> data(size);
        auto* rows=reinterpret_cast<IP_ADAPTER_ADDRESSES*>(data.data());
        const auto rc=GetAdaptersAddresses(AF_INET,GAA_FLAG_SKIP_ANYCAST|GAA_FLAG_SKIP_MULTICAST|GAA_FLAG_SKIP_DNS_SERVER,nullptr,rows,&size);
        if(rc==ERROR_BUFFER_OVERFLOW)continue;
        if(rc!=NO_ERROR)return {};
        std::vector<Binding> out;
        for(auto* a=rows;a;a=a->Next){
            const auto kind=adapter_provider(a->Description);
            if(kind==Provider::none||a->OperStatus!=IfOperStatusUp||!a->IfIndex||!a->Luid.Value)continue;
            for(auto* u=a->FirstUnicastAddress;u;u=u->Next){
                if(!u->Address.lpSockaddr||u->Address.iSockaddrLength<int(sizeof(sockaddr_in))||
                   u->Address.lpSockaddr->sa_family!=AF_INET||u->DadState!=IpDadStatePreferred)continue;
                const auto local=ntohl(reinterpret_cast<const sockaddr_in*>(u->Address.lpSockaddr)->sin_addr.s_addr);
                if(provider(local)==kind&&(local&0xffffffu)&&(local&0xffffffu)!=0xffffffu)
                    out.push_back({local,a->IfIndex,a->Luid.Value,kind});
            }
        }
        return out;
    }
    return {};
}
inline bool route(const Binding& b,std::uint32_t remote)noexcept{
    if(!b.index||!b.luid||b.kind==Provider::none||provider(remote)!=b.kind||
       remote==b.local||!(remote&0xffffffu)||(remote&0xffffffu)==0xffffffu)return false;
    NET_LUID luid{};luid.Value=b.luid;
    SOCKADDR_INET from{},to{},best{};
    from.Ipv4.sin_family=to.Ipv4.sin_family=AF_INET;
    from.Ipv4.sin_addr.s_addr=htonl(b.local);to.Ipv4.sin_addr.s_addr=htonl(remote);
    MIB_IPFORWARD_ROW2 row{};
    // Exact interface/source and nondefault overlay route. A default/public
    // gateway on another adapter can never satisfy this proof.
    if(GetBestRoute2(&luid,b.index,&from,&to,0,&row,&best)!=NO_ERROR||
       row.InterfaceLuid.Value!=b.luid||row.InterfaceIndex!=b.index||
       row.DestinationPrefix.Prefix.si_family!=AF_INET||row.DestinationPrefix.PrefixLength<8||
       row.DestinationPrefix.PrefixLength>32||best.si_family!=AF_INET||
       ntohl(best.Ipv4.sin_addr.s_addr)!=b.local)return false;
    const auto prefix=ntohl(row.DestinationPrefix.Prefix.Ipv4.sin_addr.s_addr);
    const auto mask=UINT32_MAX<<(32-row.DestinationPrefix.PrefixLength);
    if(provider(prefix)!=b.kind||(remote&mask)!=(prefix&mask))return false;
    // Not a directed subnet broadcast/network address; /31 and /32
    // unicast routes legitimately use both endpoint addresses.
    return row.DestinationPrefix.PrefixLength>=31||((remote&~mask)!=0&&(remote&~mask)!=~mask);
}
inline std::optional<Binding> local(const char* ip)noexcept{
    try{
        const auto address=canonical(ip);if(!address||provider(*address)==Provider::none)return {};
        std::optional<Binding> found;
        for(const auto& b:adapters())if(b.local==*address){if(found)return {};found=b;}
        return found;
    }catch(...){return {};}
}
inline std::optional<Binding> peer(const char* ip)noexcept{
    try{
        const auto address=canonical(ip);if(!address||provider(*address)==Provider::none)return {};
        std::optional<Binding> found;
        for(const auto& b:adapters())if(route(b,*address)){if(found)return {};found=b;}
        return found;
    }catch(...){return {};}
}
inline bool current(const Binding& expected)noexcept{
    try{unsigned count=0;for(const auto& b:adapters())if(b.same(expected))++count;return count==1;}
    catch(...){return false;}
}
inline bool bind(ENetHost* host,const Binding& b)noexcept{
    if(!host||host->address.host!=htonl(b.local)||!current(b))return false;
    // IFLIST documents plain DWORD IF_INDEX inputs/outputs; the distinct
    // IP_UNICAST_IF SET explicitly requires network order. Require the exact
    // readback from IFLIST, rather than assuming an unsupported filter works.
    const DWORD on=1,index=b.index,outgoing=htonl(b.index);
    const auto set=[&](int option,const DWORD& value){return setsockopt(host->socket,IPPROTO_IP,option,
        reinterpret_cast<const char*>(&value),sizeof(value))==0;};
    if(!set(IP_IFLIST,on)||!set(IP_ADD_IFLIST,index)||!set(IP_UNICAST_IF,outgoing)||
       enet_socket_set_option(host->socket,ENET_SOCKOPT_BROADCAST,0)!=0)return false;
    // Confirm one exact allowed ingress interface and the pinned egress.
    // If these Win10 1803+ options are unsupported, never fall back.
    DWORD allowed[2]{},actual=0,enabled=0;int len=sizeof(allowed);
    if(getsockopt(host->socket,IPPROTO_IP,IP_GET_IFLIST,reinterpret_cast<char*>(allowed),&len)!=0||
       len!=sizeof(DWORD)||allowed[0]!=index)return false;
    len=sizeof(actual);
    // Microsoft IP_UNICAST_IF takes a network-order index on SET but
    // returns the host-order index on GET.
    if(getsockopt(host->socket,IPPROTO_IP,IP_UNICAST_IF,reinterpret_cast<char*>(&actual),&len)!=0||
       len!=sizeof(actual)||actual!=index)return false;
    len=sizeof(enabled);
    return getsockopt(host->socket,IPPROTO_IP,IP_IFLIST,reinterpret_cast<char*>(&enabled),&len)==0&&enabled!=0;
}
#else
inline bool route(const Binding&,std::uint32_t)noexcept{return false;}
inline std::optional<Binding> local(const char*)noexcept{return {};}
inline std::optional<Binding> peer(const char*)noexcept{return {};}
inline bool current(const Binding&)noexcept{return false;}
inline bool bind(ENetHost*,const Binding&)noexcept{return false;}
#endif
inline bool peer_allowed(const Binding& b,std::uint32_t network_ip)noexcept{
    return route(b,ENET_NET_TO_HOST_32(network_ip));
}
}
