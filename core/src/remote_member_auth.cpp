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
    constexpr std::string_view name="OXRMP-REMOTE-MEMBER-OCPR-v1";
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
