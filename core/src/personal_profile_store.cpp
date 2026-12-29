#include "oxrmp/personal_profile_store.hpp"
#include "oxrmp/campaign.hpp"
#include "oxrmp/checkpoint_size.hpp"
#include <fstream>
#include <limits>
#include <system_error>
#if defined(_WIN32)
#include <algorithm>
#include <array>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace oxrmp::personal {
namespace fs=std::filesystem;
namespace {
constexpr char folder[]="oxrmp-personal-v1";
constexpr std::size_t profile_cap=64;
std::string digits(const Guid& id){
    std::string s;constexpr char d[]="0123456789abcdef";
    for(auto word:id)for(int n=60;n>=0;n-=4)s+=d[(word>>n)&15];
    return s;
}
bool plain(const fs::path& p,bool directory){
    const auto st=fs::symlink_status(p);
    if(directory?!fs::is_directory(st):!fs::is_regular_file(st))return false;
#if defined(_WIN32)
    const auto flags=GetFileAttributesW(p.c_str());
    if(flags==INVALID_FILE_ATTRIBUTES||(flags&FILE_ATTRIBUTE_REPARSE_POINT))return false;
#endif
    return directory||fs::hard_link_count(p)==1;
}
// Serialize the existence test, CAS and atomic publish across processes.
// OS releases the lock on exit/crash; the empty lock file is NOT a stale lock.
class Guard {
#if defined(_WIN32)
    HANDLE h_=INVALID_HANDLE_VALUE;
#else
    int fd_=-1;
#endif
public:
    explicit Guard(const fs::path& file){
#if defined(_WIN32)
        h_=CreateFileW(file.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(h_!=INVALID_HANDLE_VALUE){
            BY_HANDLE_FILE_INFORMATION info{};
            if(!GetFileInformationByHandle(h_,&info)||info.nNumberOfLinks!=1||
                (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))){
                CloseHandle(h_);h_=INVALID_HANDLE_VALUE;
            }
        }
#else
        fd_=::open(file.c_str(),O_CREAT|O_RDWR|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK,0600);
        if(fd_>=0){
            struct stat st{};
            if(::fstat(fd_,&st)<0||!S_ISREG(st.st_mode)||st.st_nlink!=1||::flock(fd_,LOCK_EX|LOCK_NB)!=0){
                ::close(fd_);fd_=-1;
            }
        }
#endif
    }
    Guard(const Guard&)=delete;
    Guard& operator=(const Guard&)=delete;
    explicit operator bool() const {
#if defined(_WIN32)
        return h_!=INVALID_HANDLE_VALUE;
#else
        return fd_>=0;
#endif
    }
    ~Guard(){
#if defined(_WIN32)
        if(h_!=INVALID_HANDLE_VALUE)CloseHandle(h_);
#else
        if(fd_>=0)::close(fd_);
#endif
    }
};
std::optional<Record> read(const fs::path& file,const Binding& key){
    if(!plain(file,false))return {};
    const auto n=fs::file_size(file);if(n<fixed_bytes||n>max_bytes)return {};
    Bytes b(static_cast<std::size_t>(n));std::ifstream in(file,std::ios::binary);
    if(!in.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(b.size()))||
       in.peek()!=std::char_traits<char>::eof()||in.bad())return {};
    return decode(key,b);
}
#if defined(_WIN32)
// The std::ofstream flush closes the CRT stream, but does not establish that
// the bytes reached the Win32 file's backing storage. The existing Store
// Guard is still held. Reopen the exact ordinary stage exclusively, compare
// the serialized bytes on that handle, and explicitly flush it before the
// existing same-directory atomic MoveFileExW publication. Close before
// rename so there is no incompatible file-sharing mode.
bool flush_exact_windows_stage(const fs::path& stage,const Bytes& expected) noexcept{
    if(expected.empty())return false;
    const auto file=CreateFileW(stage.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_WRITE_THROUGH,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    BY_HANDLE_FILE_INFORMATION info{};
    bool ok=GetFileType(file)==FILE_TYPE_DISK&&GetFileInformationByHandle(file,&info)&&info.nNumberOfLinks==1&&
        !(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))&&
        ((static_cast<std::uint64_t>(info.nFileSizeHigh)<<32)|info.nFileSizeLow)==expected.size();
    std::array<std::uint8_t,4096> block{};
    for(std::size_t offset=0;ok&&offset<expected.size();){
        const auto wanted=static_cast<DWORD>((std::min)(block.size(),expected.size()-offset));
        DWORD got{};
        ok=ReadFile(file,block.data(),wanted,&got,nullptr)&&got==wanted&&
            std::equal(block.begin(),block.begin()+got,expected.data()+offset);
        offset+=ok?got:0;
    }
    if(ok)ok=FlushFileBuffers(file)!=0;
    return CloseHandle(file)!=0&&ok;
}
#endif
// Only the process holding Guard may use this fixed temp file. After a crash
// during writing, a subsequent holder may discard an ordinary incomplete temp.
bool publish(const fs::path& final,const Binding& key,const Record& rec,bool replace=true){
    const auto bytes=encode(key,rec);if(bytes.empty())return false;
    const auto stage=final.parent_path()/"profile.pending";
    if(fs::exists(fs::symlink_status(stage))&&(!plain(stage,false)||!fs::remove(stage)))return false;
    struct Cleanup{const fs::path& p;~Cleanup(){std::error_code e;fs::remove(p,e);}} cleanup{stage};
    std::ofstream out(stage,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));out.flush();out.close();
    if(!out)return false;
    const auto reread=read(stage,key);
    if(!reread||reread->revision!=rec.revision||!(reread->state==rec.state))return false;
