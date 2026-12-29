#include "oxrmp/remote_member_auth.hpp"
#include <algorithm>
#include <cstring>
#include <utility>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#include <wincred.h>
#endif

namespace oxrmp::remote_member_auth {
namespace {
void wipe(void* p,std::size_t n)noexcept{
    auto* out=static_cast<volatile std::uint8_t*>(p);while(n--)*out++=0;
}
struct WipedDigest {
    Digest value{};
    ~WipedDigest(){wipe(value.data(),value.size());}
};
struct Wiped {
    Bytes value;
    ~Wiped(){wipe(value.data(),value.size());}
};
bool nonzero(const Digest& a)noexcept{
    std::uint8_t v=0;for(auto b:a)v|=b;return v!=0;
}
bool constant_equal(const Digest& a,const Digest& b)noexcept{
    unsigned v=0;for(std::size_t i=0;i<a.size();++i)v|=unsigned(a[i]^b[i]);return v==0;
}
bool random(Digest& out)noexcept{
#ifdef _WIN32
    return BCryptGenRandom(nullptr,out.data(),static_cast<ULONG>(out.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)>=0&&nonzero(out);
#else
    (void)out;return false; // no cryptographic provider
#endif
}
bool hmac_into(const Digest& key,const Bytes& data,Digest& result)noexcept{
    if(!nonzero(key)||data.empty()||data.size()>authenticated_body_limit+2048)return false;
#ifdef _WIN32
    BCRYPT_ALG_HANDLE alg=nullptr;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG)<0)return false;
    struct Alg{BCRYPT_ALG_HANDLE h;~Alg(){BCryptCloseAlgorithmProvider(h,0);}} close{alg};
    DWORD object_bytes=0,hash_bytes=0,read=0;
    if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&object_bytes),sizeof(object_bytes),&read,0)<0||
       read!=sizeof(object_bytes)||!object_bytes||object_bytes>65536||
       BCryptGetProperty(alg,BCRYPT_HASH_LENGTH,reinterpret_cast<PUCHAR>(&hash_bytes),sizeof(hash_bytes),&read,0)<0||
       read!=sizeof(hash_bytes)||hash_bytes!=32)return false;
    try{
        Wiped object;object.value.resize(object_bytes);
        BCRYPT_HASH_HANDLE hash=nullptr;
        if(BCryptCreateHash(alg,&hash,object.value.data(),object_bytes,const_cast<PUCHAR>(key.data()),static_cast<ULONG>(key.size()),0)<0)return false;
        struct Hash{BCRYPT_HASH_HANDLE h;~Hash(){BCryptDestroyHash(h);}} finish{hash};
        if(BCryptHashData(hash,const_cast<PUCHAR>(data.data()),static_cast<ULONG>(data.size()),0)<0||
           BCryptFinishHash(hash,result.data(),static_cast<ULONG>(result.size()),0)<0||!nonzero(result)){wipe(result.data(),result.size());return false;}
        return true;
    }catch(...){return false;}
#else
    (void)key;(void)data;(void)result;return false;
