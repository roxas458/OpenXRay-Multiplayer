"""Original CoP public script-derived supplies: exact read-only witness and private receipt."""
from pathlib import Path
import argparse,zipfile,hashlib,re
p=argparse.ArgumentParser()
p.add_argument('--engine',type=Path,required=True)
p.add_argument('--scripts',type=Path)
a=p.parse_args()
r=Path(__file__).resolve().parents[1]
src=r/'adapters/openxray16'
def read(path):return (src/path).read_text()
def ordered(text,*needles):
    at=0
    for needle in needles:
        i=text.find(needle,at);assert i>=0,needle;at=i+len(needle)
script=read('cop_world_supply_script.hpp')
ordered(script,'struct Pin', 'se_item.script','story_objects.script','treasure_manager.script','_g.script',
        'int write_dump', 'lua_dump(vm,write_dump', 'raw.data[p++]!=captures','after_code+captures*2',
        'installed()noexcept','FS.GetFileDesc(file)','desc->size_real!=pin.length','in.p->length()!=pin.length',
        'digest!=pin.stamp','crypto::xr_sha1::calculate','source[n].assign','constexpr Slice slices[]',
        'luaL_loadbuffer(scratch.vm','lua_pcall(scratch.vm,0,1,0)','code(scratch.vm,1,item.captures)')
ordered(script,'bool member(', 'lua_getfenv(vm,userdata)', 'raw_member(vm,own,key)',
        'bool original(', 'expected.prototypes[which]', 'bool environment(', 'lua_rawequal',
        'bool resolve(', 'raw_member(vm,env,key)', '"__index"', 'lua_rawequal',
        'bool original_unregister(', 'crep()->bases().size()!=1', 'cse_alife_item',
        'member(vm,userdata,"on_unregister")', 'original(vm,fn,expected,0)',
        'environment(vm,fn,"se_item")','lua_touserdata(vm,-1)!=base',
        'is_luabind_function(vm,-1)', 'original(vm,unregister,expected,1)',
        'environment(vm,unregister,nullptr)','resolve(vm,unregister,"story_objects")')
ordered(script,'original_unregister(vm,lua_gettop(vm),*out->expected)',
        'original(vm,getter,*out->expected,3)','environment(vm,getter,"story_objects")',
        'lua_getupvalue(vm,getter,1)','"story_obj_registry"','lua_getupvalue(vm,getter,2)',
        'member(vm,registry,"unregister_by_id")','original(vm,method,*out->expected,2)',
        'environment(vm,method,"story_objects")','out->ordinary=true',
        'const auto expected=installed();if(!expected)return false','lua_cpcall(vm,inspect')

