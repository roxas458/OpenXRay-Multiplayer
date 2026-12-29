"""Original dynamic farewell label, registry PRNG and terminal native action."""
from pathlib import Path
import argparse,ctypes,ctypes.util,hashlib,re,zipfile,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
a=read('adapters/openxray16/typed_stock_native.inc')
g=read('adapters/openxray16/stock_dialogue_graph.hpp')
native=read('adapters/openxray16/stock_farewell_native.hpp')
rng=read('adapters/openxray16/stock_farewell_random_native.hpp')
translation=read('adapters/openxray16/stock_farewell_translation_binding.hpp')
patch=read('tools/patch_openxray.py')
def order(s,*xs):
    o=0
    for x in xs:o=s.index(x,o)+len(x)
order(native,'source->substr(30083,30364-30083)','orig::code(scratch.vm,1,1)','"create_bye_phrase"','orig::code(vm,fn,1)','std::strcmp(up,"rnd")',
      'orig::resolve(vm,fn,"math")','stock_farewell_translation::exact','OXRMP_StockFarewellRandom(false,draw)','!(*out->accepted)()',
      'OXRMP_StockFarewellRandom(true,draw)','lua_setupvalue(vm,fn,1)','lua_getupvalue(vm,fn,1)')
assert 'CPhraseDialog actual;actual.Load("actor_break_dialog")' in native and 'OXRMP_DynamicTextId()' in native
assert 'lua_pcall(vm,2,1,0)' in rng and 'if(out->consume)' in rng and 'lua_rawequal(vm,fn,-1)' in rng
assert 'stock_farewell_random::capture_stock(lua())' in patch and 'stock_farewell_translation::capture_stock(luaState)' in patch
assert 'lua_rawequal(vm,fn,-1)' in translation
assert 'if(f.farewell){if(!stock_farewell_frame(f))return false;}' in g and '(f.farewell&&!f.farewell->seed)' in g
assert '!(a.farewell==b.farewell)' in g
assert 'if(g.id=="actor_break_dialog"||g.id=="dm_universal_dialog")return false;' in g.split('inline bool registry_source_topic(',1)[1]
order(a,'for(auto& frame:candidates)if(frame.farewell)','live_begin()','sd::Session probe','native_guest_dialogue::valid(preview)',
      'stock_farewell::review(&*frame.farewell,&current)','auto offer=visit.begin_topics')
assert 'original_farewell=step->passive_close&&sd::stock_farewell_frame(inspected->frame)' in a
assert 'execute_passive_close(*inspected,*step->passive_close' in a
close=a.split('Status execute_passive_close(',1)[1].split('Status execute(Inspection*',1)[0]
order(close,'const bool registered_farewell=','if(registered){','registry_xml_installed(original.registry_source)',
      'sd::same(original,fresh->frame)','const auto resolve=','const auto confirmed=read_actor',
      'stock_farewell::review()==original.farewell','const auto owners=resolve()','owners->first->StopTalk()','const auto after_first=resolve()',
      'after_first->second->StopTalk()','if(resolve()!=owners)')
assert '(!registered_farewell&&(!sd::registry_source_frame(original)||!registry_task_sources_installed()))' in close

assert 'native_guest_dialogue::Verb::choose&&original_request->live' in a
assert 'CHECK(!pending.begin_topics({bye},now))' in read('tests/stock_dialogue_graph.cpp')
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
if args.private_input:
    with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
        raw=archive.read('configs/gameplay/dialogs.xml')
        r=ET.fromstring(raw.decode('cp1251'))
        nodes=[n for n in r.findall('dialog') if n.get('id')=='actor_break_dialog']
        assert len(nodes)==1 and nodes[0].attrib=={'id':'actor_break_dialog','priority':'-5'}
        ph=nodes[0].findall('./phrase_list/phrase')
        assert len(ph)==1 and ph[0].get('id')=='0'
        assert [(a.tag,(a.text or '').strip()) for a in ph[0]]==[
            ('text','actor_break_dialog_0'),('script_text','dialog_manager.create_bye_phrase'),('action','dialogs.break_dialog'),('is_final','1')]
    with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
        s=archive.read('scripts/dialog_manager.script')
        assert hashlib.sha1(s).hexdigest()=='b297d921b84dad02d5a7d6cddaafbf85fd5231bd'
        body=re.search(rb'^function create_bye_phrase\(\)(.*?^end\b)',s,re.S|re.M)
        assert body and body[1].strip()==s[30083:30364].strip()
        lib=ctypes.util.find_library('lua5.4') or ctypes.util.find_library('lua5.3')
        if lib:
            vm=ctypes.CDLL(lib);ptr=ctypes.c_void_p
            vm.luaL_newstate.restype=ptr;vm.luaL_openlibs.argtypes=[ptr];vm.lua_close.argtypes=[ptr]
            vm.luaL_loadbufferx.argtypes=[ptr,ctypes.c_char_p,ctypes.c_size_t,ctypes.c_char_p,ctypes.c_char_p]
            vm.lua_pcallk.argtypes=[ptr,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_ssize_t,ptr]
            vm.lua_tolstring.argtypes=[ptr,ctypes.c_int,ptr];vm.lua_tolstring.restype=ctypes.c_char_p
            code=b'local rnd=0\n'+body[0]+b'''
game={translate_string=function(s) return s end}
local draws=0
for k=1,99 do
 rnd=0;draws=0
 math.random=function(a,b) assert(a==1 and b==99); draws=draws+1;return k end
 local expected=(k>=66 and "actor_break_dialog_1") or (k>=33 and "actor_break_dialog_2") or "actor_break_dialog_3"
 assert(create_bye_phrase()==expected and draws==1 and rnd==k)
 assert(create_bye_phrase()==expected and draws==1 and rnd==k)
end
'''
            L=vm.luaL_newstate()
            try:
                vm.luaL_openlibs(L);rc=vm.luaL_loadbufferx(L,code,len(code),b'=original_farewell_oracle',None) or vm.lua_pcallk(L,0,0,0,0,None)
                assert not rc,vm.lua_tolstring(L,-1,None)
            finally:vm.lua_close(L)
            print('Private Lua oracle: all 99 original draws, exact 3 stock variants, 99 repeat captions without a second draw')
print('STOCK_FAREWELL_SOURCE_OK: real stock graph and label, actual math and translation roots, exact live Begin and terminal close')
