#pragma once
#include "host_identity.hpp"
#include "dialogue_hud.hpp"
#include "GameObject.h"
#include "Actor.h"
#include "Level.h"
#include "InventoryOwner.h"
#include "entity_alive.h"
#include <chrono>
#include <set>
namespace oxrmp::host_field {
using Clock=std::chrono::steady_clock;
struct Frame {host_identity::Bindings aliases;std::vector<host_identity::Mark> marks;Clock::time_point stamp;bool russian=false,shared=false;std::uint64_t level=0;};
inline SnapshotSlot<Frame>& box(){static SnapshotSlot<Frame> s;return s;}
inline void clear(){box().store({});}
inline void forget(std::uint16_t local){auto f=box().load();if(f&&f->aliases.count(local))clear();}
inline std::string capture_name(CGameObject& obj,bool russian){
 // Same source and localization as the stock HUD, not the debug object name.
 auto* owner=smart_cast<CInventoryOwner*>(&obj);if(!owner||!owner->Name()||!*owner->Name())return {};
 auto tr=StringTable().translate(owner->Name());return dialogue_view::label(tr.c_str(),russian,64);
}
inline bool current(const Frame& f){return Clock::now()-f.stamp < std::chrono::milliseconds(400);}
inline bool name(CGameObject* obj,CGameFont* font,std::string& out){
 auto f=box().load();if(!f||!current(*f)||!font||!obj||obj->getDestroy()||!obj->getReady()||!obj->cast_stalker()||obj->story_id()==UINT32_MAX)return false;
 const auto* sect=obj->cNameSect().c_str();if(!sect)return false;
 host_identity::Key actual{f->level,obj->story_id(),AgentKind::stalker,section_id(sect)};
 const auto* living=obj->cast_entity_alive();if(!living)return false;
 const auto* label=host_identity::name(f->aliases,obj->ID(),actual,living->g_Alive()?AgentLife::alive:AgentLife::dead);if(!label)return false;
 out=dialogue_view::for_font(*label,font->IsMultibyte(),f->russian);return !out.empty();
}
inline void publish(const std::vector<host_identity::Local>& locals,const std::vector<AgentState>& catalogue,const std::vector<AgentState>& samples,std::uint64_t level,bool russian,CActor& actor,bool markers,bool shared,bool verified){
 auto f=std::make_shared<Frame>();f->russian=russian;f->shared=shared;f->level=level;f->stamp=Clock::now();if(!shared||verified)f->aliases=host_identity::live_bind(level,locals,catalogue,samples,shared);
 std::set<std::uint64_t> native_targets;
 if(shared&&verified){
  host_identity::unique_stories(f->aliases,level,locals,catalogue);
  for(const auto& row:f->aliases)native_targets.insert(row.second.incarnation);
 }
 if(markers){
  const auto eye=Device.vCameraPosition;const auto forward=Device.vCameraDirection;
  for(const auto& m:host_identity::nearby_marks(level,samples,{eye.x,eye.y,eye.z},{forward.x,forward.y,forward.z},shared?&catalogue:nullptr)){
   if(f->marks.size()>=2)break;
   // A verified, uniquely matched stock target already supplies its own
   // native hover label. Do not draw the same identity again at its host pose.
   if(native_targets.count(m.id))continue;
   Fvector target;target.set(m.at[0],m.at[1],m.at[2]);
   if(!Level().ObjectSpace.GetBoundingVolume().contains(target))continue;
   Fvector ray;ray.sub(target,eye);const float length=ray.magnitude();if(!(length>.5f))continue;ray.mul(1.f/length);
   if(!Level().ObjectSpace.RayTest(eye,ray,length-.15f,collide::rqtStatic,nullptr,&actor))f->marks.push_back(m);
  }
 }
 box().store(std::move(f));
}
inline void draw(){
 auto f=box().load();if(!f||!current(*f)||f->marks.empty()||Device.Paused())return;
 auto* font=UI().Font().pFontLetterica16Russian;if(!font||!Device.dwWidth||!Device.dwHeight)return;
 const auto old=font->GetColor();font->SetColor(0xffa4d5c9);float last_x=-1e6f,last_y=-1e6f;
 for(const auto& m:f->marks){
  Fvector pt;pt.set(m.at[0],m.at[1],m.at[2]);Fvector4 ndc;Device.mFullTransform.transform(ndc,pt);
  if(!(ndc.w>.05f&&ndc.z>=0&&ndc.z<=1&&std::abs(ndc.x)<.80f&&std::abs(ndc.y)<.80f))continue;
  const auto x=(1+ndc.x)*float(Device.dwWidth)*.5f,y=(1-ndc.y)*float(Device.dwHeight)*.5f;
  if(std::abs(x-last_x)<float(Device.dwWidth)*.30f&&std::abs(y-last_y)<font->CurrentHeight_()*1.5f)continue;
  std::string label=m.text.empty()?(m.kind==AgentKind::mutant?(f->russian?"\xd0\x9c\xd1\x83\xd1\x82\xd0\xb0\xd0\xbd\xd1\x82":"Mutant"):"NPC"):m.text;
  const char* prefix=f->russian?"\xd0\xa5\xd0\xbe\xd1\x81\xd1\x82":"Host";
  std::string detail;
  if(f->shared){
   if(m.life==AgentLife::dead)detail=f->russian?" | \xd0\xbc\xd1\x91\xd1\x80\xd1\x82\xd0\xb2":" | dead";
   else detail=" | "+std::to_string(std::max(1,(m.health+5)/10))+"%";
  }
  auto row=dialogue_view::for_font(std::string("[")+prefix+"] "+label+" #"+std::to_string(m.id)+detail+" | "+std::to_string(std::lround(m.distance))+" m",font->IsMultibyte(),f->russian);
  font->Out(x,y,"%s",row.c_str());last_x=x;last_y=y;
 }
 font->SetColor(old);
}
}
