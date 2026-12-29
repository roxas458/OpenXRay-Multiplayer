"""Exact original quest-inquiry graph topology and stock temporary cache semantics."""
from pathlib import Path
import argparse,ctypes,ctypes.util,re,zipfile,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
a=read('adapters/openxray16/typed_stock_native.inc')
g=read('adapters/openxray16/stock_dialogue_graph.hpp')
n=read('adapters/openxray16/stock_quest_inquiry_native.hpp')
p=read('adapters/openxray16/stock_quest_inquiry.hpp')
def order(s,*xs):
    o=0
    for x in xs:o=s.index(x,o)+len(x)
assert 'stock_quest_inquiry_native.hpp' in read('tools/patch_openxray.py')
assert 'if(stock_quest_inquiry::find(g.id))return false' in g
assert 'if(f.inquiry)return stock_inquiry_frame(f)' in g and '!(a.inquiry==b.inquiry)' in g and 'result.inquiry_choice=q.id' in g
assert 'stock_quest_inquiry::find(dialog)' in read('adapters/openxray16/typed_stock_metadata.hpp')
assert 'contact_match->simulation||resume_graph' in a and 'metadata::loaded_graph(actual,*graph)' in a
assert 'if(sd::info_effect(*reply)||!reply->action.empty()||!reply->next.empty())' in a
assert 'if(read.questions.size()>=sd::topic_offer_limit-1)break' in a
assert 'if(!sd::shared_world_condition_name(callback))return {}' in a
assert 'qi::native::terrain(*npc)' in a and 'stock_universal::native::review_smart(vm,*sim,npc)' in n
assert 'qi::terrain_pass(*rule,f.inquiry->terrain)' in g and 'native_smart(*ai().get_alife(),*npc)==proof.terrain' in a
order(n,'lua_getupvalue(vm,condition,1)','lua_getupvalue(vm,action,1)','lua_rawequal(vm,quest,-1)',
      'if(!out->expected){out->ok=true;return 0;}','!(*out->accepted)()','lua_rawset(vm,owner)','lua_rawseti(vm,quest,out->npc)','lua_rawequal(vm,owner,-1)')
order(a,'if(inspected->frame.inquiry)','original_request->request().verb==native_guest_dialogue::Verb::choose',
      'qi::native::review(*g_actor,*npc,*source,&proof.cache','if(!committed.committed)','Random.randI(0,static_cast<int>(question->replies.size()))')
