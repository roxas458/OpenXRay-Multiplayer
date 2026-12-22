#pragma once
#include <cstdint>
#include <string>
#include <string_view>
namespace oxrmp {
// Display only. The session-assigned numeric slot is always the authority.
struct PartyIdentity {std::string nickname;std::uint64_t faction=0;};
inline bool operator==(const PartyIdentity& a,const PartyIdentity& b){return a.nickname==b.nickname&&a.faction==b.faction;}
inline bool valid_nickname(std::string_view s){
 if(s.empty())return true;
 if(s.size()>48||s.front()==' '||s.back()==' ')return false;
 if(s.size()>1&&(s[0]=='P'||s[0]=='p')&&s.find_first_not_of("0123456789",1)==std::string_view::npos)return false;
 unsigned count=0;bool space=false;
 for(std::size_t i=0;i<s.size();){
  const unsigned c=static_cast<unsigned char>(s[i++]);if(++count>24)return false;
  if(c==' '){if(space)return false;space=true;continue;}space=false;
  if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_')continue;
  if((c!=0xd0&&c!=0xd1)||i==s.size())return false;
  const unsigned next=static_cast<unsigned char>(s[i++]);
  if(!((c==0xd0&&(next==0x81||(next>=0x90&&next<=0xbf)))||
       (c==0xd1&&((next>=0x80&&next<=0x8f)||next==0x91))))return false;
 }
 return true;
}
inline bool valid_party_identity(const PartyIdentity& p){return valid_nickname(p.nickname);}
struct LinkStats {bool available=false;std::uint32_t rtt_ms=0,jitter_ms=0;};
}