#endif
}
std::optional<Digest> hmac(const Digest& key,const Bytes& data)noexcept{
    Digest result{};if(!hmac_into(key,data,result))return {};return result;
}
bool role_ok(Role role)noexcept{return role==Role::host||role==Role::guest;}
bool binding_ok(const personal::Binding& binding)noexcept{
    return !binding.manifest().empty()&&binding.manifest().size()<=128&&binding.campaign()!=personal::Guid{}&&
        binding.player()!=personal::Guid{}&&binding.player()!=binding.campaign();
}
bool binding_same(const personal::Binding& a,const personal::Binding& b)noexcept{
    return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();
}
bool scope_member(const Scope& scope,const personal::Binding& member)noexcept{
    return valid(scope)&&binding_ok(member)&&member.campaign()==scope.offer.campaign&&member.manifest()==scope.offer.target.manifest;
}
namespace codec=bootstrap::wire::codec;
void guid(Bytes& out,personal::Guid id){for(auto x:id)codec::put(out,x,8);}
void digest(Bytes& out,const Digest& bytes){out.insert(out.end(),bytes.begin(),bytes.end());}
Digest read_digest(codec::Reader& in){Digest out{};std::copy_n(in.d,out.size(),out.begin());in.d+=out.size();in.n-=out.size();return out;}
void domain(Bytes& out,std::string_view purpose){
    // Bind the entire mutual proof and application lane to the current
    // checkpoint build contract. Durable invitation/vault identity is unchanged.
    constexpr std::string_view name="OXRMP-REMOTE-MEMBER-OCPZ-v1";
    out.insert(out.end(),name.begin(),name.end());out.push_back(0);
    out.insert(out.end(),purpose.begin(),purpose.end());out.push_back(0);
}
std::optional<Bytes> transcript(std::string_view purpose,const Scope& scope,const Frame& frame){
    if(!valid(scope)||!(frame.token==scope.offer.token)||frame.member==personal::Guid{}||
       !nonzero(frame.guest_nonce)||!nonzero(frame.host_nonce))return {};
    const auto offer=bootstrap::wire::pack(bootstrap::wire::Frame{scope.offer});if(offer.empty())return {};
    Bytes out;domain(out,purpose);codec::put(out,offer.size(),4);out.insert(out.end(),offer.begin(),offer.end());
    digest(out,scope.content);guid(out,frame.member);digest(out,frame.guest_nonce);digest(out,frame.host_nonce);return out;
}
bool same_exchange(const Frame& a,const Frame& b)noexcept{
    return a.token==b.token&&a.member==b.member&&constant_equal(a.guest_nonce,b.guest_nonce)&&
        constant_equal(a.host_nonce,b.host_nonce);
}
std::optional<Bytes> application(Direction direction,std::uint64_t serial,const std::uint8_t* data,std::size_t n){
    if((direction!=Direction::host_to_guest&&direction!=Direction::guest_to_host)||!serial||!data||!n||n>authenticated_body_limit)return {};
    Bytes out;out.reserve(n+64);domain(out,"application-frame");out.push_back(static_cast<std::uint8_t>(direction));
    codec::put(out,serial,8);codec::put(out,n,4);out.insert(out.end(),data,data+n);return out;
}
Direction send_direction(Role role)noexcept{return role==Role::host?Direction::host_to_guest:Direction::guest_to_host;}
constexpr char hex_digits[]="0123456789abcdef";
void append_guid(std::string& out,personal::Guid value){for(auto word:value)for(int n=60;n>=0;n-=4)out.push_back(hex_digits[(word>>n)&15]);}
void append_digest(std::string& out,const Digest& value){for(auto b:value){out.push_back(hex_digits[b>>4]);out.push_back(hex_digits[b&15]);}}
int hex(char c)noexcept{return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
std::optional<personal::Guid> parse_guid(std::string_view s)noexcept{
    if(s.size()!=32)return {};
    personal::Guid g{};for(std::size_t i=0;i<s.size();++i){const int b=hex(s[i]);if(b<0)return {};g[i/16]=(g[i/16]<<4)|unsigned(b);}
    return g==personal::Guid{}?std::nullopt:std::optional<personal::Guid>(g);
}
#ifdef _WIN32
std::wstring target_prefix(Role role,personal::Guid campaign){
    std::string id=role==Role::host?"OXRMP.RemoteMember.V1.Host.":"OXRMP.RemoteMember.V1.Guest.";
    append_guid(id,campaign);id.push_back('.');
    return std::wstring(id.begin(),id.end());
}
std::wstring target_name(Role role,const personal::Binding& b){
    auto prefix=target_prefix(role,b.campaign());std::string member;append_guid(member,b.player());
    prefix.append(member.begin(),member.end());return prefix;
}
// Serialize cooperating writers/revocations, including simultaneous game
// processes. Never break a held or non-owned lock. The current OS user
// remains the trust boundary for direct Credential Manager administration.
class VaultWriter final{
    HANDLE mutex_{};bool held_{};
public:
    explicit VaultWriter(const std::wstring& target){
        const auto name=L"Local\\OXRMP.Vault."+target;
        mutex_=CreateMutexW(nullptr,FALSE,name.c_str());
        if(mutex_){
            const auto outcome=WaitForSingleObject(mutex_,0);
            held_=outcome==WAIT_OBJECT_0||outcome==WAIT_ABANDONED;
        }
    }
    ~VaultWriter(){if(mutex_){if(held_)ReleaseMutex(mutex_);CloseHandle(mutex_);}}
    VaultWriter(const VaultWriter&)=delete;VaultWriter& operator=(const VaultWriter&)=delete;
    explicit operator bool()const noexcept{return held_;}
};
// One closed local record. Stable profile manifest excludes the current map;
// exact level/base/content are bound independently into each wire transcript.
bool record(Wiped& out,Role role,const personal::Binding& binding,const Digest& key){
    if(!role_ok(role)||!binding_ok(binding)||!nonzero(key))return false;
    auto& b=out.value;b={'O','X','M','K',1,static_cast<std::uint8_t>(role),0,0};
    guid(b,binding.campaign());guid(b,binding.player());b.push_back(static_cast<std::uint8_t>(binding.manifest().size()));
    b.insert(b.end(),binding.manifest().begin(),binding.manifest().end());digest(b,key);return true;
}
struct Stored {
    PCREDENTIALW p{};
    ~Stored(){if(p){if(p->CredentialBlob)wipe(p->CredentialBlob,p->CredentialBlobSize);CredFree(p);}}
};
bool read_local(Role role,const personal::Binding& binding,Digest& key)noexcept{
    try{
        if(!role_ok(role)||!binding_ok(binding))return false;
        const auto target=target_name(role,binding);Stored stored;
        if(!CredReadW(target.c_str(),CRED_TYPE_GENERIC,0,&stored.p)||!stored.p)return false;
        const auto& c=*stored.p;
        if(c.Type!=CRED_TYPE_GENERIC||c.Persist!=CRED_PERSIST_LOCAL_MACHINE||!c.TargetName||target!=c.TargetName||
           !c.CredentialBlob||c.CredentialBlobSize!=73+binding.manifest().size())return false;
        const auto* data=c.CredentialBlob;codec::Reader in{data+8,c.CredentialBlobSize-8};
        if(std::memcmp(data,"OXMK",4)||data[4]!=1||data[5]!=static_cast<unsigned>(role)||data[6]||data[7])return false;
        const personal::Guid campaign{in.get(8),in.get(8)},member{in.get(8),in.get(8)};
        const auto n=in.get(1);
        if(campaign!=binding.campaign()||member!=binding.player()||n!=binding.manifest().size()||in.n!=n+32||
           std::string_view(reinterpret_cast<const char*>(in.d),n)!=binding.manifest())return false;
        in.d+=n;in.n-=n;
        std::copy_n(in.d,key.size(),key.begin());return nonzero(key);
    }catch(...){return false;}
}
// Only the precise application-owned role/campaign prefix, never general
// vault discovery. Credential contents returned by the OS are wiped before
// releasing the enumeration; only validated stable member IDs leave it.
std::optional<std::vector<personal::Guid>> enumerate_bindings(Role role,const Profile& profile,personal::Guid campaign)noexcept{
    try{
        if(!role_ok(role)||!party_profile::is_campaign(profile)||campaign==personal::Guid{})return {};
        const auto prefix=target_prefix(role,campaign),filter=prefix+L"*";
        struct Entries{
            DWORD n{};PCREDENTIALW* rows{};
            ~Entries(){if(rows){for(DWORD i=0;i<n;++i)if(rows[i]&&rows[i]->CredentialBlob)wipe(rows[i]->CredentialBlob,rows[i]->CredentialBlobSize);CredFree(rows);}}
        } entries;
        if(!CredEnumerateW(filter.c_str(),0,&entries.n,&entries.rows)){
            if(GetLastError()==ERROR_NOT_FOUND)return std::vector<personal::Guid>{};
            return {};
        }
        if(!entries.rows||entries.n>bootstrap::max_managed_guests)return {};
        std::vector<personal::Guid> out;out.reserve(entries.n);
        for(DWORD i=0;i<entries.n;++i){
            const auto* row=entries.rows[i];
            if(!row||!row->TargetName||row->Type!=CRED_TYPE_GENERIC||row->Persist!=CRED_PERSIST_LOCAL_MACHINE)return {};
            const std::wstring_view target(row->TargetName);
            if(target.size()!=prefix.size()+32||target.substr(0,prefix.size())!=prefix)return {};
            std::string suffix;suffix.reserve(32);
            for(const auto ch:target.substr(prefix.size())){if(static_cast<unsigned long>(ch)>127)return {};suffix.push_back(static_cast<char>(ch));}
            const auto member=parse_guid(suffix);if(!member||*member==campaign||std::find(out.begin(),out.end(),*member)!=out.end())return {};
            const auto binding=personal::bind_guest(profile,campaign,*member);if(!binding)return {};
            Digest key{};const bool exact=read_local(role,*binding,key);wipe(key.data(),key.size());if(!exact)return {};
            out.push_back(*member);
        }
        std::sort(out.begin(),out.end());return out;
    }catch(...){return {};}
}
bool write_local(Role role,const personal::Binding& binding,const Digest& key)noexcept{
    try{
        const auto target=target_name(role,binding);VaultWriter lock(target);if(!lock)return false;
        Stored prior;
        if(CredReadW(target.c_str(),CRED_TYPE_GENERIC,0,&prior.p)){
            Digest old{};const bool same=read_local(role,binding,old)&&constant_equal(old,key);wipe(old.data(),old.size());
            return role==Role::guest&&same; // never silently rotate a host or guest credential
        }
        if(GetLastError()!=ERROR_NOT_FOUND)return false;
        Wiped blob;if(!record(blob,role,binding,key))return false;
        CREDENTIALW item{};item.Type=CRED_TYPE_GENERIC;item.TargetName=const_cast<LPWSTR>(target.c_str());
        item.Persist=CRED_PERSIST_LOCAL_MACHINE;item.CredentialBlobSize=static_cast<DWORD>(blob.value.size());item.CredentialBlob=blob.value.data();
        if(!CredWriteW(&item,0))return false;
        Digest read{};const bool exact=read_local(role,binding,read)&&constant_equal(read,key);wipe(read.data(),read.size());return exact;
    }catch(...){return false;}
}
#else
bool read_local(Role,const personal::Binding&,Digest&)noexcept{return false;}
bool write_local(Role,const personal::Binding&,const Digest&)noexcept{return false;}
std::optional<std::vector<personal::Guid>> enumerate_bindings(Role,const Profile&,personal::Guid)noexcept{return {};}
#endif
}

