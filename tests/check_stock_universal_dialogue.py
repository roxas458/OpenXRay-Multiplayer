"""Private original dm_universal_dialog graph/priority semantics and native integration contract."""
from pathlib import Path
import argparse,configparser,ctypes,ctypes.util,re,zipfile,collections
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
a=read('adapters/openxray16/typed_stock_native.inc')
g=read('adapters/openxray16/stock_dialogue_graph.hpp')
p=read('adapters/openxray16/stock_universal_dialogue.hpp')
h=read('adapters/openxray16/stock_universal_dialogue_native.hpp')
def order(s,*xs):
    o=0
    for x in xs:o=s.index(x,o)+len(x)
assert 'stock_universal_dialogue_native.hpp' in read('tools/patch_openxray.py')
assert 'OXRMP_PublishUniversal' in read('tools/patch_typed_stock_metadata.py')
order(h,'inline int initialize_graph','construct(graph,*out)','OXRMP_PublishUniversal(graph.graph)','lua_setupvalue(vm,counter,1)','graph_current(*out->source,checked)')
order(a,'stock_dynamic_hello::review(*g_actor,*target,true','auto selected=std::move(labels[Random.randI','stock_universal::native::initialize(*g_actor,*target','auto fresh=inspect_graph(ticket,witness,read_actor,nullptr,&fresh_topics)')
assert 'lua_setfenv(vm,1)' in h and 'init.base+88' in h
assert 'OXRMP_ExistingShared("dm_universal_dialog")' in h and 'm_PhraseGraph.vertices().size()!=195' in h
assert 'out.rows[0].size()==15&&out.rows[1].size()==24&&out.rows[2].size()==63' in h
assert 'current&&(c!=1||out.smart.has_value())' in h and 'stock_alife_condition::binding::exact_binding' in h
assert 'inspect_smart' in h and 'CSE_ALifeSmartZone' in h and 'm_smart_terrain_id' in h
assert 'decide_anomalies(proof,q.cache.told)' in h and 'out.smart=review_smart' in h
assert 'stock_smart_dialogue::binding::capture_stock(luaState,0)' in read('tools/patch_typed_stock_metadata.py')
assert 'stock_smart_dialogue::binding::capture_stock(luaState,1)' in read('tools/patch_typed_stock_metadata.py')
binding=read('adapters/openxray16/stock_smart_dialogue_binding.hpp')
assert '&property_tag' in binding and 'lua_rawequal(vm,derived,-1)' in binding and 'checked_function(vm,lua_gettop(vm),root,false,spec.property)' in binding
assert 'npc->next!=choices' in g and 'u.questions.size()+3' in g
assert 'priority(row,a->out->community,a->out->level,*a->info)' in h
order(h,'if(!a->category){a->ok=true;return 0;}','!(*a->accepted)()','native_smart(*a->sim,*a->npc_object)','lua_rawset(vm,row)','lua_rawseti(vm,table,a->npc)','lua_rawequal(vm,row,-1)','Random.randI(0,static_cast<int>(choice->replies.size()))','lua_pushliteral(vm,"told")')
assert 'if(f.universal)return stock_universal_frame(f);' in g and '!(a.universal==b.universal)' in g and 'result.universal_choice=q.category' in g
assert 'if(inspected->frame.universal)' in a and 'stock_universal::native::review(*g_actor,*npc,*flags,&expected,step->universal_choice,&accepted)' in a
assert 'name=="dm_universal_dialog"&&contact_match->simulation&&script_read_window(*s)' in a
assert 'original_request->request().verb==native_guest_dialogue::Verb::choose' in a
assert 'if(committed.fault)' in a
assert 'if(g.id=="actor_break_dialog"||g.id=="dm_universal_dialog")return false;' in g
args=argparse.ArgumentParser();args.add_argument('--private-input',type=Path);args=args.parse_args()
if args.private_input:
    with zipfile.ZipFile(args.private_input/'configs.zip') as ar:
        cfg=configparser.RawConfigParser(allow_no_value=True,strict=False,inline_comment_prefixes=(';',))
        cfg.read_string(ar.read('configs/misc/dialog_manager.ltx').decode('cp1251'))
        serial=5;rows=[]
        for key in sorted(cfg['list']):
            d=cfg[key];cat=d['category']
            if cat not in ('hello','job','anomalies','place','information'):continue
            serial+=1
            if cat in ('job','anomalies','information'):
                assert not any(x in d for x in ('wounded','once','actor_community'))
                flags=[]
                for flag in d.get('info','').split():
                    assert re.fullmatch(r'[+-][\w_]+',flag)
                    flags.append((flag[1:],flag[0]=='+'))
                rows.append(dict(id=str(serial),key=key,cat=cat,group=d['npc_community'],levels=[x.strip() for x in d['level'].split(',')],flags=flags,smart=d.get('smart','')))
        assert collections.Counter(r['cat'] for r in rows)=={'job':15,'anomalies':24,'information':63}
    with zipfile.ZipFile(args.private_input/'scripts.zip') as ar:
        dm=ar.read('scripts/dialog_manager.script')
        all_defs={}
        for name in ['init_new_dialog','get_id','fill_priority_table','calculate_priority','precondition','is_highest_priority_phrase','action','get_highest_priority_phrase','precondition_no_more','is_told','told']+[p+c+q for c in ('job','information','anomalies') for p,q in (('fill_priority_','_table'),('precondition_','_dialogs'),('precondition_','_dialogs_no_more'),('precondition_','_dialogs_do_not_know'),('action_','_dialogs'))]:
            m=re.search(rb'^function '+name.encode()+rb'\(([^)]*)\)(.*?^end\b)',dm,re.M|re.S)
            assert m;all_defs[name]=m[0]
        gulag=ar.read('scripts/xr_gulag.script')
        get_smart=re.search(rb'^function get_npc_smart\(([^)]*)\)(.*?^end\b)',gulag,re.M|re.S)
        assert get_smart
        all_defs['get_npc_smart']=get_smart[0]
        for file,module,name,begin,end,params in re.findall(r'\{(\d+),("[^"]+"|nullptr),"([^"]+)",(\d+),(\d+),"([^"]+)"',h):
            src=dm if file=='0' else ar.read('scripts/dialogs.script') if file=='1' else gulag if file=='5' else ar.read('scripts/_g.script')
            m=re.search(rb'^function '+name.encode()+rb'\s*\(([^)]*)\)(.*?^end\b)',src,re.M|re.S)
            assert m and m[2].strip()==src[int(begin):int(end)].strip(),name
        lib=ctypes.util.find_library('lua5.4') or ctypes.util.find_library('lua5.3')
        if lib:
            vm=ctypes.CDLL(lib);ptr=ctypes.c_void_p
            vm.luaL_newstate.restype=ptr;vm.luaL_openlibs.argtypes=[ptr];vm.lua_close.argtypes=[ptr]
            vm.luaL_loadbufferx.argtypes=[ptr,ctypes.c_char_p,ctypes.c_size_t,ctypes.c_char_p,ctypes.c_char_p];vm.lua_pcallk.argtypes=[ptr,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_ssize_t,ptr]
            vm.lua_tolstring.argtypes=[ptr,ctypes.c_int,ptr];vm.lua_tolstring.restype=ctypes.c_char_p
            def q(s):assert re.fullmatch(r'[a-zA-Z0-9_]+',s);return '"'+s+'"'
            code=('local id_counter='+str(serial)+'\n').encode()+b'\n'.join(all_defs.values())+b'\n'
            rt='phrase_table={job={},anomalies={},information={}};local count=0;local nodes={};local D={}\n'
            for r in rows:
                flags=','.join('{name='+q(flag)+',required='+str(required).lower()+'}' for flag,required in r['flags'])
                rt+='phrase_table.'+r['cat']+'['+q(r['id'])+']={id='+q(r['id'])+',name='+q(r['key'])+',npc_community={'+q(r['group'])+'},level={'+','.join(map(q,r['levels']))+'},info={'+flags+'},once="always",wounded="false",actor_community="not_set",smart="'+r['smart']+'"};\n'
            rt+='''
function printf(...) end
function log(...) end
function D:AddPhrase(text,id,parent,goodwill)
 local n=nodes[id]
 if n then
  assert(n.text==text)
  if parent~="" then nodes[parent].next[#nodes[parent].next+1]=id end
  return nil
 end
 local f={text=text,id=id,pre={},act={},next={}};nodes[id]=f;count=count+1
 if parent~="" then nodes[parent].next[#nodes[parent].next+1]=id end
 function f:GetPhraseScript() return self end
 function f:AddPrecondition(s) self.pre[#self.pre+1]=s end
 function f:AddAction(s) self.act[#self.act+1]=s end
 return f
end
init_new_dialog(D)
assert(count==195)
assert(#nodes["0"].next==4)
for i=1,4 do
 local n=nodes[tostring(i)]
 assert(#n.next==4 and #nodes[n.next[1]].next==21 and #nodes[n.next[2]].next==30 and #nodes[n.next[3]].next==69)
end
local group,zone
local checks={}
local A={};local N={id=function() return 7 end}
function character_community(n) return group end
level={name=function() return zone end}
xr_wounded={is_wounded=function() return false end}
function has_alife_info(id) return checks[id] or false end
'''
            cases=0
            for group in ('stalker','bandit','freedom','dolg'):
                for level in ('zaton','jupiter','pripyat'):
                    for bit in (False,True):
                        rt+=f'group={q(group)};zone={q(level)};checks={{}};priority_table={{job={{}},information={{}}}};\n'
                        for r in rows:
                            for flag,_ in r['flags']:rt+=f'checks[{q(flag)}]={str(bit).lower()};\n'
                        for cat in ('job','information'):
                            source=[r for r in rows if r['cat']==cat]
                            values={r['id']:3 if r['group']==group and level in r['levels'] and all(bit==required for _,required in r['flags']) else -1 for r in source}
                            maximum=max(values.values())
                            rt+=f'fill_priority_{cat}_table(A,N,"dm_universal_dialog","1");\n'
                            for r in source:
                                i=r['id'];passed=values[i]>=0 and values[i]==maximum
                                rt+=f'assert(priority_table.{cat}[7][{q(i)}]=={values[i]});assert(precondition_{cat}_dialogs(N,A,"dm_universal_dialog","1",{q(i)})=={str(passed).lower()});\n';cases+=1
                            rt+=f'assert(precondition_{cat}_dialogs_no_more(N,A,"dm_universal_dialog","1","2")==false);assert(precondition_{cat}_dialogs_do_not_know(N,A,"dm_universal_dialog","1","2")=={str(maximum<0).lower()});\n'
                            if maximum>=0:
                                selected=next(i for i,v in values.items() if v==maximum)
                                rt+=f'action_{cat}_dialogs(N,A,"dm_universal_dialog",{q(selected)});assert(priority_table.{cat}[7].told and priority_table.{cat}[7].ignore_once);assert(precondition_{cat}_dialogs_no_more(N,A,"dm_universal_dialog","1","2"));assert(not precondition_{cat}_dialogs(N,A,"dm_universal_dialog","1",{q(selected)}));\n'
            # Exact stock get_npc_smart helper with native fields and
            # registry result as test doubles only; no retail bytes committed.
            rt+='''
local smart_name
local se={m_smart_terrain_id=65535}
local terrain={name=function() return smart_name end}
function alife() return {object=function(self,id)
  if id==7 then return se elseif id==8 then return terrain end
end} end
xr_gulag={get_npc_smart=get_npc_smart}
local source=phrase_table.anomalies
local normal_order=nodes[nodes["1"].next[2]].next
local function check_anomaly(levelname,smart,told,reverse)
 group="stalker";zone=levelname;smart_name=smart
 se.m_smart_terrain_id=smart and 8 or 65535
 assert(xr_gulag.get_npc_smart(N)==(smart and terrain or nil))
 priority_table={anomalies={}}
 if told then priority_table.anomalies[7]={told=true,ignore_once=true} end
 fill_priority_anomalies_table(A,N,"dm_universal_dialog","1")
 local expected={}
 local maximum=-1
 for id,row in pairs(source) do
  local p=-1
  if row.level[1]=="all" then p=2 else
    for _,v in ipairs(row.level) do if v==levelname then p=3 end end
  end
  expected[id]=p;maximum=math.max(maximum,p)
  assert(priority_table.anomalies[7][id]==p)
 end
 -- Real six fallback edges are evaluated BEFORE any authored smart row.
 for k=1,6 do
  assert(nodes[normal_order[k]])
  if k%2==1 then assert(precondition_anomalies_dialogs_no_more(N,A,"dm_universal_dialog","1",normal_order[k])==told)
  else assert(precondition_anomalies_dialogs_do_not_know(N,A,"dm_universal_dialog","1",normal_order[k])==(maximum<0)) end
 end
 local eligible={}
 for k=7,#normal_order do
  local i=normal_order[reverse and (#normal_order+7-k) or k]
  local should=false
  if smart and source[i].smart==smart then expected[i]=-1
  elseif not told and expected[i]>=0 then
    should=true
    for _,p in pairs(expected) do if p>expected[i] then should=false end end
  end
  local actual=precondition_anomalies_dialogs(N,A,"dm_universal_dialog","1",i)
  assert(actual==should)
  if should then eligible[#eligible+1]=i end
 end
 for id,p in pairs(expected) do assert(priority_table.anomalies[7][id]==p) end
 if #eligible>0 then
  action_anomalies_dialogs(N,A,"dm_universal_dialog",eligible[1])
  assert(priority_table.anomalies[7].told and priority_table.anomalies[7].ignore_once)
 end
end
'''
            terrains=sorted({r['smart'] for r in rows if r['cat']=='anomalies' and r['smart']})
            smart_cases=0
            for level in ('zaton','jupiter','pripyat','unknown'):
                for smart in [None,'foreign_smart',*terrains]:
                    for told in (False,True):
                        for reverse in (False,True):
                            rt+=f'check_anomaly({q(level)},{q(smart) if smart else "nil"},{str(told).lower()},{str(reverse).lower()});\n'
                            smart_cases+=24
            rt+=f'assert(id_counter=={serial+88})'
            data=code+rt.encode();L=vm.luaL_newstate()
            try:
                vm.luaL_openlibs(L);rc=vm.luaL_loadbufferx(L,data,len(data),b'=original_universal_oracle',None) or vm.lua_pcallk(L,0,0,0,0,None)
                assert not rc,vm.lua_tolstring(L,-1,None)
            finally:vm.lua_close(L)
            print(f'Private stock Lua: exact 195-vertex universal graph, all 88 generated IDs, {cases} job/news and {smart_cases} anomaly eligibility pairs, original told/fallback transitions and smart terrain order')
print('STOCK_UNIVERSAL_DIALOGUE_SOURCE_OK: actual stock graph and exact accepted-Begin initialization, 102 authored information/job/anomaly rows, exact native smart proof')
