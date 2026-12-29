"""General stock Lua story contact proof; optional private original CoP topology."""
from pathlib import Path
import collections,hashlib,re,sys,zipfile,xml.etree.ElementTree as ET
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
pure=read('adapters/openxray16/stock_registered_contact.hpp')
native=read('adapters/openxray16/stock_registered_contact_native.hpp')
scope=read('adapters/openxray16/typed_stock_quest.hpp')
route=read('adapters/openxray16/typed_stock_native.inc')
wire=read('core/include/oxrmp/script_dialogue_person.hpp')
net=read('net/src/native_guest_dialogue_impl.inc')
ordered(pure,'bytes.size()>65536','line=trim(line.substr(0,line.find','if(out.section)return {}','name=="story_id"','name=="character_profile"','if(*field||!key(value))return {}','if(alias&&profile)')
assert 'for(const auto part:{section,alias,profile,specific})' in pure
ordered(native,'const auto* desc=FS.GetFileDesc(file)','desc->size_real!=pin.pin.size','cop::matches(pin.pin,bytes','return scan(bytes,section)')
ordered(native,'typeid(npc)!=typeid(CAI_Stalker)','stock.m_story_id!=INVALID_STORY_ID',
        'Level().Objects.net_Find(npc.ID())!=&npc','Level().Server->ID_to_entity(npc.ID())!=&stock',
        'ai().alife().objects().object(stock.ID,true)!=&stock','for(const auto& file:spawn_pins)',
        'if(++matched!=1||!source->authored)return {}','profile_pin.name,profile_pin.pin','for(const auto& file:specific_pins)',
        'pSettings->r_string(section,"story_id")','owner.CharacterInfo().Profile()','authored->alias!=alias',
        'stock.m_sCharacterProfile!=profile','stock.m_SpecificCharacter!=specific','managed_relation::row<CCharacterInfo>(profile)',
        'managed_relation::row<CSpecificCharacter>(specific)','fixed_count','if(fixed_count)',
        'chosen->_xml->ReadAttribInt(c,"no_random",0)==1','xr_stricmp(pclass,cclass)!=0',
        'registry::observe_registered_pair(GEnv.ScriptEngine->lua(),authored->alias.c_str(),npc.ID(),true)',
        'stamp(section.c_str(),authored->alias,authored->profile,specific.c_str())')
assert 'return stock.specific_character(' not in native and 'lua_pcall' not in native
ordered(route,'std::optional<Contact> contact(','HostAgentSource::bind(*g_actor)','source->birth(*npc,true)',
        'state.agents.same_birth(npc->ID(),birth)','tfGetRelationType(&a)','geom::visible','script_read_window(s)',
        'ray.O!=npc','registered_story_person(*npc,*owner)','stock_registered_contact::review(*npc,*owner,*ns)',
        'script_dialogue::Person::registered,*exact')
assert 'script_dialogue::is_generic(s.script)==bool(s.registry_identity)' in scope and 'a.registry_identity==b.registry_identity' in scope
assert 'none, kovalsky, vano, beard, registered' in wire
assert 'numeric==UINT32_MAX?(rule(p)!=nullptr||is_generic(p)):p==Person::none' in wire
assert 'script_dialogue::is_generic(contact.script)' in net and 'a->kind==AgentKind::stalker&&a->section' in net
assert 'agent_roster_host.complete' in net and 'native_guest_dialogue::valid(contact)' in net
assert "'stock_registered_contact.hpp','stock_registered_contact_native.hpp'" in read('tools/patch_openxray.py')
fixture=read('tests/typed_stock_quest.cpp')
assert 'registry::stamp("npc_a","alias_b"' in fixture and '!tq::same_scope(registered,remapped)' in fixture
# Private check never copies or publishes any original bytes; prints only counts.
if '--private-input' in sys.argv:
    data=Path(sys.argv[sys.argv.index('--private-input')+1])
    with zipfile.ZipFile(data/'configs.zip') as archive:
        pins=re.findall(r'\{"((?:creatures|gameplay)\\\\[^"]+)",\{(\d+),\{\{([0-9a-fx,]+)\}\},UINT64_C\(0x([0-9a-f]+)\)\}\}', native)
        assert len(pins)==13
        for path,size,sha,fnv in pins:
            content=archive.read('configs/'+path.replace('\\\\','/'))
            assert len(content)==int(size) and hashlib.sha1(content).digest()==bytes(int(v,16) for v in sha.split(','))
            h=14695981039346656037
            for v in content:h=((h^v)*1099511628211)&((1<<64)-1)
            assert h==int(fnv,16)
        # Original named profiles use classes; prove catalogue coverage on
        # actual regional sections. Count likely authored candidates, never
        # claim each one online, reachable, or has supported dialogue.
        profile=ET.fromstring(archive.read('configs/gameplay/npc_profile.xml').decode('utf-8-sig'))
        profiles={n.get('id'):n for n in profile}
        classes=set()
        for path,_,_,_ in pins:
            if 'character_desc_' not in path:continue
            for attrs,body in re.findall(rb'<specific_character\s+([^>]+)>(.*?)</specific_character\s*>',archive.read('configs/'+path.replace('\\\\','/')),re.S):
                cls=re.search(rb'<class>([^<]+)</class>',body)
                if cls and not re.search(rb'\bno_random\s*=\s*["\']1["\']',attrs):
                    classes.add(cls.group(1).decode('ascii','ignore').lower().strip())
        count=distinct=0
        for path,_,_,_ in pins:
            if not path.startswith('creatures'):continue
            for section,body in re.findall(rb'^\[([^\]]+)\][^\n]*\n(.*?)(?=^\[|\Z)',archive.read('configs/'+path.replace('\\\\','/')),re.M|re.S):
                fields={key.decode():value.decode('ascii','ignore').strip() for key,value in re.findall(rb'^\s*(story_id|character_profile)\s*=\s*([^;\r\n]+)',body,re.M)}
                if len(fields)!=2 or fields['character_profile'] not in profiles:continue
                pr=profiles[fields['character_profile']]
                if pr.findtext('specific_character') or pr.findtext('class','').lower().strip() in classes:
                    count+=1;distinct+=section.decode('ascii','ignore').strip()!=fields['story_id']
        assert count>=150 and distinct>=15
        print(f'private byte pins verified; {count} authored profile candidates, {distinct} aliases differ from section')
print('GENERIC_REGISTERED_CONTACT_SOURCE_OK: exact live birth, original mounted alias/profile/CDSE, unique registry pair and scoped identity; no wire alias')