Secret::Secret(Digest&& bytes)noexcept:bytes_(bytes){wipe(bytes.data(),bytes.size());}
Secret::~Secret(){wipe(bytes_.data(),bytes_.size());}
Secret::Secret(Secret&& other)noexcept:Secret(std::move(other.bytes_)){}
Secret& Secret::operator=(Secret&& other)noexcept{
    if(this!=&other){wipe(bytes_.data(),bytes_.size());bytes_=other.bytes_;wipe(other.bytes_.data(),other.bytes_.size());}return *this;
}
Credential::Credential(personal::Binding b,Role role,bool durable,Secret&& key)
    :binding_(std::move(b)),role_(role),durable_(durable),secret_(std::move(key)){}
struct Access {
    static const Digest& key(const Secret& s)noexcept{return s.bytes_;}
    static const Digest& key(const Credential& c)noexcept{return key(c.secret_);}
    static Secret secret(Digest&& bytes)noexcept{return Secret(std::move(bytes));}
    static CredentialPtr credential(personal::Binding b,Role role,bool durable,Secret&& key){
        return CredentialPtr(new Credential(std::move(b),role,durable,std::move(key)));
    }
};
namespace {
bool credential_current(const CredentialPtr& cred)noexcept{
    if(!cred||!role_ok(cred->role())||!binding_ok(cred->binding())||!nonzero(Access::key(*cred)))return false;
    if(!cred->durable())return cred->role()==Role::guest; // local ephemeral invite, never host enrollment
    Digest stored{};const bool ok=read_local(cred->role(),cred->binding(),stored)&&constant_equal(stored,Access::key(*cred));
    wipe(stored.data(),stored.size());return ok;
}
std::optional<Digest> proof(const Credential& c,std::string_view purpose,const Scope& scope,const Frame& f){
    const auto data=transcript(purpose,scope,f);return data?hmac(Access::key(c),*data):std::nullopt;
}
std::optional<Secret> session_key(const Credential& c,const Scope& scope,const Frame& f){
    const auto data=transcript("transport-key",scope,f);if(!data)return {};
    Digest key{};if(!hmac_into(Access::key(c),*data,key)){wipe(key.data(),key.size());return {};}
    return Access::secret(std::move(key));
}
bool frame_for(const Scope& scope,const CredentialPtr& credential,const Frame& f,Op op)noexcept{
    return credential&&f.op==op&&f.token==scope.offer.token&&f.member==credential->binding().player()&&
        scope_member(scope,credential->binding())&&nonzero(f.guest_nonce)&&
        (op==Op::hello?!nonzero(f.host_nonce)&&!nonzero(f.tag):nonzero(f.host_nonce)&&nonzero(f.tag));
}
}

