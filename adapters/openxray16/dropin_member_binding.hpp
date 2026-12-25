#pragma once
#include "dropin_local_package.hpp"
#include "oxrmp/personal_profile.hpp"
namespace oxrmp::dropin_member {
namespace detail {
inline std::optional<personal::Guid> parse(std::string_view s)noexcept{
    if(s.size()!=32)return {};
    personal::Guid id{};
    for(std::size_t n=0;n<s.size();++n){
        const char c=s[n];unsigned v;
        if(c>='0'&&c<='9')v=unsigned(c-'0');else if(c>='a'&&c<='f')v=unsigned(c-'a'+10);else return {};
        id[n/16]=(id[n/16]<<4)|v;
    }
    return id==personal::Guid{}?std::nullopt:std::optional<personal::Guid>{id};
}
}
// Launcher-owned, same-PC profile metadata only. It proves which member the
// host's local setup intended, NOT that a connected socket belongs to them.
// A separate exact, owner-thread verified enrollment is still mandatory. No
// enrollment, initial gear, network payload or profile writes happen here.
inline std::optional<personal::Binding> binding(const dropin_local::fs::path& transfer,const Profile& profile,personal::Guid campaign) noexcept{
    try{
        namespace io=dropin_local::io;
        if(!party_profile::is_campaign(profile)||transfer.filename()!="transfer"||campaign==personal::Guid{}||
           !io::private_dir(transfer)||!io::private_dir(transfer.parent_path())||
           dropin_local::marker(transfer)!=campaign||!dropin_local::seeded(transfer))return {};
        const auto file=transfer.parent_path()/"guest.member";
        if(!io::ordinary(file,false)||dropin_local::fs::hard_link_count(file)!=1)return {};
        const auto bytes=io::read(file,64,64);if(!bytes||!io::ordinary(file,false)||dropin_local::fs::hard_link_count(file)!=1)return {};
        const std::string_view text(reinterpret_cast<const char*>(bytes->data()),bytes->size());
        const auto session=detail::parse(text.substr(0,32)),player=detail::parse(text.substr(32,32));
        const auto last=std::string_view(profile.manifest).rfind(':');
        if(!session||!player||*player==*session||*player==campaign||last==std::string_view::npos)return {};
        const auto label=std::string_view(profile.manifest).substr(last+1);
        if(label.size()!=38||label.substr(0,6)!="local-"||label.substr(6)!=text.substr(0,32))return {};
        return personal::bind_guest(profile,campaign,*player);
    }catch(...){return {};}
}
// Optional host-local party provision. One exact 32-byte session identifier
// followed by 2..max_guests distinct 32-byte personal identifiers, in the
// protected parent directory (not the mutable transfer package). The legacy
// guest.member must appear exactly once. A malformed present roster is not
// permission to fall back to a differently scoped member.
inline std::optional<std::vector<personal::Binding>> party_bindings(const dropin_local::fs::path& transfer,
        const Profile& profile,personal::Guid campaign) noexcept{
    try{
        const auto first=binding(transfer,profile,campaign);if(!first)return {};
        namespace fs=dropin_local::fs;namespace io=dropin_local::io;
        const auto file=transfer.parent_path()/"guest.party";
        if(!fs::exists(fs::symlink_status(file)))return std::vector<personal::Binding>{*first};
        if(!io::ordinary(file,false)||fs::hard_link_count(file)!=1)return {};
        const auto bytes=io::read(file,32*(bootstrap::max_guests+1));
        if(!bytes||bytes->size()<96||bytes->size()%32||!io::ordinary(file,false)||fs::hard_link_count(file)!=1)return {};
        const auto label=std::string_view(profile.manifest).substr(profile.manifest.rfind(':')+1);
        const std::string_view text(reinterpret_cast<const char*>(bytes->data()),bytes->size());
        const auto session=detail::parse(text.substr(0,32));
        if(!session||label.size()!=38||label.substr(6)!=text.substr(0,32))return {};
        std::vector<personal::Binding> out;
        bool includes_first=false;
        for(std::size_t pos=32;pos<text.size();pos+=32){
            const auto member=detail::parse(text.substr(pos,32));
            if(!member||*member==campaign||*member==*session)return {};
            for(const auto& old:out)if(old.player()==*member)return {};
            auto selected=personal::bind_guest(profile,campaign,*member);if(!selected)return {};
            includes_first=includes_first||*member==first->player();out.push_back(std::move(*selected));
        }
        return includes_first?std::optional<std::vector<personal::Binding>>(std::move(out)):std::nullopt;
    }catch(...){return {};}
}
inline std::optional<std::vector<personal::Binding>> configured_party_bindings(const Profile& profile,personal::Guid campaign)noexcept{
    return dropin_local::opt_in()?party_bindings(dropin_local::configured(),profile,campaign):std::nullopt;
}
inline std::optional<personal::Binding> configured_binding(const Profile& profile,personal::Guid campaign)noexcept{
    if(!dropin_local::opt_in())return {};
    try{
        const auto transfer=dropin_local::configured();
        const auto permitted=party_bindings(transfer,profile,campaign);
        if(!permitted)return {};
        const char* selected=std::getenv("OXRMP_LOCAL_MEMBER_ID");
        std::optional<personal::Guid> id;
        if(!selected||!*selected){
            const auto legacy=binding(transfer,profile,campaign);if(!legacy)return {};
            id=legacy->player(); // still require the same verified roster
        }else id=detail::parse(selected);
        if(!id)return {};
        for(const auto& b:*permitted)if(b.player()==*id)return b;
    }catch(...){}
    return {};
}
}
