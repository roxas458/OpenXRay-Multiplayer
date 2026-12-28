#pragma once
#include "oxrmp/ranked_prefix.hpp"
#include "campaign_view.hpp"
#include <map>
#include <set>
// Only the authoritative host allocates incarnation tokens. Locally generated ID,
// proximity, section, generated name and spawn template are NOT cross-save keys.
namespace oxrmp::host_identity {
using Key=campaign_view::StoryKey;
struct Local { std::uint16_t local; Key key; AgentLife life=AgentLife::alive; };
struct Binding { Key key; std::uint64_t incarnation; std::string name; AgentLife life; };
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
  if(h!=unique_hosts.end()&&h->second&&counts[l.key]==1&&l.life==h->second->life&&!h->second->name.empty())
   out.emplace(l.local,Binding{l.key,h->second->id,h->second->name,h->second->life});
 }return out;
}
// A stale duplicate must still block a name match. Count the complete active
// catalogue, then require a fresh pose for the exact surviving incarnation.
template<class R> Bindings live_bind(std::uint64_t level,const std::vector<Local>& locals,
 const std::vector<R>& catalogue,const std::vector<R>& fresh,bool include_corpses=false){
 auto out=host_identity::bind(level,locals,catalogue);std::map<std::uint64_t,Key> seen;
 for(const auto& a:fresh) if(a.life==AgentLife::alive&&a.level==level&&a.story!=UINT32_MAX)
  seen.emplace(a.id,Key{a.level,a.story,a.kind,a.section});
 for(auto i=out.begin();i!=out.end();){auto k=seen.find(i->second.incarnation);
  // Dead actors no longer emit live motion: the reliable catalogue remains
  // authoritative until retirement/replacement. This is display-only, and
  // only when the local story actor also died.
  if(include_corpses && i->second.life==AgentLife::dead){++i;continue;}
  if(i->second.life!=AgentLife::alive||k==seen.end()||k->second!=i->second.key)i=out.erase(i);else ++i;}
 return out;
}
// A story ID is a singleton across the authoritative campaign even if a mod
// changed its section or kind on one machine. Never label either duplicate.
template<class R> void unique_stories(Bindings& out,std::uint64_t level,const std::vector<Local>& locals,
 const std::vector<R>& catalogue){
 std::map<std::uint32_t,unsigned> native,host;
 for(const auto& l:locals)if(std::get<0>(l.key)==level)++native[std::get<1>(l.key)];
 for(const auto& h:catalogue)if(h.level==level&&h.story!=UINT32_MAX&&h.life!=AgentLife::retired)++host[h.story];
 for(auto i=out.begin();i!=out.end();){
  const auto story=std::get<1>(i->second.key);
  if(native[story]!=1||host[story]!=1)i=out.erase(i);else ++i;
 }
}
inline const std::string* name(const Bindings& bindings,std::uint16_t local,const Key& actual,AgentLife actual_life=AgentLife::alive){
 auto i=bindings.find(local);return i==bindings.end()||i->second.key!=actual||i->second.life!=actual_life?nullptr:&i->second.name;
}
struct Mark {std::uint64_t id;std::array<float,3> at;float distance;std::string text;AgentKind kind;AgentLife life;std::uint16_t health;};
template<class R> std::vector<Mark> nearby_marks(std::uint64_t level,const std::vector<R>& samples,
 const std::array<float,3>& eye,const std::array<float,3>& forward,const std::vector<R>* catalogue=nullptr,
 const std::set<std::uint64_t>& native_targets={}){
 std::vector<Mark> out;
 auto project=[&](const R& a){
  // Already bound to a verified stock hover label: not a candidate for
  // one of the six bounded occlusion checks, even in a crowded camp.
  if(native_targets.count(a.id))return;
  std::array<float,3> at{};for(unsigned i=0;i<3;++i)at[i]=float(a.position[i])*.01f;
  at[1]+=a.life==AgentLife::dead?.35f:(a.kind==AgentKind::stalker?1.8f:.9f);
  float d2=0,df=0;for(unsigned i=0;i<3;++i){const float d=at[i]-eye[i];d2+=d*d;df+=d*forward[i];}
  if(!(d2>.25f&&d2<=35.f*35.f&&df>0&&df*df>=.80f*d2))return;
  out.push_back({a.id,at,std::sqrt(d2),a.name,a.kind,a.life,a.health});
 };
 // In Shared Campaign, reliable lifecycle wins over a stale motion sample.
 // Never place a corpse marker from the guest's simulated position or ID.
 std::array<std::uint64_t,max_campaign_agents> live{};
 if(catalogue)for(const auto& a:*catalogue){
  if(!a.id||a.level!=level)continue;
  if(a.life==AgentLife::dead)project(a);
  else if(a.life==AgentLife::alive)live[campaign_agent_slot(a.id)]=a.id;
 }
 for(const auto& a:samples){
  if(!a.id||a.level!=level||a.life!=AgentLife::alive)continue;
  if(catalogue&&live[campaign_agent_slot(a.id)]!=a.id)continue;
  project(a);
 }
 ranked_prefix(out,6,[](const Mark& a,const Mark& b){return std::tie(a.distance,a.id)<std::tie(b.distance,b.id);});
 return out;
}
}
