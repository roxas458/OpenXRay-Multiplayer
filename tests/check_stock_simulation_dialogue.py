"""Bounded native simulation contact and exact once-only CoP conversation source."""
from pathlib import Path
import argparse,ctypes,ctypes.util,hashlib,re,zipfile,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
a=read('adapters/openxray16/typed_stock_native.inc')
h=read('adapters/openxray16/stock_simulation_contact_native.hpp')
g=read('adapters/openxray16/stock_dialogue_graph.hpp')
world=read('adapters/openxray16/stock_registry_world_reads.hpp')
hello=read('adapters/openxray16/stock_dynamic_hello_native.hpp')
assert 'stock_simulation_contact_native.hpp' in read('tools/patch_openxray.py')
def order(s,*xs):
    o=0
    for x in xs:o=s.index(x,o)+len(x)
order(h,'typeid(*npc)!=typeid(CAI_Stalker)','stock.m_story_id!=INVALID_STORY_ID',
    'Level().Server->ID_to_entity(stock.ID)!=&stock','ai().alife().objects().object(stock.ID,true)!=&stock',
    'faction(section.c_str())','for(const auto& file:pin::spawn_pins)','row->authored',
    'pSettings->line_exist(section,"story_id")','stock.m_sCharacterProfile!=profile','stock.m_SpecificCharacter!=specific',
    'pin::profile_pin.name,pin::profile_pin.pin','dialogues_pin.name,dialogues_pin.pin','pin::specific_pins',
    'managed_relation::row<CCharacterInfo>(profile)','managed_relation::row<CSpecificCharacter>(specific)',
    'c->_xml->Read(cn,"start_dialog",0,nullptr),"hello_dialog"','*current!=expected||*original_list!=expected',
    'stamp(section.c_str(),"simulation",profile.c_str(),specific.c_str())')
order(a,'state.agents.same_birth(npc->ID(),birth)','tfGetRelationType(&a)','geom::visible',
    'ray.O!=npc','stock_registered_contact::review(*npc,*owner,*ns)','stock_simulation_contact::review(*npc,*owner,*ns)',
    'script_dialogue::Person::registered,*simulated,true')