#if defined(_WIN32)
    if(!flush_exact_windows_stage(stage,bytes))return false;
    return MoveFileExW(stage.c_str(),final.c_str(),(replace?MOVEFILE_REPLACE_EXISTING:0)|MOVEFILE_WRITE_THROUGH)!=0;
#else
    const int fd=::open(stage.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
    if(fd<0)return false;
    const bool flushed=::fsync(fd)==0;::close(fd);if(!flushed)return false;
    if(replace)fs::rename(stage,final);
    else{if(::link(stage.c_str(),final.c_str())!=0||::unlink(stage.c_str())!=0)return false;}
    const int dir=::open(final.parent_path().c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if(dir<0)return false;
    const bool committed=::fsync(dir)==0;::close(dir);return committed;
#endif
}
}
fs::path Store::file_for(const Binding& key) const{
    return root_/folder/(digits(key.campaign())+"_"+digits(key.player())+".oprf");
}
Result Store::access(const Binding& key,Arrival visit,const State* next,std::uint32_t expected,StarterKit kit) const noexcept {
    try{
        if((kit!=StarterKit::standard&&!managed_kit(kit))||(kit==StarterKit::managed_armed&&(visit!=Arrival::first||next))||(next&&(!expected||!valid(*next)))||(visit!=Arrival::first&&visit!=Arrival::returning))return {Status::invalid};
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto final=file_for(key),dir=final.parent_path();
        // The optional armed first kit is allowed to create only a genuinely
        // new personal namespace (atomic create, not a prechecked pathname).
        // Never create another starter in an existing or interrupted profile.
        const bool fresh_namespace=fs::create_directory(dir);
        if(kit==StarterKit::managed_armed&&!fresh_namespace)return {Status::conflict};
        if(!plain(dir,true))return {Status::unavailable};
        Guard lock(dir/"store.lock");if(!lock)return {Status::unavailable};
        if(fs::exists(fs::symlink_status(final))){
            auto old=read(final,key);if(!old)return {Status::unreadable};
            if(!next)return {Status::restored,std::move(old)};
            if(old->revision!=expected||expected==(std::numeric_limits<std::uint32_t>::max)()||(old->state.money&&!next->money)||!retains_wound_knowledge(old->state,*next)||!retains_condition_knowledge(old->state,*next)||!retains_metabolism_knowledge(old->state,*next))return {Status::conflict};
            Record rec{expected+1,*next};
            return publish(final,key,rec)?Result{Status::updated,std::move(rec)}:Result{Status::unavailable};
        }
        if(visit!=Arrival::first||next)return {Status::missing};
        std::size_t files=0,entries=0;
        for(const auto& entry:fs::directory_iterator(dir)){
            if(++entries>profile_cap+3)return {Status::full};
            if(entry.path().extension()==".oprf"&&++files>=profile_cap)return {Status::full};
        }
        if(kit==StarterKit::managed_armed&&files)return {Status::conflict};
        Record rec{1,managed_kit(kit)?managed_recipe(kit):starter()};
        return publish(final,key,rec)?Result{Status::created,std::move(rec)}:Result{Status::unavailable};
    }catch(...){return {Status::unavailable};}
}
namespace {
constexpr char checkpoint_folder[]="checkpoints";
constexpr unsigned member_limit=7, checkpoint_limit=512;
constexpr std::size_t group_header=8+16+24+1, group_row=16+2;
constexpr std::size_t group_min=group_header+4, group_max=group_min+128+member_limit*(group_row+max_bytes);
bool checkpoint_key(const Profile& profile,const Guid& campaign,CheckpointKey key){
    return party_profile::is_campaign(profile)&&campaign!=Guid{}&&key.receipt&&key.level&&
        key.level==campaign_level_id(profile.adapter)&&checkpoint_size::valid_image(key.byte_count)&&
        !profile.manifest.empty()&&profile.manifest.size()<=128;
}
std::string word(std::uint64_t w){std::string out;constexpr char hex[]="0123456789abcdef";for(int n=60;n>=0;n-=4)out+=hex[(w>>n)&15];return out;}
bool same_member(const CheckpointMember& a,const CheckpointMember& b){
    return a.key.campaign()==b.key.campaign()&&a.key.player()==b.key.player()&&a.key.manifest()==b.key.manifest()&&
        a.expected_revision==b.expected_revision&&a.state==b.state;
}
bool same_set(const std::vector<CheckpointMember>& a,const std::vector<CheckpointMember>& b){
    return a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),same_member);
}
bool canonical_members(const Profile& profile,Guid campaign,std::vector<CheckpointMember>& members){
    if(members.empty()||members.size()>member_limit)return false;
    std::sort(members.begin(),members.end(),[](const auto& a,const auto& b){return a.key.player()<b.key.player();});
    Guid last{};
    for(const auto& member:members){
        if(member.key.campaign()!=campaign||member.key.manifest()!=profile.manifest||member.key.player()==Guid{}||
           member.key.player()==last||!member.expected_revision||!valid(member.state))return false;
        last=member.key.player();
    }
    return true;
}
Bytes group_encode(const Profile& profile,Guid campaign,CheckpointKey key,const std::vector<CheckpointMember>& members){
    Bytes b{'O','P','C','G',1,static_cast<std::uint8_t>(members.size()),0,0};
    for(auto g:campaign)detail::put(b,g,8);
    for(auto v:{key.level,key.receipt,key.byte_count})detail::put(b,v,8);
    b.push_back(static_cast<std::uint8_t>(profile.manifest.size()));b.insert(b.end(),profile.manifest.begin(),profile.manifest.end());
    for(const auto& member:members){
        const auto row=encode(member.key,{member.expected_revision,member.state});if(row.empty()||row.size()>max_bytes)return {};
        for(auto g:member.key.player())detail::put(b,g,8);
        detail::put(b,row.size(),2);b.insert(b.end(),row.begin(),row.end());
    }
    detail::put(b,detail::check(b,b.size()),4);return b;
}
std::optional<std::vector<CheckpointMember>> group_decode(const Profile& profile,Guid campaign,CheckpointKey key,const Bytes& b){
    if(b.size()<group_min||b.size()>group_max||b[0]!='O'||b[1]!='P'||b[2]!='C'||b[3]!='G'||b[4]!=1||
       !b[5]||b[5]>member_limit||b[6]||b[7])return {};
    const auto end=b.size()-4;std::size_t at=end;
    if(detail::check(b,end)!=detail::get(b,at,4))return {};
    at=8;for(auto g:campaign)if(g!=detail::get(b,at,8))return {};
    for(auto v:{key.level,key.receipt,key.byte_count})if(v!=detail::get(b,at,8))return {};
    if(b[at++]!=profile.manifest.size()||end-at<profile.manifest.size()||!std::equal(profile.manifest.begin(),profile.manifest.end(),b.begin()+at))return {};
    at+=profile.manifest.size();Guid last{};std::vector<CheckpointMember> members;members.reserve(b[5]);
    for(unsigned i=0;i<b[5];++i){
        if(end-at<group_row)return {};
        Guid player{};for(auto& g:player)g=detail::get(b,at,8);
        const auto n=static_cast<std::size_t>(detail::get(b,at,2));
        if(player==Guid{}||player<=last||n<fixed_bytes||n>max_bytes||end-at<n)return {};
        const auto binding=bind_guest(profile,campaign,player);if(!binding)return {};
        auto record=decode(*binding,Bytes(b.begin()+at,b.begin()+at+n));if(!record)return {};
        members.push_back({*binding,record->revision,std::move(record->state)});last=player;at+=n;
    }
    if(at!=end)return {};
    return members;
}
std::optional<std::vector<CheckpointMember>> read_group(const fs::path& file,const Profile& profile,Guid campaign,CheckpointKey key){
#if !defined(_WIN32)
    // The writer holds the same directory lock. A crash between POSIX link and
    // unlink can leave both exact names. Repair only the prescribed same-inode
    // pair; unrelated hard links, symlinks and foreign staging files are refused.
    if(fs::is_regular_file(fs::symlink_status(file))&&fs::hard_link_count(file)==2){
        const auto stage=file.parent_path()/"checkpoint.pending";
        if(file!=stage&&fs::is_regular_file(fs::symlink_status(stage))&&fs::hard_link_count(stage)==2&&fs::equivalent(file,stage)){
            if(!fs::remove(stage))return {};
            const int dir=::open(file.parent_path().c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
            if(dir<0)return {};
            const bool committed=::fsync(dir)==0;::close(dir);if(!committed)return {};
        }
    }
#endif
    if(!plain(file,false))return {};
    const auto n=fs::file_size(file);if(n<group_min||n>group_max)return {};
    Bytes data(static_cast<std::size_t>(n));std::ifstream in(file,std::ios::binary);
    if(!in.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size()))||in.peek()!=std::char_traits<char>::eof()||in.bad())return {};
    return group_decode(profile,campaign,key,data);
}
// Single dedicated campaign-root census while Guard is held. Do not select
// a subset of a known group or fall back from an unreadable/missing profile.
// A durable approved invitation without a physical .oprf remains unelected.
bool closed_members(const fs::path& root,Guid campaign,const std::vector<Guid>& approved,const std::vector<CheckpointMember>& group){
    if(approved.empty()||approved.size()>3||group.empty()||group.size()>approved.size()||
       !std::is_sorted(approved.begin(),approved.end())||std::adjacent_find(approved.begin(),approved.end())!=approved.end()||
       std::binary_search(approved.begin(),approved.end(),Guid{})||std::binary_search(approved.begin(),approved.end(),campaign))return false;
    std::vector<bool> matched(group.size(),false);unsigned entries=0;
    for(const auto& item:fs::directory_iterator(root)){
        // A crash before publishing a profile can leave at most the one
        // fixed staging name in addition to the complete committed roster.
        if(++entries>approved.size()+3)return false;
        const auto leaf=item.path().filename().string();
        if(leaf=="store.lock"){if(!plain(item.path(),false)||item.file_size()!=0)return false;continue;}
        if(leaf==checkpoint_folder){if(!plain(item.path(),true))return false;continue;}
        if(leaf=="profile.pending"){
            // All callers already hold Guard. This exact regular single-link
            // stage was never atomically committed to a physical .oprf.
            // Ignore its bytes, don't promote/remove them, and still require
            // every real committed profile below to match the complete group.
            if(!plain(item.path(),false)||item.file_size()>max_bytes)return false;
            continue;
        }
        std::size_t selected=group.size();
        for(std::size_t i=0;i<group.size();++i)
            if(leaf==digits(campaign)+"_"+digits(group[i].key.player())+".oprf"){
                if(selected!=group.size())return false;selected=i;
            }
        if(selected==group.size()||matched[selected]||!std::binary_search(approved.begin(),approved.end(),group[selected].key.player()))return false;
        const auto& member=group[selected];const auto prior=read(item.path(),member.key);
        if(!prior||prior->revision!=member.expected_revision||(prior->state.money&&!member.state.money)||
           !retains_wound_knowledge(prior->state,member.state)||!retains_condition_knowledge(prior->state,member.state)||
           !retains_metabolism_knowledge(prior->state,member.state))return false;
        matched[selected]=true;
    }
    return std::all_of(matched.begin(),matched.end(),[](bool v){return v;});
}
bool publish_group(const fs::path& final,const Profile& profile,Guid campaign,CheckpointKey key,const std::vector<CheckpointMember>& members){
    const auto data=group_encode(profile,campaign,key,members);if(data.empty()||data.size()>group_max)return false;
    const auto stage=final.parent_path()/"checkpoint.pending";
    if(fs::exists(fs::symlink_status(stage))&&(!plain(stage,false)||!fs::remove(stage)))return false;
    struct Cleanup{const fs::path& p;~Cleanup(){std::error_code e;fs::remove(p,e);}} cleanup{stage};
    std::ofstream out(stage,std::ios::binary|std::ios::trunc);
    out.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));out.flush();out.close();if(!out)return false;
    const auto reread=read_group(stage,profile,campaign,key);if(!reread||!same_set(*reread,members))return false;