std::optional<Invitation> enroll_host(const Profile& profile,personal::Guid campaign,bool consent)noexcept{
    try{
        if(!consent||!party_profile::is_campaign(profile)||campaign==personal::Guid{})return {};
#ifdef _WIN32
        VaultWriter roster(target_prefix(Role::host,campaign)+L"roster");if(!roster)return {};
        const auto enrolled=enumerate_bindings(Role::host,profile,campaign);
        if(!enrolled||enrolled->size()>=bootstrap::max_managed_guests)return {};
#endif
        Digest member_bytes{},key{};
        if(!random(member_bytes)||!random(key)){wipe(key.data(),key.size());return {};}
        auto secret=Access::secret(std::move(key));
        personal::Guid member{};for(unsigned i=0;i<16;++i)member[i/8]=(member[i/8]<<8)|member_bytes[i];
        const auto binding=personal::bind_guest(profile,campaign,member);
        if(!binding||!binding_ok(*binding)||!write_local(Role::host,*binding,Access::key(secret)))return {};
        return Invitation{member,std::move(secret)};
    }catch(...){return {};}
}
std::optional<std::string> export_invitation(const Invitation& invite,bool consent)noexcept{
    try{
        if(!consent||invite.member==personal::Guid{}||!nonzero(Access::key(invite.secret)))return {};
        std::string result;result.reserve(96);append_guid(result,invite.member);append_digest(result,Access::key(invite.secret));
        return std::optional<std::string>(std::move(result));
    }catch(...){return {};}
}
CredentialPtr load(Role role,const Profile& profile,personal::Guid campaign,personal::Guid member,bool consent)noexcept{
    try{
        if(!consent||!role_ok(role))return {};
        auto binding=personal::bind_guest(profile,campaign,member);if(!binding||!binding_ok(*binding))return {};
        Digest key{};const bool read=read_local(role,*binding,key);
        auto secret=Access::secret(std::move(key));if(!read)return {};
        return Access::credential(std::move(*binding),role,true,std::move(secret));
    }catch(...){return {};}
}
std::optional<std::vector<personal::Guid>> members(Role role,const Profile& profile,personal::Guid campaign,bool consent)noexcept{
    if(!consent)return {};
    return enumerate_bindings(role,profile,campaign);
}
std::optional<Invitation> recover_host_invitation(const Profile& profile,personal::Guid campaign,personal::Guid member,bool consent)noexcept{
    const auto credential=load(Role::host,profile,campaign,member,consent);
    if(!credential)return {};
    Digest key=Access::key(*credential);
    return Invitation{credential->binding().player(),Access::secret(std::move(key))};
}
bool revoke(Role role,const Profile& profile,personal::Guid campaign,personal::Guid member,bool consent)noexcept{
#ifdef _WIN32
    try{
        if(!consent||!role_ok(role))return false;
        const auto binding=personal::bind_guest(profile,campaign,member);if(!binding||!binding_ok(*binding))return false;
        const auto target=target_name(role,*binding);VaultWriter lock(target);if(!lock)return false;
        const auto verified=load(role,profile,campaign,member,true);if(!verified)return false;
        return CredDeleteW(target.c_str(),CRED_TYPE_GENERIC,0)!=FALSE;
    }catch(...){return false;}
#else
    (void)role;(void)profile;(void)campaign;(void)member;(void)consent;return false;
#endif
}
CredentialPtr enroll_guest(const Profile& profile,personal::Guid campaign,personal::Guid member,const Secret& invite,bool consent)noexcept{
    try{
        if(!consent||!nonzero(Access::key(invite)))return {};
        auto binding=personal::bind_guest(profile,campaign,member);if(!binding||!binding_ok(*binding))return {};
        // This is an ephemeral credential until the exact host confirmation.
        Digest key=Access::key(invite);auto secret=Access::secret(std::move(key));
        return Access::credential(std::move(*binding),Role::guest,false,std::move(secret));
    }catch(...){return {};}
}
CredentialPtr import_invitation(const Profile& profile,personal::Guid campaign,std::string_view code,bool consent)noexcept{
    if(!consent||code.size()!=96)return {};
    const auto member=parse_guid(code.substr(0,32));if(!member)return {};
    Digest bytes{};
    for(std::size_t i=0;i<bytes.size();++i){
        const int hi=hex(code[32+i*2]),lo=hex(code[33+i*2]);if(hi<0||lo<0){wipe(bytes.data(),bytes.size());return {};}
        bytes[i]=static_cast<std::uint8_t>((hi<<4)|lo);
    }
    const auto key=Access::secret(std::move(bytes));return enroll_guest(profile,campaign,*member,key,consent);
}
std::optional<Digest> fresh_challenge()noexcept{Digest out{};return random(out)?std::optional<Digest>(out):std::nullopt;}
bool valid(const Scope& scope)noexcept{
    return codec::offer_ok(scope.offer)&&scope.offer.basis==bootstrap::Basis::checkpoint_bound&&nonzero(scope.content);
}
bool same(const Scope& a,const Scope& b)noexcept{
    return valid(a)&&valid(b)&&bootstrap::same(a.offer,b.offer)&&constant_equal(a.content,b.content);
}
namespace wire {
bool prefix(const std::uint8_t* d,std::size_t n)noexcept{return d&&n==frame_bytes&&d[0]=='O'&&d[1]=='M'&&d[2]==1;}
Bytes encode(const Frame& f){
    if(!codec::token_ok(f.token)||f.member==personal::Guid{}||!nonzero(f.guest_nonce)||
       (f.op==Op::hello?(nonzero(f.host_nonce)||nonzero(f.tag)):
        (f.op!=Op::challenge&&f.op!=Op::response&&f.op!=Op::finish)||!nonzero(f.host_nonce)||!nonzero(f.tag)))return {};
    Bytes out{'O','M',1,static_cast<std::uint8_t>(f.op)};codec::put_token(out,f.token);guid(out,f.member);
    digest(out,f.guest_nonce);digest(out,f.host_nonce);digest(out,f.tag);return out;
}
std::optional<Frame> decode(const std::uint8_t* d,std::size_t n)noexcept{
    try{
        if(!prefix(d,n))return {};
        codec::Reader in{d+4,n-4};Frame f;f.op=static_cast<Op>(d[3]);f.token=in.token();f.member={in.get(8),in.get(8)};
        f.guest_nonce=read_digest(in);f.host_nonce=read_digest(in);f.tag=read_digest(in);
        const auto encoded=encode(f);return !in.n&&encoded.size()==n&&std::equal(encoded.begin(),encoded.end(),d)?std::optional<Frame>(f):std::nullopt;
    }catch(...){return {};}
}
}
namespace pairing {
namespace {
template<class A> bool present(const A& a)noexcept{return std::any_of(a.begin(),a.end(),[](auto n){return n!=0;});}
template<class A> void append(Bytes& b,const A& a){b.insert(b.end(),a.begin(),a.end());}
template<class A> void take(codec::Reader& r,A& a){std::copy_n(r.d,a.size(),a.begin());r.d+=a.size();r.n-=a.size();}
bool shape(const Frame& f)noexcept{
    if(!codec::token_ok(f.token)||!present(f.guest_nonce)||!present(f.guest_key))return false;
    const bool host=present(f.host_nonce)&&present(f.host_key);
    const bool no_member=f.member==personal::Guid{},no_proof=!present(f.proof),no_secret=!present(f.encrypted)&&!present(f.tag);
    switch(f.op){
        case Op::request:return !present(f.host_nonce)&&!present(f.host_key)&&no_member&&no_proof&&no_secret;
        case Op::challenge:return host&&no_member&&no_proof&&no_secret;
        case Op::ready:return host&&no_member&&!no_proof&&no_secret;
        case Op::approve:return host&&!no_member&&no_proof&&present(f.encrypted)&&present(f.tag);
    }
    return false;
}
bool same_pair(const Frame& a,const Frame& b)noexcept{
    return a.token==b.token&&a.guest_nonce==b.guest_nonce&&a.host_nonce==b.host_nonce&&a.guest_key==b.guest_key&&a.host_key==b.host_key;
}
Bytes pair_transcript(const Scope& scope,const Digest& image,const Frame& f,std::string_view purpose){
    if(!valid(scope)||!nonzero(image)||!(scope.offer.token==f.token))return {};
    const auto offer=bootstrap::wire::pack(bootstrap::wire::Frame{scope.offer});if(offer.empty())return {};
    Bytes out;domain(out,"explicit-ip-pair-v1");domain(out,purpose);
    codec::put(out,offer.size(),4);append(out,offer);append(out,scope.content);append(out,image);
    append(out,f.guest_nonce);append(out,f.host_nonce);append(out,f.guest_key);append(out,f.host_key);
    guid(out,f.member);return out;
}
#if defined(_WIN32)
struct Ecdh {
    BCRYPT_ALG_HANDLE alg{};BCRYPT_KEY_HANDLE key{};
    ~Ecdh(){if(key)BCryptDestroyKey(key);if(alg)BCryptCloseAlgorithmProvider(alg,0);}
    bool generate(PublicKey& out)noexcept{
        if(key||BCryptOpenAlgorithmProvider(&alg,BCRYPT_ECDH_P256_ALGORITHM,nullptr,0)<0||
           BCryptGenerateKeyPair(alg,&key,256,0)<0||BCryptFinalizeKeyPair(key,0)<0)return false;
        std::array<std::uint8_t,sizeof(BCRYPT_ECCKEY_BLOB)+64> blob{};ULONG n{};
        if(BCryptExportKey(key,nullptr,BCRYPT_ECCPUBLIC_BLOB,blob.data(),static_cast<ULONG>(blob.size()),&n,0)<0||n!=blob.size())return false;
        BCRYPT_ECCKEY_BLOB header{};std::memcpy(&header,blob.data(),sizeof(header));
        if(header.dwMagic!=BCRYPT_ECDH_PUBLIC_P256_MAGIC||header.cbKey!=32)return false;
        std::copy(blob.begin()+sizeof(header),blob.end(),out.begin());return present(out);
    }
    bool derive(const PublicKey& other,Digest& result)noexcept{
        if(!alg||!key||!present(other))return false;
        std::array<std::uint8_t,sizeof(BCRYPT_ECCKEY_BLOB)+64> blob{};
        const BCRYPT_ECCKEY_BLOB header{BCRYPT_ECDH_PUBLIC_P256_MAGIC,32};
        std::memcpy(blob.data(),&header,sizeof(header));std::copy(other.begin(),other.end(),blob.begin()+sizeof(header));
        BCRYPT_KEY_HANDLE peer{};
        if(BCryptImportKeyPair(alg,nullptr,BCRYPT_ECCPUBLIC_BLOB,&peer,blob.data(),static_cast<ULONG>(blob.size()),0)<0)return false;
        struct Peer{BCRYPT_KEY_HANDLE k;~Peer(){BCryptDestroyKey(k);}} pk{peer};
        BCRYPT_SECRET_HANDLE shared{};
        if(BCryptSecretAgreement(key,peer,&shared,0)<0)return false;
        struct Shared{BCRYPT_SECRET_HANDLE h;~Shared(){BCryptDestroySecret(h);}} ss{shared};
        BCryptBuffer param{sizeof(BCRYPT_SHA256_ALGORITHM),KDF_HASH_ALGORITHM,const_cast<wchar_t*>(BCRYPT_SHA256_ALGORITHM)};
        BCryptBufferDesc params{BCRYPTBUFFER_VERSION,1,&param};ULONG got{};
        return BCryptDeriveKey(shared,BCRYPT_KDF_HASH,&params,result.data(),static_cast<ULONG>(result.size()),&got,0)>=0&&got==result.size()&&nonzero(result);
    }
};
bool aead(bool seal,const Digest& key,const Bytes& aad,Digest& input,Digest& output,AeadTag& tag,const Digest& iv)noexcept{
    try{
        if(!nonzero(key)||aad.empty()||!nonzero(iv))return false;
        BCRYPT_ALG_HANDLE alg{};
        if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_AES_ALGORITHM,nullptr,0)<0)return false;
        struct Alg{BCRYPT_ALG_HANDLE h;~Alg(){BCryptCloseAlgorithmProvider(h,0);}} close{alg};
        if(BCryptSetProperty(alg,BCRYPT_CHAINING_MODE,reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(BCRYPT_CHAIN_MODE_GCM)),sizeof(BCRYPT_CHAIN_MODE_GCM),0)<0)return false;
        ULONG object_size{},read{};
        if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&object_size),sizeof(object_size),&read,0)<0||
           read!=sizeof(object_size)||!object_size||object_size>65536)return false;
        Wiped object;object.value.resize(object_size);BCRYPT_KEY_HANDLE cipher{};
        if(BCryptGenerateSymmetricKey(alg,&cipher,object.value.data(),object_size,const_cast<PUCHAR>(key.data()),static_cast<ULONG>(key.size()),0)<0)return false;
        struct Key{BCRYPT_KEY_HANDLE h;~Key(){BCryptDestroyKey(h);}} finish{cipher};
        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;BCRYPT_INIT_AUTH_MODE_INFO(info);
        // One encryption per fresh transcript/key. Its fixed, domain-
        // separated 96-bit nonce never travels as a caller-chosen IV.
        std::array<std::uint8_t,12> nonce{};std::copy_n(iv.begin(),nonce.size(),nonce.begin());
        info.pbNonce=nonce.data();info.cbNonce=static_cast<ULONG>(nonce.size());
        info.pbAuthData=const_cast<PUCHAR>(aad.data());info.cbAuthData=static_cast<ULONG>(aad.size());
        info.pbTag=tag.data();info.cbTag=static_cast<ULONG>(tag.size());
        ULONG done{};
        const auto rc=seal?BCryptEncrypt(cipher,input.data(),static_cast<ULONG>(input.size()),&info,nullptr,0,output.data(),static_cast<ULONG>(output.size()),&done,0):
            BCryptDecrypt(cipher,input.data(),static_cast<ULONG>(input.size()),&info,nullptr,0,output.data(),static_cast<ULONG>(output.size()),&done,0);
        if(rc<0||done!=output.size()){wipe(output.data(),output.size());return false;}
        return true;
    }catch(...){return false;}
}
#else
struct Ecdh{bool generate(PublicKey&)noexcept{return false;}bool derive(const PublicKey&,Digest&)noexcept{return false;}};
bool aead(bool,const Digest&,const Bytes&,Digest&,Digest&,AeadTag&,const Digest&)noexcept{return false;}
#endif
}
namespace wire {
bool prefix(const std::uint8_t* d,std::size_t n)noexcept{return d&&n==frame_bytes&&d[0]=='O'&&d[1]=='E'&&d[2]==2;}
Bytes encode(const Frame& f){
    if(!shape(f))return {};
    Bytes out{'O','E',2,std::uint8_t(f.op)};codec::put_token(out,f.token);append(out,f.guest_nonce);append(out,f.host_nonce);
    append(out,f.guest_key);append(out,f.host_key);guid(out,f.member);append(out,f.proof);append(out,f.encrypted);append(out,f.tag);return out;
}
std::optional<Frame> decode(const std::uint8_t* d,std::size_t n)noexcept{
    try{
        if(!prefix(d,n))return {};
        codec::Reader r{d+4,n-4};Frame f;f.op=Op(d[3]);f.token=r.token();
        take(r,f.guest_nonce);take(r,f.host_nonce);take(r,f.guest_key);take(r,f.host_key);
        f.member={r.get(8),r.get(8)};take(r,f.proof);take(r,f.encrypted);take(r,f.tag);
        return !r.n&&shape(f)?std::optional<Frame>(f):std::nullopt;
    }catch(...){return {};}
}
}
struct Exchange::State {
    Role role;Scope scope;Digest image;lifetime::Mark link;std::thread::id thread=std::this_thread::get_id();
    std::uint64_t started{};unsigned stage=1;Frame held;Ecdh ecdh;Secret key;
    State(Role r,Scope s,Digest i,lifetime::Mark l,std::uint64_t now):role(r),scope(std::move(s)),image(i),link(std::move(l)),started(now){}
    bool live(std::uint64_t now)const noexcept{return stage&&thread==std::this_thread::get_id()&&link.alive()&&now>=started&&now-started<window_ms&&valid(scope)&&nonzero(image);}
    bool derive(){
        WipedDigest shared,derived;
        const auto& pub=role==Role::host?held.guest_key:held.host_key;
        const auto transcript=pair_transcript(scope,image,held,"key");
        if(!ecdh.derive(pub,shared.value)||!hmac_into(shared.value,transcript,derived.value))return false;
        key=Access::secret(std::move(derived.value));return true;
    }
    std::optional<Digest> proof(const Frame& f,std::string_view purpose)const{
        return hmac(Access::key(key),pair_transcript(scope,image,f,purpose));
    }
    bool crypt(Frame& f,Digest& plain,bool seal){
        const auto aad=pair_transcript(scope,image,f,"credential-aead");
        WipedDigest cipher_key,iv;const auto& shared=Access::key(key);
        const bool ok=hmac_into(shared,pair_transcript(scope,image,f,"credential-key"),cipher_key.value)&&
            hmac_into(shared,pair_transcript(scope,image,f,"credential-iv"),iv.value)&&
            (seal?aead(true,cipher_key.value,aad,plain,f.encrypted,f.tag,iv.value):aead(false,cipher_key.value,aad,f.encrypted,plain,f.tag,iv.value));
        return ok;
    }
};
Exchange::Exchange(Role role,Scope scope,Digest image,lifetime::Mark link,std::uint64_t now):
    state_(std::make_unique<State>(role,std::move(scope),image,std::move(link),now)){}