ordered(script,'lua_rawget(vm,table)','__luabind_classrep','get_instance(vm,index)','cls==expected','get_class_type()==luabind::detail::class_rep::lua_class','lua_getfenv(vm,userdata)','"secret_item"','luabind::get_back_reference(vm,out->entity)','no_secret(vm,lua_gettop(vm))','"get_story_objects_registry"','lua_getupvalue(vm,getter,1)','"story_obj_registry"','lua_getupvalue(vm,getter,2)','"story_id_by_id"','lua_pushinteger(vm,id)','lua_rawget(vm,-2)','!lua_isnil(vm,-1)','"id_by_story_id"','lua_next(vm,by_story)','row==id','out->ordinary=true','lua_gethook(vm)','lua_cpcall(vm,inspect','lua_settop(vm,top)')
assert 'lua_call(' not in script and 'lua_gettable(' not in script
ground=read('ground_loot_native.inc')
ordered(ground,'bool exact_cop_food(','entity.m_tClassID!=recipe.cls','pSettings->line_exist(recipe.section,"story_id")','entity.m_ini_string.size()','entity.m_ini_file&&!entity.m_ini_file->sections().empty()','supply.IsQuestItem()','cop_supply::ordinary(entity)','begin_pickup(CActor&','bag.alive()','pickup::journal().blocked()','NativeSupply::cop_food&&typeid(*e)!=typeid(CSE_ALifeItem)','exact_cop_food(*obj,*kit,*e,*recipe)','geom::visible','if(selected||list.net_Find(obj->ID())!=obj)return {};','if(!selected||!entity)return {};','pickup::Key source','exact_cop_food(*selected,*item,*entity,*recipe)','if(!cop_box::no_treasure(selected->ID()))return {};','#else','return {}; // No installed treasure-registry witness.','#endif','pickup::journal().begin(source,*placement','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)')
bag=read('managed_stock_ruck.hpp')
ordered(bag,'can_pickup(const personal::State&','NativeSupply::private_recipe(kind)','Unit trial{kind','unit_ok(trial,false)','grant_removed_supply(','!key.bag.same(identity_.mark())','world_pickup::journal().claim(key,identity_.mark()','NativeSupply::private_recipe(key.kind)','create_local(*recipe)','entity.owner=&client_','entity.ID_Parent=se_.ID','capture(exact)')
provider=read('managed_medkit_registry.inc')
ordered(provider,'managed_expanded_box_mask(','NativeSupply::private_recipe','managed_extended_drop_ready(','NativeSupply::config','managed_supply_caps(','caps&=~na::drop_medkit_cap','caps&=~na::drop_bandage_cap','set_native_guest_extended_supply_host(lease,mask,managed_extended_drop_ready','na::extended_drop(verb)&&!managed_extended_drop_ready','!resident_inventory::NativeSupply::config(kind)')
net=(r/'net/src/native_guest_action_endpoint.inc').read_text()
ordered(net,'set_native_guest_extended_supply_host(','lease.same_lifetime(lease)','a.extended_drop_ready=false','native_guest_role_current(lease)','a.extended_drop_ready=allow_drop','na::extended_drop(a.pending->verb)&&!a.extended_drop_ready')
assert 'if(a.extended_drop_ready&&(action_shared_single_current(peer,p,now)||action_ground_current(peer,p,now)))caps|=na::drop_extended_cap' in (r/'net/src/native_guest_action_impl.inc').read_text()
stock=a.engine/'src'
assert 'object->on_unregister();' in (stock/'xrGame/alife_simulator_base2.cpp').read_text()
assert 'if (!m_ini_file)' in (stock/'xrServerEntities/xrServer_Object_Base.cpp').read_text()
assert 'Root const& sections() const' in (stock/'xrCore/xr_ini.h').read_text()
if a.scripts:
    with zipfile.ZipFile(a.scripts) as z:
        for name,length,stamp,hexbytes in re.findall(r'\{"([^"]+\.script)",(\d+),UINT64_C\(0x([0-9a-f]+)\),\{\{([^}]+)\}\}\}',script):
            data=z.read('scripts/'+name);digest=14695981039346656037
            for byte in data:digest=((digest^byte)*1099511628211)&((1<<64)-1)
            assert len(data)==int(length) and digest==int(stamp,16)
            assert hashlib.sha1(data).digest()==bytes(int(x,16) for x in hexbytes.split(','))
        assert len(re.findall(r'UINT64_C\(0x[0-9a-f]+\)',script))==4
        for name,begin,end,signature in [('se_item',12957,13040,b'function se_eatable:on_unregister()'),
                ('_g',21474,21549,b'function unregister_story_object_by_id(obj_id)'),
                ('story_objects',1091,1248,b'function story_objects_registry:unregister_by_id(obj_id)'),
                ('story_objects',2583,2707,b'function get_story_objects_registry()')]:
            data=z.read('scripts/'+name+'.script')
            assert data[begin-len(signature):begin]==signature and data[begin:end].endswith(b'end')
        eat=z.read('scripts/se_item.script').decode('cp1251')
        story=z.read('scripts/story_objects.script').decode('cp1251')
        treasure=z.read('scripts/treasure_manager.script').decode('cp1251')
    ordered(eat,'class "se_eatable"','self.secret_item = false','function se_eatable:on_register()','story_objects.check_spawn_ini_for_story_id(self)','self.secret_item = treasure_manager.get_treasure_manager():register_item(self)','function se_eatable:on_unregister()','unregister_story_object_by_id(self.id)','cse_alife_item.on_unregister(self)')
    ordered(story,'local story_obj_registry = nil','class "story_objects_registry"','self.id_by_story_id = {}','self.story_id_by_id = {}','function get_story_objects_registry()','return story_obj_registry','spawn_ini:section_exist("story_object")')
    ordered(treasure,'function CTreasureManager:register_item(se_obj)','spawn_ini:section_exist("secret")')
    print('Private original CoP lifecycle matched; archives were not copied.')
print('COP_GROUND_SUPPLY_SOURCE_OK real public script instance, stock unregister, exact owner-specific private credit; no alias promotion or quest/secret acquisition')
