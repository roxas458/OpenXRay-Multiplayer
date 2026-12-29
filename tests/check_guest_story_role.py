#!/usr/bin/env python3
"""Pinned optional role hooks do not modify stock/default or run admission."""
import argparse,pathlib,subprocess,sys,tempfile,re,posixpath
ROOT=pathlib.Path(__file__).resolve().parents[1]
PIN='e973013044fd9afcfa4eb214a811988d14b71a0d'
sys.path.insert(0,str(ROOT/'tools'))
from patch_dialogue import dialogue_edits
from patch_guest_story_role import edits

def compact(s):return re.sub(r'\s+','',s)
def body(s,name):
    start=s.index('{',s.index(name));depth=1;end=start+1
    while depth:
        depth+=(s[end]=='{')-(s[end]=='}');end+=1
    return compact(s[start+1:end-1])

def main():
    p=argparse.ArgumentParser();p.add_argument('--engine',type=pathlib.Path,required=True);a=p.parse_args()
    assert subprocess.check_output(['git','-C',str(a.engine),'rev-parse','HEAD'],text=True).strip()==PIN
    # Source-only isolated pinned patch inputs, never modify actual engine.
    with tempfile.TemporaryDirectory() as d:
        tmp=pathlib.Path(d)
        names=subprocess.check_output(['git','-C',str(a.engine),'ls-tree','-r','--name-only',PIN,'src'],text=True).splitlines()
        # Only exact files used by existing dialogue_edits and new hooks.
        needed=set(re.findall(r"change\('([^']+)'",(ROOT/'tools/patch_dialogue.py').read_text(encoding='utf-8-sig')))|{'PhraseScript.h','Phrase.h','actor_communication.cpp','ActorInput.cpp','inventory_owner_info.cpp','script_game_object_inventory_owner.cpp','script_game_object_script3.cpp','PhraseScript.cpp'}
        for n in needed:
            path=posixpath.normpath('src/xrGame/'+n);assert path in names,path
            file=tmp/path;file.parent.mkdir(parents=True,exist_ok=True);file.write_bytes(subprocess.check_output(['git','-C',str(a.engine),'show',PIN+':'+path]))
        prior=dialogue_edits(tmp);extra=edits(tmp,prior)
        def text(n):return extra[tmp/'src/xrGame'/n].decode('utf-8-sig')
        base=text('inventory_owner_info.cpp');actor=text('actor_communication.cpp');script=text('script_game_object_inventory_owner.cpp');bind=text('script_game_object_script3.cpp');phrase=text('PhraseScript.cpp');use=text('ActorInput.cpp')
        for name in ('TransferInfo','OnReceiveInfo','OnDisableInfo'):
            assert body(base,'CInventoryOwner::'+name+'(').startswith('if(oxrmp::guest_story::native::blocked_owner(this))return')
        for name in ('OnReceiveInfo','OnDisableInfo','AddGameTask','RunTalkDialog','StartTalk'):
            assert body(actor,'CActor::'+name+'(').startswith('if(oxrmp::guest_story::native::blocked_object(this)')
        assert body(use,'CActor::ActorUse()').startswith('if(oxrmp::guest_story::native::blocked_object(this))return;')
        for name in ('GiveInfoPortion','DisableInfoPortion','HasInfo','DontHasInfo','GetInfoTime','ClearGameNews','GetGameTaskState','SetGameTaskState','GetTask','SetActiveTask','IsActiveTask','GiveTaskToActor'):
            assert body(script,'CScriptGameObject::'+name+'(').startswith('if(oxrmp::guest_story::native::blocked_object(&object()))')
        assert bind.count('OXRMP_StoryAdopt())')==2 and '.def("give_task", &CScriptGameObject::GiveTaskToActor, adopt<2>())' not in bind
        assert phrase.count('guest_story::native::blocked_object(')==8 and phrase.count('guest_story::native::blocked_owner(')==2
        for f,b in prior.items():assert b'guest_story_native' not in b # default images are untouched
        native=(ROOT/'adapters/openxray16/guest_story_native.inc').read_text(encoding='utf-8-sig');assert 'Level().Objects.net_Find(s.native_actor)' in native
        assert 'owner->inventory().GetOwner()!=owner' in native and 'game.local_player!=s.native_owner' in native
        assert 'game.local_svdpnid.value()!=s.native_client' in native and 'companion->owner->owner!=companion' in native
        assert 'sim->objects().object(s.native_actor,true)' in native and 'registered(exact)&&admission_current&&admission_current(exact)&&registered(exact)' in native
        managed=native[native.index('std::optional<HostActorView> registered_managed'):native.index('bool registered(const Scope&')]
        assert managed.index('OXRMP_ExactHostParticipant(row)')<managed.index('smart_cast<CActor*>(row)')
        assert 'client->flags.bConnected||client->net_Ready' in managed and 'actor->getReady()||actor->is_spawned()' in managed
        assert 'oxrmp_active_guest_motion_body' in managed and 'proof.admitted(s)' in managed and 'proof.controller(s)' in managed
        assert 'if(s.role==Role::managed_host_participant)return {}; // cannot use the ordinary verifier as a managed claim' in native
        assert 'OXRMP_IsHostParticipantID(s.native_actor)||Level().Objects.net_Find(s.native_actor)' in native
        adopt=(ROOT/'adapters/openxray16/guest_story_adopt.hpp').read_text(encoding='utf-8-sig');assert adopt.index('Guard::denied(actual)')<adopt.index('return Base::to_cpp')
        # No production call from optional patch or adapters outside the implementation.
        for f in (ROOT/'adapters/openxray16').glob('*'):
            if f.is_file() and f.name!='guest_story_native.inc':assert b'guest_story::native::claim(' not in f.read_bytes(),f
    print('GUEST_STORY_ROLE_SOURCE_OK pinned optional role guards before stock scripts/events and adopt; no installer')
if __name__=='__main__':main()