Exchange::~Exchange()=default;
bool Exchange::live(std::uint64_t now)const noexcept{return state_&&state_->live(now);}
std::optional<Frame> Exchange::request(std::uint64_t now)noexcept{
    try{auto& s=*state_;if(!live(now)||s.role!=Role::guest||s.stage!=1)return {};
        s.stage=0;s.held.op=Op::request;s.held.token=s.scope.offer.token;
        if(!random(s.held.guest_nonce)||!s.ecdh.generate(s.held.guest_key))return {};
        s.stage=2;return s.held;
    }catch(...){return {};}
}
std::optional<Frame> Exchange::challenge(const Frame& f,std::uint64_t now)noexcept{
    try{auto& s=*state_;if(!live(now)||s.role!=Role::host||s.stage!=1||f.op!=Op::request||!shape(f)||!(f.token==s.scope.offer.token))return {};
        s.stage=0;s.held=f;s.held.op=Op::challenge;
        if(!random(s.held.host_nonce)||!s.ecdh.generate(s.held.host_key)||!s.derive())return {};
        s.stage=2;return s.held;
    }catch(...){return {};}
}
std::optional<Frame> Exchange::ready(const Frame& f,std::uint64_t now)noexcept{
    try{auto& s=*state_;if(!live(now)||s.role!=Role::guest||s.stage!=2||f.op!=Op::challenge||!shape(f)||
        !(f.token==s.held.token)||f.guest_nonce!=s.held.guest_nonce||f.guest_key!=s.held.guest_key)return {};
        s.stage=0;s.held=f;if(!s.derive())return {};
        Frame reply=f;reply.op=Op::ready;const auto proof=s.proof(reply,"guest-ready");if(!proof)return {};
        reply.proof=*proof;s.stage=3;return reply;
    }catch(...){return {};}
}
bool Exchange::accept_ready(const Frame& f,std::uint64_t now)noexcept{
    try{auto& s=*state_;if(!live(now)||s.role!=Role::host||s.stage!=2||f.op!=Op::ready||!shape(f)||!same_pair(f,s.held))return false;
        s.stage=0;const auto proof=s.proof(f,"guest-ready");
        if(!proof||!constant_equal(*proof,f.proof))return false;
        s.stage=3;return true;
    }catch(...){return false;}
}
std::string Exchange::comparison(std::uint64_t now)const{
    if(!live(now)||state_->stage!=3)return {};
    const auto proof=state_->proof(state_->held,"compare");if(!proof)return {};
    std::string out;out.reserve(16);constexpr char digits[]="0123456789ABCDEF";
    for(unsigned n=0;n<8;++n){out.push_back(digits[(*proof)[n]>>4]);out.push_back(digits[(*proof)[n]&15]);}
    return out;
}
std::optional<Frame> Exchange::approve(const CredentialPtr& cred,bool consent,std::uint64_t now)noexcept{
    try{auto& s=*state_;if(!consent||!live(now)||s.role!=Role::host||s.stage!=3||!cred||cred->role()!=Role::host||
        !cred->durable()||!credential_current(cred)||!scope_member(s.scope,cred->binding()))return {};
        s.stage=0;Frame reply=s.held;reply.op=Op::approve;reply.member=cred->binding().player();
        WipedDigest plain;plain.value=Access::key(*cred);const bool sealed=s.crypt(reply,plain.value,true);
        s.key=Secret{};
        if(!sealed||!shape(reply))return {};
        return reply;
    }catch(...){return {};}
}
CredentialPtr Exchange::accepted(const Frame& f,std::uint64_t now)noexcept{
    try{auto& s=*state_;if(!live(now)||s.role!=Role::guest||s.stage!=3||f.op!=Op::approve||!shape(f)||!same_pair(f,s.held))return {};
        s.stage=0;auto bound=personal::bind_guest(s.scope.offer.target,s.scope.offer.campaign,f.member);
        if(!bound||!scope_member(s.scope,*bound))return {};
        auto frame=f;WipedDigest plain;
        const bool opened=s.crypt(frame,plain.value,false);auto secret=Access::secret(std::move(plain.value));
        s.key=Secret{};if(!opened||!nonzero(Access::key(secret)))return {};
        return Access::credential(std::move(*bound),Role::guest,false,std::move(secret));
    }catch(...){return {};}
}
}
Grant::Grant(CredentialPtr c,Scope scope,lifetime::Mark link,Secret&& key)
    :credential_(std::move(c)),scope_(std::move(scope)),link_(std::move(link)),key_(std::move(key)),owner_(std::this_thread::get_id()){}
