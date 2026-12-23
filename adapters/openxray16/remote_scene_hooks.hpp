#pragma once
class CObjectList;
class CSE_Abstract;
class CLevel;
class IGameObject;
namespace oxrmp::remote_scene {
// Hooks observe the sole pinned stock registration callers; never modify the
// stock map or select a global player/AI. Idle outside an explicit intent.
void created(CObjectList&,const CSE_Abstract*,IGameObject*) noexcept;
void before(CObjectList&,const CSE_Abstract*,IGameObject*) noexcept;
void after(CObjectList&,IGameObject*) noexcept;
void completed(CObjectList&,const CSE_Abstract*,IGameObject*) noexcept;
void unregistering(CObjectList&,IGameObject*) noexcept;
void cancel_source(const CSE_Abstract*) noexcept;
void level_gone(const CLevel*) noexcept;
}