assert 'if(contact_match->simulation&&!sd::simulation_skadovsk_topic(*graph))continue;' in a
assert 'fresh_contact->simulation!=contact_match->simulation' in a
assert 'stock_topic!=(stalker?"about_skadovsk_dialog_stalkers":"about_skadovsk_dialog_bandit")' in a
assert 'stock_dynamic_hello::review(*g_actor,*npc)' in a and 'identity="stock_npc_community:"+std::to_string(npc->ID())' in a
runtime=read('tests/stock_dialogue_graph.cpp')
assert 'sd::simulation_skadovsk_topic(sim.graph)&&sd::registry_source_topic(sim.graph)&&sd::registry_source_frame(sim)&&sd::valid(sim)' in runtime
assert 'received->quest->give_info==flag' in runtime and 'unavailable.begin_topics({wrong},now)' in runtime
assert 'world.native_npc->first!=std::to_string(f.scope.npc)' in g
assert 'stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[0]' in g
assert 'reply->info=="about_skadovsk_dialog_done"' in g and 'world.native_npc->first!=std::to_string(f.scope.npc)' in g
assert 'faction==cb.substr(12)' in world and 'snap.native_npc&&*snap.native_npc!=row' in world
assert all(x in hello for x in ('"npc_stalker",11197,11306', '"npc_bandit",11359,11467'))
assert all(x not in h for x in ('lua_pcall', 'specific_character()', 'GetStartDialog().c_str()'))
p=argparse.ArgumentParser();p.add_argument('--private-input',type=Path);args=p.parse_args()
if args.private_input:
    with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
        inc=archive.read('configs/gameplay/character_dialogs.xml')
        match=re.search(r'dialogues_pin\{"gameplay\\\\character_dialogs.xml",\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)',h)
        assert match and len(inc)==int(match[1]) and hashlib.sha1(inc).digest()==bytes(int(v,16) for v in match[2].split(','))
        value=14695981039346656037
        for b in inc:value=((value^b)*1099511628211)&((1<<64)-1)
        assert value==int(match[3],16)
        parsed=ET.fromstring(b'<wrap>'+inc+b'</wrap>')
        assert [x.text for x in parsed if x.tag=='start_dialog']==['hello_dialog']
        topics=[x.text for x in parsed if x.tag=='actor_dialog']
        assert len(topics)==9 and all(f'"{name}"' in h for name in topics)
        sections=archive.read('configs/creatures/spawn_sections_general.ltx')
        profiles=ET.fromstring(archive.read('configs/gameplay/npc_profile.xml').decode('utf-8-sig'))
        profile={p.get('id'):p for p in profiles}
        chars=archive.read('configs/gameplay/character_desc_general.xml')
        specific=re.findall(rb'<specific_character\s+([^>]+)>(.*?)</specific_character\s*>',chars,re.S)
        count=0
        for section_group,faction in [('stalker','stalker'),('bandit','bandit'),('duty','dolg'),('freedom','freedom'),('military','army'),('killer','killer')]:
            for rank in range(5):
                key=f'sim_default_{section_group}_{rank}'
                body=re.search(rb'^\['+key.encode()+rb'\][^\n]*\n[^\[]*',sections,re.M)[0]
                assert key in profile and profile[key].findtext('class')==key and not profile[key].findtext('specific_character')
                assert re.search(rb'^character_profile\s*=\s*'+key.encode()+rb'\s*$',body,re.M)
                assert re.search(rb'^community\s*=\s*'+('military' if faction=='army' else faction).encode()+rb'\s*$',body,re.M)
                assert b'story_id' not in body
                rows=[(a,b) for a,b in specific if b'<class>'+key.encode()+b'</class>' in b]
                assert rows and all(b'no_random' not in a and b'#include "gameplay\\character_dialogs.xml"' in b for a,b in rows)
                count+=len(rows)
        assert count==149
        dialogs=ET.fromstring(archive.read('configs/gameplay/dialogs.xml').decode('cp1251'))
        for topic,cond in [('about_skadovsk_dialog_stalkers','dialogs.npc_stalker'),('about_skadovsk_dialog_bandit','dialogs.npc_bandit')]:
            rows=[x for x in dialogs.findall('dialog') if x.get('id')==topic]
            assert len(rows)==1
            r=rows[0];assert [(x.tag,(x.text or '').strip()) for x in r if x.tag!='phrase_list']==[('precondition',cond),('dont_has_info','about_skadovsk_dialog_done')]
            ns=r.findall('./phrase_list/phrase')
            assert len(ns)==2 and [(x.tag,x.text) for x in ns[0]]==[('text',topic+'_0'),('next','1')]
            assert [(x.tag,x.text) for x in ns[1]]==[('give_info','about_skadovsk_dialog_done'),('text',topic+'_1')]
        # This is an original symbolic once-flag with no indexed payload.
        assert not any(re.search(rb'<info_portion\s+id="about_skadovsk_dialog_done"',archive.read(n)) for n in archive.namelist() if n.endswith('.xml'))
    with zipfile.ZipFile(args.private_input/'scripts.zip') as archive:
        source=archive.read('scripts/dialogs.script')
        predicates=[]
        for n,b,e in [('npc_stalker',11197,11306),('npc_bandit',11359,11467)]:
            m=re.search(rb'^function '+n.encode()+rb'\([^)]*\)(.*?^end\b)',source,re.S|re.M)
            assert m and m[1].strip()==source[b:e].strip();predicates.append(m[0])
        lib=ctypes.util.find_library('lua5.4') or ctypes.util.find_library('lua5.3')
        if lib:
            vm=ctypes.CDLL(lib);ptr=ctypes.c_void_p
            vm.luaL_newstate.restype=ptr;vm.luaL_openlibs.argtypes=[ptr];vm.lua_close.argtypes=[ptr]
            vm.luaL_loadbufferx.argtypes=[ptr,ctypes.c_char_p,ctypes.c_size_t,ctypes.c_char_p,ctypes.c_char_p]
            vm.lua_pcallk.argtypes=[ptr,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_ssize_t,ptr]
            vm.lua_tolstring.argtypes=[ptr,ctypes.c_int,ptr];vm.lua_tolstring.restype=ctypes.c_char_p
            who=re.search(rb'^function who_is_npc\([^)]*\).*?^end\b',source,re.S|re.M)[0]
            code=b'\n'.join([who]+predicates)+b'''
local a={id=function() return 0 end}
db={actor=a}
function character_community(n) return n.group end
for i,f in ipairs({"stalker","bandit","freedom","dolg","killer","army"}) do
 local n={id=function() return 1 end,group=f}
 assert(npc_stalker(a,n)==(f=="stalker") and npc_stalker(n,a)==(f=="stalker"))
 assert(npc_bandit(a,n)==(f=="bandit") and npc_bandit(n,a)==(f=="bandit"))
end
'''
            L=vm.luaL_newstate()
            try:
                vm.luaL_openlibs(L);rc=vm.luaL_loadbufferx(L,code,len(code),b'=original_simulation_conversation',None) or vm.lua_pcallk(L,0,0,0,0,None)
                assert not rc,vm.lua_tolstring(L,-1,None)
            finally:vm.lua_close(L)
            print('Private Lua oracle: exact speaker-independent canonical NPC selection and 24 positive/negative faction predicate cases')
    print(f'Private source coverage: 30 original ordinary spawn profiles / {count} original specific-character choices and exactly 2 once-only topics')
print('STOCK_SIMULATION_DIALOGUE_SOURCE_OK: bounded graph + canonical shared info once; dynamic universal and travel fenced; original farewell separate lane')