bool Grant::live()const noexcept{
    return owner_==std::this_thread::get_id()&&link_.alive()&&credential_&&scope_member(scope_,credential_->binding())&&nonzero(Access::key(key_));
}
bool Grant::current(const Scope& scope,const lifetime::Mark& link)const noexcept{
    return live()&&same(scope_,scope)&&link_.same(link)&&credential_current(credential_);
}
std::optional<Digest> Grant::sign(Direction direction,std::uint64_t serial,const std::uint8_t* data,std::size_t n)const noexcept{
    try{
        if(!live()||!credential_current(credential_)||direction!=send_direction(credential_->role()))return {};
        const auto bytes=application(direction,serial,data,n);return bytes?hmac(Access::key(key_),*bytes):std::nullopt;
    }catch(...){return {};}
}
bool Grant::verify(Direction direction,std::uint64_t serial,const std::uint8_t* data,std::size_t n,const Digest& tag)const noexcept{
    try{
        if(!live()||!credential_current(credential_)||direction==send_direction(credential_->role())||!nonzero(tag))return false;
        const auto bytes=application(direction,serial,data,n);const auto signed_bytes=bytes?hmac(Access::key(key_),*bytes):std::nullopt;
        return signed_bytes&&constant_equal(*signed_bytes,tag);
    }catch(...){return false;}
}
bool persist_guest(const CredentialPtr& credential,const Grant& grant,bool consent)noexcept{
    try{
        if(!consent||!credential||credential!=grant.credential_||credential->role()!=Role::guest||!grant.live())return false;
#ifdef _WIN32
        const auto& binding=credential->binding();
        VaultWriter roster(target_prefix(Role::guest,binding.campaign())+L"roster");if(!roster)return false;
        const auto enrolled=enumerate_bindings(Role::guest,grant.scope_.offer.target,binding.campaign());
        if(!enrolled||(enrolled->size()>=bootstrap::max_managed_guests&&
           std::find(enrolled->begin(),enrolled->end(),binding.player())==enrolled->end()))return false;
        return write_local(Role::guest,binding,Access::key(*credential));
#else
        return false;
#endif
    }catch(...){return false;}
}
bool guest_persisted_current(const CredentialPtr& credential,const Grant& grant)noexcept{
    if(!credential||credential!=grant.credential_||credential->role()!=Role::guest||!grant.live())return false;
    Digest stored{};
    const bool exact=read_local(Role::guest,credential->binding(),stored)&&constant_equal(stored,Access::key(*credential));
    wipe(stored.data(),stored.size());return exact;
}
Host::Host(CredentialPtr credential,Scope scope,lifetime::Mark link,bool consent,std::uint64_t now)
    :credential_(std::move(credential)),scope_(std::move(scope)),link_(std::move(link)),owner_(std::this_thread::get_id()),started_(now){
    if(consent&&credential_&&credential_->role()==Role::host&&credential_->durable()&&
       scope_member(scope_,credential_->binding())&&link_.alive()&&credential_current(credential_))stage_=1;
}
bool Host::open(std::uint64_t now)const noexcept{
    return owner_==std::this_thread::get_id()&&link_.alive()&&now>=started_&&now-started_<handshake_ms;
}
std::optional<Frame> Host::challenge(const Frame& hello,std::uint64_t now)noexcept{
    try{
        if(stage_!=1||!open(now))return {};
        stage_=0;
        if(!frame_for(scope_,credential_,hello,Op::hello)||!credential_current(credential_))return {};
        held_=hello;held_.op=Op::challenge;if(!random(held_.host_nonce))return {};
        const auto tag=proof(*credential_,"host-proof",scope_,held_);if(!tag)return {};
        held_.tag=*tag;stage_=2;return held_;
    }catch(...){return {};}
}
std::optional<Frame> Host::confirm(const Frame& response,std::uint64_t now)noexcept{
    try{
        if(stage_!=2||!open(now))return {};
        stage_=0; // consume the exact original challenge before any proof, no retries
        if(!frame_for(scope_,credential_,response,Op::response)||!same_exchange(held_,response)||!credential_current(credential_))return {};
        const auto expected=proof(*credential_,"guest-proof",scope_,response);
        if(!expected||!constant_equal(*expected,response.tag))return {};
        auto key=session_key(*credential_,scope_,response);const auto tag=proof(*credential_,"host-confirm",scope_,response);
        if(!key||!tag)return {};
        grant_.reset(new Grant(credential_,scope_,link_,std::move(*key)));
        Frame reply=response;reply.op=Op::finish;reply.tag=*tag;stage_=3;return reply;
    }catch(...){return {};}
}
const Grant* Host::grant(const Scope& scope,const lifetime::Mark& link)const noexcept{
    return stage_==3&&grant_&&grant_->current(scope,link)?grant_.get():nullptr;
}
Guest::Guest(CredentialPtr credential,Scope scope,lifetime::Mark link,bool consent,std::uint64_t now)
    :credential_(std::move(credential)),scope_(std::move(scope)),link_(std::move(link)),owner_(std::this_thread::get_id()),started_(now){
    if(consent&&credential_&&credential_->role()==Role::guest&&scope_member(scope_,credential_->binding())&&
       link_.alive()&&credential_current(credential_))stage_=1;
}
bool Guest::open(std::uint64_t now)const noexcept{
    return owner_==std::this_thread::get_id()&&link_.alive()&&now>=started_&&now-started_<handshake_ms;
}
std::optional<Frame> Guest::hello(std::uint64_t now)noexcept{
    if(stage_!=1||!open(now))return {};
    stage_=0;
    held_={Op::hello,scope_.offer.token,credential_->binding().player()};
    if(!random(held_.guest_nonce))return {};
    stage_=2;return held_;
}
std::optional<Frame> Guest::answer(const Frame& challenge,std::uint64_t now)noexcept{
    try{
        if(stage_!=2||!open(now))return {};
        stage_=0;
        if(!frame_for(scope_,credential_,challenge,Op::challenge)||!constant_equal(held_.guest_nonce,challenge.guest_nonce)||
           !credential_current(credential_))return {};
        const auto expected=proof(*credential_,"host-proof",scope_,challenge);
        if(!expected||!constant_equal(*expected,challenge.tag))return {};
        const auto tag=proof(*credential_,"guest-proof",scope_,challenge);if(!tag)return {};
        held_=challenge;held_.op=Op::response;held_.tag=*tag;stage_=3;return held_;
    }catch(...){return {};}
}
bool Guest::finish(const Frame& reply,std::uint64_t now)noexcept{
    try{
        if(stage_!=3||!open(now))return false;
        stage_=0;
        if(!frame_for(scope_,credential_,reply,Op::finish)||!same_exchange(held_,reply)||!credential_current(credential_))return false;
        const auto expected=proof(*credential_,"host-confirm",scope_,reply);
        if(!expected||!constant_equal(*expected,reply.tag))return false;
        auto key=session_key(*credential_,scope_,reply);if(!key)return false;
        grant_.reset(new Grant(credential_,scope_,link_,std::move(*key)));
        stage_=4;return true;
    }catch(...){return false;}
}
const Grant* Guest::grant(const Scope& scope,const lifetime::Mark& link)const noexcept{
    return stage_==4&&grant_&&grant_->current(scope,link)?grant_.get():nullptr;
}
}
