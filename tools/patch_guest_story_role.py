"""Optional matched native guest story exclusion; default stock is untouched.

No caller installs this role until actual native registered guest admission.
Guard the transfer event/base script, direct actor methods and singleton Lua
operations before any host mutation; never substitute Actor()/db.actor.
"""
def edits(engine, prior):
    root=engine/'src/xrGame'; result={}
    def change(path, old, new):
        p=root/path;data=result.get(p,prior.get(p,p.read_bytes()));nl=b'\r\n' if b'\r\n' in data else b'\n'
        find=old.encode().replace(b'\n',nl);repl=new.encode().replace(b'\n',nl)
        if data.count(find)!=1:raise SystemExit('Unexpected optional guest story boundary: '+path+' '+repr(find[:70]))
        result[p]=data.replace(find,repl,1)
    def guard(path, signature, receiver, ret):
        change(path,signature+'\n{',signature+'\n{\n    if (oxrmp::guest_story::native::blocked_'+receiver+') '+ret+';')
    actor='actor_communication.cpp';base='inventory_owner_info.cpp';script='script_game_object_inventory_owner.cpp';bindings='script_game_object_script3.cpp';phrase='PhraseScript.cpp';actor_input='ActorInput.cpp'
    change(actor,'#include "ai/trader/ai_trader.h"','#include "ai/trader/ai_trader.h"\n#include "guest_story_native.inc"')
    change(actor,'#include "guest_story_native.inc"','#include "guest_story_native.inc"\n#include "live_inventory_native.inc"\n#include "native_ruck_transfer_runtime.inc"\n#include "personal_currency_native.inc"')
    # Native Use would otherwise execute generic scripted object->use(this)
    # before the later RunTalkDialog fence. Interactive guest actions need the
    # typed authority path, not unreviewed local stock callbacks.
    change(actor_input,'#include "runtime_api.hpp"','#include "runtime_api.hpp"\n#include "guest_story_native.hpp"')
    guard(actor_input,'void CActor::ActorUse()','object(this)','return')
    change(base,'#include "game_object_space.h"','#include "game_object_space.h"\n#include "guest_story_native.hpp"')
    change(script,'#include "xrServerEntities/inventory_space.h"','#include "xrServerEntities/inventory_space.h"\n#include "guest_story_native.hpp"\n#include <stdexcept>')
    change(phrase,'#include "PhraseScript.h"','#include "PhraseScript.h"\n#include "guest_story_native.hpp"')
    guard(base,'void CInventoryOwner::TransferInfo(shared_str info_id, bool add_info) const','owner(this)','return')
    guard(base,'bool CInventoryOwner::OnReceiveInfo(shared_str info_id) const','owner(this)','return false')
    guard(base,'void CInventoryOwner::OnDisableInfo(shared_str info_id) const','owner(this)','return')
    guard(actor,'bool CActor::OnReceiveInfo(shared_str info_id) const','object(this)','return false')
    guard(actor,'void CActor::OnDisableInfo(shared_str info_id) const','object(this)','return')
    guard(actor,'void CActor::AddGameTask(const CInfoPortion* info_portion) const','object(this)','return')
    # This route could run NPC offer/start scripts before any stock quest API.
    for name,args in (('RunTalkDialog','CInventoryOwner* talk_partner, bool disable_break'),('StartTalk','CInventoryOwner* talk_partner')):
        sign='void CActor::'+name+'('+args+')'
        change(actor,sign+'\n{',sign+'\n{\n    if (oxrmp::guest_story::native::blocked_object(this) || oxrmp::guest_story::native::blocked_owner(talk_partner)) return;')
    # The stock script wrappers otherwise report success after a void transfer.
    for name in ('GiveInfoPortion','DisableInfoPortion'):
        guard(script,'bool CScriptGameObject::'+name+'(LPCSTR info_id)','object(&object())','return false')
    # Refusal is not "missing info" (dont_has_info must not become true).
    for name in ('HasInfo','DontHasInfo'):
        guard(script,'bool CScriptGameObject::'+name+'(LPCSTR info_id)','object(&object())','return false')
    guard(script,'xrTime CScriptGameObject::GetInfoTime(LPCSTR info_id)','object(&object())','return xrTime(0)')
    guard(script,'void CScriptGameObject::ClearGameNews() const','object(&object())','return')
    # Story-only task registry ignores CScriptGameObject receiver. No borrowed
    # CGameTask pointer may escape to a proven guest or participant context.
    for sign,ret in (
        ('ETaskState CScriptGameObject::GetGameTaskState(LPCSTR task_id, TASK_OBJECTIVE_ID objective_id)','return eTaskStateDummy'),
        ('void CScriptGameObject::SetGameTaskState(ETaskState state, LPCSTR task_id, TASK_OBJECTIVE_ID objective_id)','return'),
        ('CGameTask* CScriptGameObject::GetTask(LPCSTR id, bool only_inprocess)','return nullptr'),
        ('void CScriptGameObject::SetActiveTask(CGameTask* t)','return'),
        ('bool CScriptGameObject::IsActiveTask(CGameTask* t)','return false')):
        guard(script,sign,'object(&object())',ret)
    # C++ direct guard does not guess/delete ownership; both Lua overloads
    # must refuse before adopt<2> releases an actual Lua-owned task.
    guard(script,'void CScriptGameObject::GiveTaskToActor(CGameTask* t, u32 dt, bool bCheckExisting, u32 t_timer)','object(&object())','throw std::runtime_error("stock quest ownership requires canonical story context")')
    change(bindings,'#include "ui/UITalkWnd.h"','''#include "ui/UITalkWnd.h"
#include "guest_story_native.hpp"
#include "guest_story_adopt.hpp"
namespace {
struct OXRMP_StoryAdoptGuard {
    static bool active(){return oxrmp::guest_story::native::active();}
    static bool denied(const CScriptGameObject* self){return oxrmp::guest_story::native::blocked_object(&self->object());}
};
using OXRMP_StoryAdopt=oxrmp::guest_story::GuardedAdopt2<CScriptGameObject,OXRMP_StoryAdoptGuard>;
}''')
    change(bindings,'.def("give_task", &CScriptGameObject::GiveTaskToActor, adopt<2>())','.def("give_task", &CScriptGameObject::GiveTaskToActor, OXRMP_StoryAdopt())')
    change(bindings,'            self->GiveTaskToActor(t, dt, bCheckExisting, 0);\n        }, adopt<2>())','            self->GiveTaskToActor(t, dt, bCheckExisting, 0);\n        }, OXRMP_StoryAdopt())')
    # Refuse documented stock phrase branches before global Actor() info or
    # arbitrary Lua execution, even when the guest is the second speaker.
    guard(phrase,'bool CDialogScriptHelper::CheckInfo(const CInventoryOwner* pOwner) const','owner(pOwner)','return false')
    guard(phrase,'void CDialogScriptHelper::TransferInfo(const CInventoryOwner* pOwner) const','owner(pOwner)','return')
    guard(phrase,'bool CDialogScriptHelper::Precondition(const CGameObject* pSpeakerGO, LPCSTR dialog_id, LPCSTR phrase_id) const','object(pSpeakerGO)','return false')
    guard(phrase,'void CDialogScriptHelper::Action(const CGameObject* pSpeakerGO, LPCSTR dialog_id, LPCSTR phrase_id) const','object(pSpeakerGO)','return')
    for signature,ret in (
        ('pcstr CDialogScriptHelper::GetScriptText(cpcstr str_to_translate, const CGameObject* pSpeakerGO1,\n    const CGameObject* pSpeakerGO2, cpcstr dialog_id, cpcstr phrase_id) const','return str_to_translate'),
        ('bool CDialogScriptHelper::Precondition(const CGameObject* pSpeakerGO1, const CGameObject* pSpeakerGO2, LPCSTR dialog_id,\n    LPCSTR phrase_id, LPCSTR next_phrase_id) const','return false'),
        ('void CDialogScriptHelper::Action(\n    const CGameObject* pSpeakerGO1, const CGameObject* pSpeakerGO2, LPCSTR dialog_id, LPCSTR phrase_id) const','return')):
        change(phrase,signature+'\n{',signature+'\n{\n    if (oxrmp::guest_story::native::blocked_object(pSpeakerGO1) || oxrmp::guest_story::native::blocked_object(pSpeakerGO2)) '+ret+';')
    return result