args=argparse.ArgumentParser();args.add_argument('--private-input',type=Path);args=args.parse_args()
if args.private_input:
    with zipfile.ZipFile(args.private_input/'configs.zip') as ar:
        xml=ET.fromstring(ar.read('configs/gameplay/dialogs.xml').decode('cp1251'))
    expected=dict(re.findall(r'\{"(about_quests_dialog_\w+)","\w+","dialogs\.npc_\w+",(\d+)\}',p))
    assert len(expected)==4
    ids=re.search(r'ids\{([^}]+)\}',p)[1];choices=re.findall(r'"(\d+)"',ids)
    assert len(choices)==23 and choices[-1]=='98'
    shared=read('adapters/openxray16/stock_alife_condition_rules.hpp')+read('adapters/openxray16/stock_story_life_rules.hpp')
    callbacks=set(re.findall(r'\{"(dialogs\.\w+)"',shared))
    terrain_rows=re.findall(r'\{"(dialogs\.squad_\w+)","(\w+)",(\d+),(\d+),(true|false)\}',p)
    assert len(terrain_rows)==14
    callbacks|={row[0] for row in terrain_rows}
    callbacks|={f'dialogs.{prefix}level_{level}' for prefix in ('','not_') for level in ('zaton','jupiter','pripyat')}
    count=0;safe_families=0
    for topic,total in expected.items():
        dialog=xml.find(f'.//dialog[@id="{topic}"]');assert dialog is not None
        rows={row.attrib['id']:row for row in dialog.findall('.//phrase')}
        assert len(rows)==int(total);assert [v.text for v in rows['0'].findall('next')]==['1']
        assert [v.text for v in rows['1'].findall('next')]==choices
        used={'0','1','98'}
        for key in choices[:-1]:
            q=rows[key];assert q.find('action').text=='dialog_manager.action_disable_quest_phrase'
            assert len([x for x in q.findall('precondition') if x.text=='dialog_manager.precondition_is_phrase_disabled'])==1
            predicates={x.text for x in q.findall('precondition') if x.text!='dialog_manager.precondition_is_phrase_disabled'}
            replies=[rows[x.text] for x in q.findall('next')]
            assert 0<len(replies)<=9
            assert key not in used;used.add(key)
            for reply in replies:
                rid=reply.attrib['id'];assert rid not in used;used.add(rid)
                assert not reply.findall('next') and not reply.findall('action')
                predicates|={x.text for x in reply.findall('precondition')}
            # Only these structurally reviewed original families can be
            # considered; actual host flags and live eligibility still gate.
            if predicates<=callbacks and any(not r.findall('give_info') for r in replies):safe_families+=1
        assert used==set(rows)
        assert all(row.find('text').text==topic+'_'+key for key,row in rows.items())
        count+=len(rows)
    with zipfile.ZipFile(args.private_input/'scripts.zip') as ar:
        dm=ar.read('scripts/dialog_manager.script');dialogs=ar.read('scripts/dialogs.script')
        def extract(data,name,start,end):
            m=re.search(rb'^function '+name.encode()+rb'\(([^)]*)\)(.*?^end\b)',data,re.M|re.S)
            assert m and m[2].strip()==data[start:end].strip(),name
            return m[0]
        condition=extract(dm,'precondition_is_phrase_disabled',29239,29522)
        action=extract(dm,'action_disable_quest_phrase',29827,30051)
        who=extract(dialogs,'who_is_npc',17223,17336)
        smart_helper=extract(dialogs,'is_npc_in_current_smart',77,255)
        smart_wrappers=[]
        for cb,alias,begin,end,inv in terrain_rows:
            original=extract(dialogs,cb[8:],int(begin),int(end))
            assert alias.encode() in original and (b'return not ' in original)==(inv=='true')
            smart_wrappers.append(original)
        for group,begin,end in [('stalker',11197,11306),('bandit',11359,11467),('freedom',11521,11630),('dolg',11681,11787)]:
            extract(dialogs,'npc_'+group,begin,end)
        lib=ctypes.util.find_library('lua5.4') or ctypes.util.find_library('lua5.3')
        if lib:
            vm=ctypes.CDLL(lib);ptr=ctypes.c_void_p
            vm.luaL_newstate.restype=ptr;vm.luaL_openlibs.argtypes=[ptr];vm.lua_close.argtypes=[ptr]
            vm.luaL_loadbufferx.argtypes=[ptr,ctypes.c_char_p,ctypes.c_size_t,ctypes.c_char_p,ptr]
            vm.lua_pcallk.argtypes=[ptr,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_ssize_t,ptr]
            vm.lua_tolstring.argtypes=[ptr,ctypes.c_int,ptr];vm.lua_tolstring.restype=ctypes.c_char_p
            data=b'local quest_disabled_phrases={}\nlocal disabled_phrases={}\n'+who+b'\ndialogs={who_is_npc=who_is_npc}\n'+condition+b'\n'+action+b'\n'
            data+=b'''
local A={id=function() return 0 end};db={actor=A}
local N={id=function() return 7 end};local M={id=function() return 8 end}
local function trial(key,ordinary,quest,swap)
 disabled_phrases={[7]={[key]=ordinary,neighbor=true},[8]={[key]=false}}
 quest_disabled_phrases={[7]={[key]=quest,neighbor=true},[8]={[key]=false}}
 local fs,ss=A,N;if swap then fs,ss=N,A end
 assert(precondition_is_phrase_disabled(fs,ss,"actual_topic","1",key)==(not ordinary and not quest))
 if not ordinary and not quest then
  local target=quest_disabled_phrases[7]
  action_disable_quest_phrase(fs,ss,"actual_topic",key)
  assert(quest_disabled_phrases[7]==target and target[key]==true and target.neighbor)
  assert(not precondition_is_phrase_disabled(A,N,"actual_topic","1",key))
  assert(precondition_is_phrase_disabled(A,M,"actual_topic","1",key))
  assert(disabled_phrases[7][key]==ordinary and disabled_phrases[7].neighbor)
 end
end
'''
            cases=0
            for key in choices[:-1]:
                for ordinary in ('nil','false','true'):
                    for quest in ('nil','false','true'):
                        for swap in ('false','true'):
                            data+=f'trial("{key}",{ordinary},{quest},{swap})\n'.encode();cases+=1
            data+=b'''
quest_disabled_phrases={};disabled_phrases={}
action_disable_quest_phrase(A,N,"actual_topic","4")
assert(quest_disabled_phrases[7]["4"] and quest_disabled_phrases[8]==nil)
'''
            data+=b'\n'+smart_helper+b'\n'+b'\n'.join(smart_wrappers)+b'\n'
            data+=b'''
local real_smart
xr_gulag={get_npc_smart=function(n)
 assert(n==N)
 return real_smart and {name=function() return real_smart end} or nil
end}
'''
            terrain_cases=0
            for cb,alias,_,_,inv in terrain_rows:
                for current in (None,alias,'unrelated_smart'):
                    for swap in (False,True):
                        wanted=(current==alias)!=(inv=='true')
                        native='"'+current+'"' if current else 'nil'
                        speakers='N,A' if swap else 'A,N'
                        data+=f'real_smart={native};assert({cb[8:]}({speakers})=={str(wanted).lower()})\n'.encode()
                        terrain_cases+=1
            L=vm.luaL_newstate()
            try:
                vm.luaL_openlibs(L);rc=vm.luaL_loadbufferx(L,data,len(data),b'=original_inquiry_oracle',None) or vm.lua_pcallk(L,0,0,0,0,None)
                assert not rc,vm.lua_tolstring(L,-1,None)
            finally:vm.lua_close(L)
            print(f'Private stock Lua: {cases} actual disabled/cache and {terrain_cases} smart terrain speaker-order conditions; {count} original graph vertices, {safe_families} structurally eligible question families')
print('STOCK_QUEST_INQUIRY_SOURCE_OK: original XML graph, native host cache, quest-safe predicate and accepted-choice fences')
