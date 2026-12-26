#!/usr/bin/env python3
"""Check original CoP private Lua pstor restore admission; optional owner-source oracle."""
from pathlib import Path
import argparse, hashlib, re, zipfile

root = Path(__file__).resolve().parents[1]
def read(n): return (root/n).read_text(encoding="utf-8-sig")
def in_order(s, *strings):
    i = 0
    for v in strings: i = s.index(v, i)+len(v)

proof = read("adapters/openxray16/managed_pstor_source.hpp")
pins = {}
for name, n, fp, digest in re.findall(r'\{"(\w+\.script)",(\d+),UINT64_C\((0x[\da-f]+)\),\{\{([\da-fx,]+)\}\}\}', proof):
    pins[name] = (int(n), int(fp,16), bytes(int(x,16) for x in digest.split(",")))
assert set(pins)=={"xr_logic.script","xr_statistic.script","bind_stalker.script","surge_manager.script"}
assert all(len(p[2])==20 for p in pins.values())
in_order(proof, 'FS.path_exist("$game_scripts$")', 'for(const auto& pin:inputs)', 'pin.name,false)', 'FS.r_open(path)', 'length()!=pin.length',
         'hash!=pin.fingerprint','crypto::xr_sha1::calculate', 'functions_end>pin.length', 'source.assign(', 'return source')
vm = read("adapters/openxray16/managed_pstor_native.hpp")
in_order(vm,"self->role_.alive()","self->actor_->ID()!=self->id_", "lua_pushinteger(vm,self->actor_->ID())",
         'lua_rawseti(vm,-2,in.self->id_)','lua_setfield(vm,-2,"storage")','lua_setglobal(vm,"db")',
         "lua_pushcclosure(vm,actor_id,1)",'lua_setglobal(vm,"guest")',"luaL_loadbuffer","if(in.stored)",'lua_getglobal(vm,"pstor_store")',
         'lua_pushliteral(vm,"actor_marked_by_zone_cnt")','lua_pushnumber(vm,in.seed)','lua_call(vm,3,0)',
         'lua_getglobal(vm,"pstor_retrieve")', 'lua_pushnumber(vm,0)', 'lua_type(vm,-1)!=LUA_TNUMBER', 'n!=std::floor(n)',
         'static_cast<float>(n)', 'actor_!=&actor','!role_.same(role)','lua_cpcall(vm_,read,&op)','lua_settop(vm_,0)',
         'luaL_newstate()', 'lua_cpcall(self->vm_,init,&in)','self->capture(actor,role)','*value!=in.seed')
assert not any(f in vm for f in ('luaL_openlibs(', 'luaopen_', 'luaL_dofile(', 'luaL_loadfile(', 'GEnv.ScriptEngine', 'g_actor->', 'FS.'))
assert not any(f in vm.split("public:")[1] for f in ('increment(', 'set_counter(', 'lua_setglobal(', 'pstor_store"'))
bind = read("adapters/openxray16/managed_survival_native.inc")
in_order(bind,"actual!=step","oxrmp_survival_id!=UINT16_MAX||!rows.empty()||survival_pstor_",
         "survival_pstor_->capture(*actor_,active_role_)","if(!snapshot.counter)return {}","if(!fresh&&!saved)return true",
         "if(fresh||expected.counter)","expected.counter&&!code","managed_pstor::Store::bind",
         "if(fresh)expected.counter=0","survival_pstor_=std::move(pstor)","**readback!=expected","survival_pstor_.reset()")
managed = read("adapters/openxray16/native_guest_managed_frame.inc")
in_order(managed,'p.bind_survival_info(step,seed.survival,m.wound_fresh)','p.capture_survival_info(step)',
         'pending_inventory::managed_survival_bound(m.role_life.mark(),*survival)', 'expected.survival=*survival',
         'bind_survival_capture(', 'profile_survival(*row)', '*readback==expected')
assert 'return owns(owner)&&readback==survival_expected_' in read("adapters/openxray16/managed_supply_checkpoint.hpp")
assert 'original_pstor=managed_pstor::installed_functions().has_value()' in read("adapters/openxray16/pending_inventory_native.inc")
fixture=read("tests/first_managed_enrollment.cpp")
assert 'fresh_v8.survival->counter=0' in fixture and '!custody.survival_matches(foreign_owner.mark()' in fixture
in_order(read("tests/personal_wounds.cpp"), "counter_zero.survival->counter=0", "pending_inventory::managed_state(counter_zero)",
         "counter_custody.acquire", "!counter_custody.retire(counter_owner.mark(),counter_zero)", "counter_custody.retire(counter_owner.mark(),future_counter)")
args=argparse.ArgumentParser()
args.add_argument("--private-scripts",type=Path,help="optional exact owner scripts.zip; never copies private files")
options=args.parse_args()
if options.private_scripts:
    begin,end=map(int,re.search(r"functions_begin=(\d+),functions_end=(\d+)",proof).groups())
    with zipfile.ZipFile(options.private_scripts) as files:
        names=files.namelist()
        for name,(n,fp,digest) in pins.items():
            path="scripts/"+name
            assert names.count(path)==1 and files.getinfo(path).file_size==n
            data=files.read(path)
            got=14695981039346656037
            for b in data: got=((got^b)*1099511628211)&0xffffffffffffffff
            assert hashlib.sha1(data).digest()==digest and got==fp, name
            if name=="xr_logic.script":
                body=data[begin:end]
                assert re.findall(rb"^function (\w+)\(",body,re.M)==[b"pstor_is_registered_type",b"pstor_store",b"pstor_retrieve"]
                assert data[end:].startswith(b"function pstor_save_all(")
                assert b"return defval" in body and b"packet:w_float(v)" in data[end:]
            if name=="xr_statistic.script": assert b"actor_marked_by_zone_cnt" in data and b"cnt_value > 2" in data
    print("Original private CoP archive: four exact inputs; bounded original helper slice and numeric serialization confirmed.")
print("ORIGINAL_GUEST_PSTOR_SOURCE_OK isolated stock store/retrieve, original id, exact first/default/restore; legacy unknown preserved")
