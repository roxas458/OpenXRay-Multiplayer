#pragma once
#include "campaign_view.hpp"
#include <map>
// Only the authoritative host allocates incarnation tokens. Locally generated ID,
// proximity, section, generated name and spawn template are NOT cross-save keys.
namespace oxrmp::host_identity {
using Key=campaign_view::StoryKey;
struct Local { std::uint16_t local; Key key; };
struct Binding { Key key; std::uint64_t incarnation; std::string name; };
using Bindings=std::map<std::uint16_t,Binding>;
template<class R> Bindings bind(std::uint64_t level,const std::vector<Local>& locals,const std::vector<R>& hosts){
 std::map<Key,const R*> unique_hosts;
 for(const auto& a:hosts){
  if(!a.id||a.level!=level||a.story==UINT32_MAX||a.life==AgentLife::retired)continue;
  auto key=Key{a.level,a.story,a.kind,a.section};auto insert=unique_hosts.emplace(key,&a);
  if(!insert.second) insert.first->second=nullptr;
 }
 std::map<Key,unsigned> counts;for(const auto& l:locals)++counts[l.key];
 Bindings out;for(const auto& l:locals){auto h=unique_hosts.find(l.key);
  if(h!=unique_hosts.end()&&h->second&&counts[l.key]==1&&!h->second->name.empty())
   out.emplace(l.local,Binding{l.key,h->second->id,h->second->name});
 }return out;
}
// A stale duplicate must still block a name match. Count the complete active
// catalogue, then require a fresh pose for the exact surviving incarnation.
template<class R> Bindings live_bind(std::uint64_t level,const std::vector<Local>& locals,
 const std::vector<R>& catalogue,const std::vector<R>& fresh){
 auto out=host_identity::bind(level,locals,catalogue);std::map<std::uint64_t,Key> seen;
 for(const auto& a:fresh) if(a.life==AgentLife::alive&&a.level==level&&a.story!=UINT32_MAX)
  seen.emplace(a.id,Key{a.level,a.story,a.kind,a.section});
 for(auto i=out.begin();i!=out.end();){auto k=seen.find(i->second.incarnation);
  if(k==seen.end()||k->second!=i->second.key)i=out.erase(i);else ++i;}
 return out;
}
inline const std::string* name(const Bindings& bindings,std::uint16_t local,const Key& actual){
 auto i=bindings.find(local);return i==bindings.end()||i->second.key!=actual?nullptr:&i->second.name;
}
struct Mark {std::uint64_t id;std::array<float,3> at;float distance;std::string text;AgentKind kind;};
template<class R> std::vector<Mark> nearby_marks(std::uint64_t level,const std::vector<R>& samples,
 const std::array<float,3>& eye,const std::array<float,3>& forward){
 std::vector<Mark> out;
 for(const auto& a:samples){
  if(a.level!=level||a.life!=AgentLife::alive||!a.id)continue;
  std::array<float,3> at{};for(unsigned i=0;i<3;++i)at[i]=float(a.position[i])*.01f;
  at[1]+=a.kind==AgentKind::stalker?1.8f:.9f;
  float d2=0,df=0;for(unsigned i=0;i<3;++i){const float d=at[i]-eye[i];d2+=d*d;df+=d*forward[i];}
  if(!(d2>.25f&&d2<=35.f*35.f&&df>0&&df*df>=.80f*d2))continue;
  out.push_back({a.id,at,std::sqrt(d2),a.name,a.kind});
 }
 std::sort(out.begin(),out.end(),[](const Mark& a,const Mark& b){return std::tie(a.distance,a.id)<std::tie(b.distance,b.id);});
 if(out.size()>6)out.resize(6);
 return out;
}
}