#if defined(_WIN32)
    // Do not replace an already sealed immutable receipt.
    if(!flush_exact_windows_stage(stage,data))return false;
    return MoveFileExW(stage.c_str(),final.c_str(),MOVEFILE_WRITE_THROUGH)!=0;
#else
    const int fd=::open(stage.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
    if(fd<0)return false;
    const bool flushed=::fsync(fd)==0;::close(fd);if(!flushed)return false;
    // POSIX link gives atomic no-clobber publication in the same private directory.
    // Remove the staging name before fsync so the finished record has one link.
    if(::link(stage.c_str(),final.c_str())!=0)return false;
    if(::unlink(stage.c_str())!=0)return false;
    const int dir=::open(final.parent_path().c_str(),O_RDONLY|O_DIRECTORY|O_CLOEXEC);
    if(dir<0)return false;
    const bool committed=::fsync(dir)==0;::close(dir);return committed;
#endif
}
}
fs::path Store::checkpoint_file(const Profile& profile,Guid campaign,CheckpointKey key) const{
    if(!checkpoint_key(profile,campaign,key))return {};
    return root_/folder/checkpoint_folder/(digits(campaign)+"_"+word(key.level)+"_"+word(key.receipt)+"_"+word(key.byte_count)+".opcg");
}
CheckpointResult Store::seal_checkpoint(const Profile& profile,Guid campaign,CheckpointKey key,const std::vector<CheckpointMember>& proposed) const noexcept{
    try{
        if(!checkpoint_key(profile,campaign,key)||proposed.empty()||proposed.size()>member_limit)return {Status::invalid};
        auto members=proposed;if(!canonical_members(profile,campaign,members))return {Status::invalid};
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto root=root_/folder;if(!fs::exists(fs::symlink_status(root)))return {Status::missing};
        if(!plain(root,true))return {Status::unavailable};
        Guard lock(root/"store.lock");if(!lock)return {Status::unavailable};
        const auto final=checkpoint_file(profile,campaign,key),dir=final.parent_path();
        fs::create_directory(dir);if(!plain(dir,true))return {Status::unavailable};
        if(fs::exists(fs::symlink_status(final))){
            auto old=read_group(final,profile,campaign,key);if(!old)return {Status::unreadable};
            return same_set(*old,members)?CheckpointResult{Status::restored,std::move(*old)}:CheckpointResult{Status::conflict};
        }
        // Observe every existing independent profile revision under the same lock.
        // No individual profile is changed: group publication is the sole commit.
        for(const auto& member:members){
            const auto path=file_for(member.key);if(!fs::exists(fs::symlink_status(path)))return {Status::missing};
            auto prior=read(path,member.key);if(!prior)return {Status::unreadable};
            if(prior->revision!=member.expected_revision||(prior->state.money&&!member.state.money)||!retains_wound_knowledge(prior->state,member.state)||!retains_condition_knowledge(prior->state,member.state)||!retains_metabolism_knowledge(prior->state,member.state))return {Status::conflict};
        }
        std::size_t entries=0,files=0;for(const auto& entry:fs::directory_iterator(dir)){
            if(++entries>checkpoint_limit+1)return {Status::full};
            if(entry.path().extension()==".opcg"&&++files>=checkpoint_limit)return {Status::full};
        }
        return publish_group(final,profile,campaign,key,members)?CheckpointResult{Status::created,std::move(members)}:CheckpointResult{Status::unavailable};
    }catch(...){return {Status::unavailable};}
}
CheckpointResult Store::create_first_armed_group(const Profile& profile,Guid campaign,CheckpointKey key,
        const std::vector<Binding>& roster,const std::function<bool()>& current) const noexcept{
    try{
        if(!checkpoint_key(profile,campaign,key)||roster.empty()||roster.size()>3||!current)return {Status::invalid};
        const auto starter_state=managed_armed_starter();
        std::vector<CheckpointMember> members;
        for(const auto& binding:roster){
            if(binding.player()==campaign)return {Status::invalid};
            members.push_back({binding,1,starter_state});
        }
        if(!canonical_members(profile,campaign,members)||!current())return {Status::invalid};
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto root=root_/folder;
        // Reserve the entire namespace only once. Never recognize an orphan
        // profile, even a byte-identical starter, as a second first issuance.
        if(!fs::create_directory(root))return {Status::conflict};
        if(!plain(root,true))return {Status::unavailable};
        Guard lock(root/"store.lock");if(!lock)return {Status::unavailable};
        for(const auto& e:fs::directory_iterator(root))if(e.path().filename()!="store.lock")return {Status::conflict};
        const auto final=checkpoint_file(profile,campaign,key),dir=final.parent_path();
        if(!fs::create_directory(dir)||!plain(dir,true))return {Status::unavailable};
        for(const auto& member:members){
            if(!current())return {Status::conflict};
            const Record first{1,starter_state};
            if(!publish(file_for(member.key),member.key,first,false))return {Status::unavailable};
            const auto back=read(file_for(member.key),member.key);
            if(!back||back->revision!=1||!(back->state==starter_state))return {Status::unavailable};
        }
        // Only this final no-clobber group is visible to the native reader.
        // On interruption the existing prefix is preserved, never reissued.
        if(!current()||fs::exists(fs::symlink_status(final)))return {Status::conflict};
        if(!publish_group(final,profile,campaign,key,members))return {Status::unavailable};
        auto verified=read_group(final,profile,campaign,key);
        if(!verified||!same_set(*verified,members)||!current())return {Status::unavailable};
        return {Status::created,std::move(*verified)};
    }catch(...){return {Status::unavailable};}
}
CheckpointResult Store::load_checkpoint(const Profile& profile,Guid campaign,CheckpointKey key) const noexcept{
    try{
        if(!checkpoint_key(profile,campaign,key))return {Status::invalid};
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto root=root_/folder;if(!fs::exists(fs::symlink_status(root)))return {Status::missing};
        if(!plain(root,true))return {Status::unavailable};
        Guard lock(root/"store.lock");if(!lock)return {Status::unavailable};
        const auto final=checkpoint_file(profile,campaign,key),dir=final.parent_path();
        if(!fs::exists(fs::symlink_status(dir)))return {Status::missing};
        if(!plain(dir,true))return {Status::unavailable};
        if(!fs::exists(fs::symlink_status(final)))return {Status::missing};
        auto members=read_group(final,profile,campaign,key);
        return members?CheckpointResult{Status::restored,std::move(*members)}:CheckpointResult{Status::unreadable};
    }catch(...){return {Status::unavailable};}
}
CheckpointResult Store::load_closed_checkpoint(const Profile& profile,Guid campaign,CheckpointKey key,const std::vector<Guid>& approved) const noexcept{
    try{
        if(!checkpoint_key(profile,campaign,key))return {Status::invalid};
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto root=root_/folder;if(!fs::exists(fs::symlink_status(root)))return {Status::missing};
        if(!plain(root,true))return {Status::unavailable};
        Guard lock(root/"store.lock");if(!lock)return {Status::unavailable};
        const auto file=checkpoint_file(profile,campaign,key);
        if(!plain(file.parent_path(),true)||!fs::exists(fs::symlink_status(file)))return {Status::missing};
        auto rows=read_group(file,profile,campaign,key);if(!rows)return {Status::unreadable};
        if(!closed_members(root,campaign,approved,*rows))return {Status::conflict};
        return {Status::restored,std::move(*rows)};
    }catch(...){return {Status::unavailable};}
}
CheckpointResult Store::seal_closed_checkpoint(const Profile& profile,const Profile& target_profile,Guid campaign,CheckpointKey source,CheckpointKey destination,
        const std::vector<Guid>& approved,const std::vector<CheckpointMember>& expected,const std::vector<CheckpointMember>& audited) const noexcept{
    try{
        if(!checkpoint_key(profile,campaign,source)||!checkpoint_key(target_profile,campaign,destination)||
           profile.game!=target_profile.game||profile.protocol!=target_profile.protocol||profile.manifest!=target_profile.manifest)return {Status::invalid};
        const bool same_key=source.level==destination.level&&source.receipt==destination.receipt&&source.byte_count==destination.byte_count;
        auto base=expected,merged=audited;
        if(!canonical_members(profile,campaign,base)||!canonical_members(target_profile,campaign,merged)||base.size()!=merged.size())return {Status::invalid};
        for(std::size_t n=0;n<base.size();++n){
            const auto& a=base[n];const auto& b=merged[n];
            if(a.key.player()!=b.key.player()||a.expected_revision!=b.expected_revision||
               (a.state.money&&!b.state.money)||!retains_wound_knowledge(a.state,b.state)||
               !retains_condition_knowledge(a.state,b.state)||!retains_metabolism_knowledge(a.state,b.state))return {Status::conflict};
        }
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto root=root_/folder;if(!plain(root,true))return {Status::unavailable};
        Guard lock(root/"store.lock");if(!lock)return {Status::unavailable};
        const auto old=checkpoint_file(profile,campaign,source),final=checkpoint_file(target_profile,campaign,destination),dir=old.parent_path();
        if(!plain(dir,true)||!fs::exists(fs::symlink_status(old)))return {Status::missing};
        const auto actual=read_group(old,profile,campaign,source);
        if(!actual||!same_set(*actual,base)||!closed_members(root,campaign,approved,*actual)||
           !closed_members(root,campaign,approved,merged))return {Status::conflict};
        // Repeated byte-identical stock saves may reuse exactly the old
        // immutable group, but a different guest state can never overwrite it.
        if(same_key)return same_set(*actual,merged)?CheckpointResult{Status::restored,*actual}:CheckpointResult{Status::conflict};
        if(fs::exists(fs::symlink_status(final))){
            auto prior=read_group(final,target_profile,campaign,destination);if(!prior)return {Status::unreadable};
            return same_set(*prior,merged)?CheckpointResult{Status::restored,std::move(*prior)}:CheckpointResult{Status::conflict};
        }
        std::size_t entries=0,files=0;for(const auto& entry:fs::directory_iterator(dir)){
            if(++entries>checkpoint_limit+1)return {Status::full};
            if(entry.path().extension()==".opcg"&&++files>=checkpoint_limit)return {Status::full};
        }
        if(!publish_group(final,target_profile,campaign,destination,merged))return {Status::unavailable};
        const auto verified=read_group(final,target_profile,campaign,destination);
        return verified&&same_set(*verified,merged)?CheckpointResult{Status::created,*verified}:CheckpointResult{Status::unavailable};
    }catch(...){return {Status::unavailable};}
}
CheckpointResult Store::seal_closed_checkpoint_enroll(const Profile& profile,Guid campaign,CheckpointKey source,CheckpointKey destination,
        const std::vector<Guid>& approved,const std::vector<CheckpointMember>& expected,
        const std::vector<CheckpointMember>& audited,const CheckpointMember& first)const noexcept{
    try{
        if(!checkpoint_key(profile,campaign,source)||!checkpoint_key(profile,campaign,destination)||
           (source.level==destination.level&&source.receipt==destination.receipt&&source.byte_count==destination.byte_count)||
           first.expected_revision!=1||!(first.state==managed_recipe(StarterKit::managed_armed)))return {Status::invalid};
        auto base=expected,merged=audited;
        if(!canonical_members(profile,campaign,base)||!canonical_members(profile,campaign,merged)||base.size()!=merged.size()||base.size()>=3)return {Status::invalid};
        for(std::size_t n=0;n<base.size();++n){
            const auto& a=base[n];const auto& b=merged[n];
            if(a.key.player()==first.key.player()||a.key.player()!=b.key.player()||a.expected_revision!=b.expected_revision||
               (a.state.money&&!b.state.money)||!retains_wound_knowledge(a.state,b.state)||
               !retains_condition_knowledge(a.state,b.state)||!retains_metabolism_knowledge(a.state,b.state))return {Status::conflict};
        }
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto root=root_/folder;if(!plain(root,true))return {Status::unavailable};
        Guard lock(root/"store.lock");if(!lock)return {Status::unavailable};
        const auto old=checkpoint_file(profile,campaign,source),final=checkpoint_file(profile,campaign,destination),dir=old.parent_path(),new_file=file_for(first.key);
        if(!plain(dir,true)||!fs::exists(fs::symlink_status(old)))return {Status::missing};
        const auto actual=read_group(old,profile,campaign,source);
        if(!actual||!same_set(*actual,base))return {Status::conflict};
        auto complete=merged;complete.push_back(first);
        if(!canonical_members(profile,campaign,complete)||!std::binary_search(approved.begin(),approved.end(),first.key.player()))return {Status::invalid};
        // If a prior identical transaction already completed, only the exact
        // same new group and the exact first independent record are accepted.
        // A preexisting bare/orphan profile can never be reissued.
        if(fs::exists(fs::symlink_status(new_file))){
            const auto prior=read(new_file,first.key);const auto group=read_group(final,profile,campaign,destination);
            return prior&&prior->revision==1&&prior->state==first.state&&group&&same_set(*group,complete)&&
                closed_members(root,campaign,approved,complete)?CheckpointResult{Status::restored,*group}:CheckpointResult{Status::conflict};
        }
        if(!closed_members(root,campaign,approved,*actual)||!closed_members(root,campaign,approved,merged))return {Status::conflict};
        if(fs::exists(fs::symlink_status(final))){
            const auto group=read_group(final,profile,campaign,destination);
            if(!group||!same_set(*group,complete))return {Status::conflict};
        }else{
            std::size_t entries=0,files=0;for(const auto& entry:fs::directory_iterator(dir)){
                if(++entries>checkpoint_limit+1)return {Status::full};
                if(entry.path().extension()==".opcg"&&++files>=checkpoint_limit)return {Status::full};
            }
            // Publish the unadvertised immutable destination *before* the
            // new independent profile. An interrupted group-only prefix does
            // not change the existing closed roster, and cannot admit a guest.
            if(!publish_group(final,profile,campaign,destination,complete))return {Status::unavailable};
        }
        const auto group=read_group(final,profile,campaign,destination);
        if(!group||!same_set(*group,complete)||!closed_members(root,campaign,approved,*actual)||
           fs::exists(fs::symlink_status(new_file)))return {Status::conflict};
        // No-clobber new independent record, under the same actual Store lock.
        // No existing individual profile is changed, not even its revision.
        if(!publish(new_file,first.key,{1,first.state},false))return {Status::unavailable};
        const auto verified=read(new_file,first.key);
        return verified&&verified->revision==1&&verified->state==first.state&&closed_members(root,campaign,approved,complete)?
            CheckpointResult{Status::created,*group}:CheckpointResult{Status::unavailable};
    }catch(...){return {Status::unavailable};}
}
CheckpointResult Store::copy_closed_checkpoint(const Profile& profile,const Profile& target_profile,Guid campaign,CheckpointKey source,CheckpointKey destination,
        const std::vector<Guid>& approved,const std::vector<CheckpointMember>& expected) const noexcept{
    try{
        if(!checkpoint_key(profile,campaign,source)||!checkpoint_key(target_profile,campaign,destination)||
           profile.game!=target_profile.game||profile.protocol!=target_profile.protocol||profile.manifest!=target_profile.manifest)return {Status::invalid};
        auto wanted=expected;if(!canonical_members(profile,campaign,wanted)||!canonical_members(target_profile,campaign,wanted))return {Status::invalid};
        if(!root_.is_absolute()||!plain(root_,true))return {Status::unavailable};
        const auto root=root_/folder;if(!fs::exists(fs::symlink_status(root)))return {Status::missing};
        if(!plain(root,true))return {Status::unavailable};
        Guard lock(root/"store.lock");if(!lock)return {Status::unavailable};
        const auto old=checkpoint_file(profile,campaign,source),final=checkpoint_file(target_profile,campaign,destination),dir=old.parent_path();
        if(!plain(dir,true)||!fs::exists(fs::symlink_status(old)))return {Status::missing};
        const auto actual=read_group(old,profile,campaign,source);
        if(!actual||!same_set(*actual,wanted)||!closed_members(root,campaign,approved,*actual))return {Status::conflict};
        // Source and complete independent profile roster are checked under
        // the SAME OS store lock as this immutable destination publication.
        if(fs::exists(fs::symlink_status(final))){
            auto prior=read_group(final,target_profile,campaign,destination);if(!prior)return {Status::unreadable};
            return same_set(*prior,wanted)?CheckpointResult{Status::restored,std::move(*prior)}:CheckpointResult{Status::conflict};
        }
        std::size_t entries=0,files=0;for(const auto& entry:fs::directory_iterator(dir)){
            if(++entries>checkpoint_limit+1)return {Status::full};
            if(entry.path().extension()==".opcg"&&++files>=checkpoint_limit)return {Status::full};
        }
        if(!publish_group(final,target_profile,campaign,destination,wanted))return {Status::unavailable};
        const auto verified=read_group(final,target_profile,campaign,destination);
        return verified&&same_set(*verified,wanted)?CheckpointResult{Status::created,*verified}:CheckpointResult{Status::unavailable};
    }catch(...){return {Status::unavailable};}
}
}
