"""Private source oracle and native renderer-owned ambience; no audio execution."""
from pathlib import Path
src=Path(__file__).resolve().parents[1]
read=lambda s:(src/s).read_text()
assert (src/"adapters/openxray16/cop_ambient_display.hpp").exists()
scene=read("adapters/openxray16/remote_checkpoint_scene_owner.inc")
assert "remote_ambient_.observe(weather,Device.vCameraPosition)" in scene
import re,sys,zipfile
def order(s,*xs):
    cursor=0
    for x in xs:cursor=s.index(x,cursor)+len(x)
root=Path(sys.argv[1]) if len(sys.argv)>1 else src/"engines/openxray16"
stock=(root/"src/xrGame/GamePersistent.cpp").read_text(encoding="utf-8-sig")
order(stock,"void CGamePersistent::WeathersUpdate()","Environment().CurrentEnv.env_ambient","get_snd_channels()",
    "ambient_sound_next_time[idx] == 0","ch.get_rnd_sound_first_time()","Device.dwTimeGlobal > ambient_sound_next_time[idx]",
    "ch.get_rnd_sound()","::Random.randF(PI_MUL_2)","ch.get_rnd_sound_dist()","Device.vCameraPosition","pos.y += 10.f",
    "snd.play_at_pos(nullptr, pos)","snd.get_length_sec() * 1000.0f","ch.get_rnd_sound_time()")
display=read("adapters/openxray16/cop_ambient_display.hpp")
order(display,"static bool stock_sound","stock_effect(name)",'FS.exist(local,"$level$",name,".ogg")','FS.exist(path,"$game_sounds$",name,".ogg")',
    "void observe","DefaultSoundScene!=Level().Sound","scene_!=DefaultSoundScene","time<*previous_","CurrentEnv.env_ambient",
    "std::count(environment.Ambients.begin()","ambient->get_snd_channels()","channels.size()>channel_limit","n>=channels.size()",
    "channel->get_rnd_sound_first_time()","if(time<=row.due)","channel->get_rnd_sound()","!stock_sound(stock)",
    "::Random.randF(PI_MUL_2)","channel->get_rnd_sound_dist()).add(eye)","position.y+=10.f",
    "row.playback.clone(stock,st_Effect,SOUND_TYPE_NO_SOUND)","row.playback.play_at_pos(nullptr,position)",
    "stock.get_length_sec()*1000.f","channel->get_rnd_sound_time()")
assert "stock.play_at_pos" not in display and "stock.stop()" not in display and "::WeathersUpdate" not in display.replace("GamePersistent::WeathersUpdate","")
order(scene,"bool remote_movement_frame","FrameScope ambient_frame","persistent_.remote_acknowledged(exact->grant,exact->body)",
    "environment_render::Frame frame","if(frame.active())","weather.OnFrame();projected=true",
    "remote_ambient_.observe(weather,Device.vCameraPosition)","ambient_frame.observed=true","if(!projected)")
assert scene.count("remote_ambient_.clear();")==2 and "if(!observed)owner.clear();" in display
assert '#include "cop_ambient_display.hpp"' in read("adapters/openxray16/static_surface_native.inc")
assert "ChangeGameTime" not in display and "SetWeather" not in display and "CParticlesObject" not in display
sfx=read("adapters/openxray16/cop_ambient_sfx.hpp")
actual=list(map(lambda s:int(s,16),re.findall(r'UINT64_C\(0x([0-9a-f]{16})\)',sfx)))
assert len(actual)==139 and actual==sorted(set(actual)) and "std::binary_search(allowed.begin(),allowed.end(),h)" in sfx
if len(sys.argv)>2:
    assert len(sys.argv)==4 and sys.argv[2]=="--configs"
    expected=set()
    with zipfile.ZipFile(sys.argv[3]) as z:
        for name in ("configs/environment/sound_channels.ltx","configs/weathers/env_ambient.ltx","configs/weathers/snd_channels.ltx"):
            for line in z.read(name).decode("cp1251").splitlines():
                m=re.match(r"^\s*sounds?\s*=\s*(.*?)\s*(?:;.*)?$",line)
                if m:
                    expected.update(x.strip().replace("\\","/").lower().removesuffix(".ogg") for x in m[1].split(",") if x.strip())
    assert all(x.startswith("ambient/") and re.fullmatch(r"[a-z0-9_/-]+",x) and not re.search("music|radio|song|theme|guitar|voice|stalker|human|talk",x) for x in expected)
    def hash_id(name):
        h=14695981039346656037
        for c in name.encode("ascii"):h=((h^c)*1099511628211)&((1<<64)-1)
        return h
    assert actual==sorted({hash_id(x) for x in expected}) and len(actual)==len(expected)
    print("PRIVATE_COP_AMBIENT_SFX_ORACLE_OK 139 original non-musical environmental effect references; no original media copied")
print("COP_NATIVE_AMBIENT_SFX_SOURCE_OK actual stock mixed weather descriptor channels and native sound timing with private local handles, no stale playback or AI events")
