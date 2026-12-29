"""Read-only native integration and optional installed CoP Lua behaviour oracle."""
import argparse,configparser,ctypes,ctypes.util,hashlib,re,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
a=read('adapters/openxray16/typed_stock_native.inc')
h=read('adapters/openxray16/stock_dynamic_hello_native.hpp')
b=a[a.index('static ConversationResult begin_checked'):a.index('static ConversationResult choose_checked')]
assert 'OXRMP_ExistingShared("hello_dialog")' in h and 'CPhraseDialog actual' not in h and '->Load(' not in h
assert 'std::optional<stock_dynamic_hello::View> hello' in a
assert 'stock_dynamic_hello_native.hpp' in read('tools/patch_openxray.py')
assert b.index('original_request->live(')<b.index('visit.begin_topics')<b.index('native_guest_dialogue::valid(preview)',b.index('visit.begin_topics'))<b.index('stock_dynamic_hello::review(*g_actor,*target,true')<b.index('Random.randI(1)',b.index('stock_dynamic_hello::review(*g_actor,*target,true'))<b.index('auto selected=std::move(labels[')
assert 'Random.' not in h and 'if(!a->commit){a->ok=true;return 0;}' in h
assert h.index('if(!a->commit)')<h.index('Prepared staged')<h.index('first_graph(staged')<h.index('CPhraseDialog::OXRMP_PublishHello(staged.graph)')<h.index('lua_setupvalue(vm,fn,1)')<h.index('graph_current(*a->src,a->group,checked)')
assert h.index('if(!a->commit)')<h.index('!(*a->live)()')<h.index('lua_createtable(vm',h.index('if(!a->commit)'))<h.index('lua_rawseti(vm,priorities,a->npc->ID())')
assert 'lua_setfenv(vm,1)' in h and 'seen.size()==56' in h
assert 'if(out.rows.size()!=30)' in h and 'return out.lines.size()==3' in h
assert 'if(start.c_str()&&start!="hello_dialog")return {}' in h
assert not any(x in h for x in ('->Precondition(','->Action(','->SayPhrase(','SetStartDialog('))
parser=argparse.ArgumentParser();parser.add_argument('--private-input',type=Path);args=parser.parse_args()
if args.private_input:
    files=[]
    for alias,path,size,sha,fnv in re.findall(r'\{"(\$game_(?:scripts|config)\$)","([^"]+)",\{(\d+),\{\{([^}]*)\}\},UINT64_C\((0x[0-9a-f]+)\)',h):
        suffix=path.split('\\')[-1]
        with zipfile.ZipFile(args.private_input/('configs.zip' if alias=='$game_config$' else 'scripts.zip')) as z:
            names=[k for k in z.namelist() if k.rsplit('/',1)[-1]==suffix];assert len(names)==1
            data=z.read(names[0])
        assert len(data)==int(size) and hashlib.sha1(data).digest()==bytes(int(x,16) for x in sha.split(','))
        value=14695981039346656037
        for x in data:value=((value^x)*1099511628211)&((1<<64)-1)
        assert value==int(fnv,16);files.append(data)
    assert len(files)==5
    defs={}
    for fi,mod,name,begin,end,prefix in re.findall(r'\{(\d+),("[^"]+"|nullptr),"([^"]+)",(\d+),(\d+),"([^"]+)"',h):
        body=files[int(fi)][int(begin):int(end)]
        match=re.search(rb'(?m)^function '+name.encode()+rb'\s*\(([^)]*)\)(.*?^end\b)',files[int(fi)],re.S)
        assert match and re.sub(rb'\s+',b'',match[1])==prefix[prefix.index('function(')+9:-1].encode() and match[2].strip()==body.strip(),name
        if mod=='"dialog_manager"':defs[name]=match[0]
    assert len(defs)==11
    cfg=configparser.RawConfigParser(allow_no_value=True,strict=False,inline_comment_prefixes=(';',))
    cfg.read_string(files[4].decode('cp1251'))
    def q(t):assert re.fullmatch(r'[a-zA-Z0-9_]+',t);return '"'+t+'"'
    serial=5;rows=[]
    for key in sorted(cfg['list']):
        row=cfg[key]
        if row['category'] not in ('hello','anomalies','place','job','information'):continue
        serial+=1
        if row['category']=='hello':
            assert set(row.keys())<=set('category level npc_community wounded'.split()) and row['level']=='all'
            rows.append((str(serial),row['npc_community'],row.get('wounded','false')))
    assert len(rows)==30 and sum(i[2]=='true' for i in rows)==12
    # Execute the real mounted private predicate/action bodies in a separate
    # Lua interpreter. No game, demo, C++ compile or game resources exported.
    lib=ctypes.util.find_library('lua5.4') or ctypes.util.find_library('lua5.3')
    if lib:
        vm=ctypes.CDLL(lib);ptr=ctypes.c_void_p
        vm.luaL_newstate.restype=ptr;vm.luaL_openlibs.argtypes=[ptr];vm.lua_close.argtypes=[ptr]
        vm.luaL_loadbufferx.argtypes=[ptr,ctypes.c_char_p,ctypes.c_size_t,ctypes.c_char_p,ctypes.c_char_p]
        vm.lua_pcallk.argtypes=[ptr,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_ssize_t,ptr]
        vm.lua_tolstring.argtypes=[ptr,ctypes.c_int,ptr];vm.lua_tolstring.restype=ctypes.c_char_p
        # Original initializer uses a local native Lua counter; reproduce only
        # its stock starting value. Compare its entire actual graph, including
        # the two wounded leaves and third deliberately unused ID per greeting.
        corpus=('local id_counter='+str(serial)+'\n').encode()+b'\n'.join(defs.values())+b'\n'
        rt='xr_wounded={is_wounded=function(n) return n.wound end};function character_community(n) return n.group end; function log(...) end; function printf(...) end;\n'
        rt+='phrase_table={hello={}};local A={};local N={id=function() return 7 end,wound=false};\n'
        for i,c,w in rows:
            rt+=f'phrase_table.hello[{q(i)}]={{id={q(i)},name={q(i)},npc_community={{{q(c)}}},level={{"all"}},actor_community="not_set",once="always",wounded={q(w)},info={{}}}};\n'
        for c in sorted({i[1] for i in rows}):
            rt+=f'N.group={q(c)}; priority_table={{hello={{}}}};fill_priority_hello_table(A,N,"hello_dialog","1");local eligible=0;\n'
            for i,g,w in rows:
                passed=g==c and w=='false'; flag=str(passed).lower()
                rt+=f'assert(priority_table.hello[7][{q(i)}]=={2 if passed else -1});assert(precondition_hello_dialogs(N,A,"hello_dialog","1",{q(i)})=={flag});\n'
            chosen=next(i for i,g,w in rows if g==c and w=='false')
            rt+=f'action_hello_dialogs(N,A,"hello_dialog",{q(chosen)});assert(priority_table.hello[7].ignore_once==true);fill_priority_hello_table(A,N,"hello_dialog","1");\n'
        rt+="local order={}\n"
        for i,c,w in rows:
            rt+=f'order[#order+1]={{id={q(i)},name={q(i)},wounded={q(w)}}};\n'
        # Native construction captures raw live table enumeration order.
        # Force the exact chosen order here and check every original edge.
        rt+="phrase_table.hello=order;local built={};local D={}\n"
        rt+="""
function D:AddPhrase(text,id,parent,goodwill)
 local f={text=text,id=id,parent=parent,gw=goodwill,pre={},act={}}
 built[#built+1]=f
 function f:GetPhraseScript() return self end
 function f:AddPrecondition(s) self.pre[#self.pre+1]=s end
 function f:AddAction(s) self.act[#self.act+1]=s end
 return f
end
init_hello_dialogs(D)
assert(#built==56)
assert(built[1].id=="0" and built[1].parent=="" and built[2].id=="1" and built[2].parent=="0")
assert(built[2].act[1]=="dialog_manager.fill_priority_hello_table")
local counter=id_counter-36
local next=3
for _,row in ipairs(order) do
 local n=built[next]; next=next+1
 assert(n.id==row.id and n.parent=="1" and n.text==row.name and n.gw==-10000)
 assert(n.pre[1]=="dialog_manager.precondition_hello_dialogs" and n.act[1]=="dialog_manager.action_hello_dialogs")
 if row.wounded=="true" then
  assert(n.pre[2]=="dialogs.is_wounded")
  counter=counter+1; local med=built[next]; next=next+1
  assert(med.id==tostring(counter) and med.parent==row.id and med.text=="dm_wounded_medkit")
  assert(med.pre[1]=="dialogs.actor_have_medkit" and med.act[1]=="dialogs.transfer_medkit" and med.act[2]=="dialogs.break_dialog")
  counter=counter+1; local sorry=built[next]; next=next+1
  assert(sorry.id==tostring(counter) and sorry.parent==row.id and sorry.text=="dm_wounded_sorry" and sorry.act[1]=="dialogs.break_dialog")
  counter=counter+1
 else
  assert(n.pre[2]=="dialogs.is_not_wounded")
 end
end
assert(next==57 and counter==id_counter)
"""
        rt+=f'assert(id_counter=={serial+36})'
        code=corpus+rt.encode();L=vm.luaL_newstate()
        try:
            vm.luaL_openlibs(L);rc=vm.luaL_loadbufferx(L,code,len(code),b'=original_hello_oracle',None) or vm.lua_pcallk(L,0,0,0,0,None)
            assert not rc,vm.lua_tolstring(L,-1,None)
        finally:vm.lua_close(L)
        print('Private live Lua oracle: six factions, 30 nodes each, 180 stock eligibility/priority pairs, six real post-selection cache updates; 56 real initializer vertices and +36 live-counter contract')
print('STOCK_DYNAMIC_HELLO_SOURCE_OK: accepted native Begin, non-creating read, original bounded hello graph and isolated owner cache')
