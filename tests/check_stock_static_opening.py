"""Static original multi-reply NPC greetings, actual engine APIs and optional private profile topology."""
import argparse,collections,re,zipfile,xml.etree.ElementTree as ET
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('engine',type=Path);p.add_argument('--private-input',type=Path);args=p.parse_args()
root=Path(__file__).resolve().parents[1]
a=root/'adapters/openxray16'
def source(name):return (a/name).read_text(encoding='utf-8')
g=source('stock_dialogue_graph.hpp');native=source('typed_stock_native.inc')
r=source('stock_faction_dialogue_rules.hpp');f=source('stock_faction_dialogue_native.hpp')
assert 'return r.duty&&id==duty_start' in r and 'r.test==Test::enemy&&phrase=="11"' in r
assert 'r.test==Test::neutral&&phrase=="12"' in r and 'r.test==Test::friend_&&phrase=="13"' in r
assert 'allows_start(*rule,topic_id,phrase)' in f and 'detail::observed(canonical,*npc,rule->duty)!=before' in f
assert 'duty_opening_shape(g)' in g and '!member&&faction&&stock_faction_dialogue::allows_start' in g
assert 'ids.size()>=8' in g and 'child->text.empty()||!child->next.empty()||info_effect(*child)' in g
assert 'std::optional<sd::StaticOpening> opening_variants' in native and 'if(simple_opening()!=registry_opening)return {}' in native
assert 'actual.get_sd()->m_PhraseGraph.vertex(chosen->id.c_str())' in native
assert 'std::sort(candidates.begin(),candidates.end(),[](const CPhrase* left,const CPhrase* right)' in native
assert 'v->data()->GoodwillLevel()!=-10000' in native and 'const auto line=line_for(*node)' in native
assert 'relation_state&&*relation_state!=state' in native
assert 'stock_faction_dialogue::review(GEnv.ScriptEngine->lua(),callback,graph->id,phrase,*g_actor,*npc)' in native
part=native.split('const auto materialize_static_opening=',1)[1]
assert part.index('!live_begin()')<part.index('if(selected_static_opening)return true')<part.index('Random.randI(1)')<part.index('Random.randI(0,static_cast<int>(static_variants->lines.size()))')
preview=part.split('if(static_variants){',1)[1]
assert preview.index('!native_guest_dialogue::valid(preview)')<preview.index('!materialize_static_opening()')<preview.index('stock_farewell::review')
last=preview.rsplit('if(static_variants){',1)[1]
assert last.index('!native_guest_dialogue::valid(preview)')<last.index('!materialize_static_opening()')
game=args.engine/'src/xrGame'
assert 'using PHRASE_VECTOR = xr_vector<CPhrase*>;' in (game/'PhraseDialog.h').read_text()
assert 'int GoodwillLevel() const' in (game/'Phrase.h').read_text()
stock=(game/'AI_PhraseDialogManager.cpp').read_text()
assert 'phrases[Random.randI(0, phrases.size())]' in stock
assert 'return phrase1->GoodwillLevel() > phrase2->GoodwillLevel();' in (game/'PhraseDialog.cpp').read_text()
assert 'PhraseList()[Random.randI(m_pCurrentDialog->PhraseList().size())]' in (game/'ui/UITalkWnd.cpp').read_text()
if args.private_input:
    with zipfile.ZipFile(args.private_input/'configs.zip') as archive:
        references=collections.Counter()
        for path in archive.namelist():
            if re.fullmatch(r'configs/gameplay/character_desc_[a-z0-9]+\.xml',path):
                references.update(x.decode('ascii') for x in re.findall(rb'<start_dialog>([^<]+)',archive.read(path)))
        originals={}
        for path in archive.namelist():
            if not re.fullmatch(r'configs/gameplay/dialogs(?:_[a-z0-9]+)?\.xml',path):continue
            for raw in re.findall(rb'<dialog\b[^>]*>.*?</dialog>',archive.read(path),re.S):
                name=re.search(rb'\bid="([^"]+)"',raw)
                if name and name[1].decode('ascii') in references:
                    originals[name[1].decode('ascii')]=ET.fromstring(raw.decode('cp1251'))
        allowed_variants={}
        for name,d in originals.items():
            if any(d.findall('.//'+tag) for tag in ('action','give_info','disable_info','script_text','goodwill','is_final')):continue
            nodes={v.get('id'):v for v in d.findall('phrase_list/phrase')}
            if '0' not in nodes:continue
            eligible_pre=[v.text for v in d.findall('.//precondition')]
            if any(v not in ('dialogs.level_pripyat','dialogs.not_level_pripyat') for v in eligible_pre):continue
            seen={};groups=[]
            def walk(k,member=False):
                if k in seen:return seen[k]==member
                if k not in nodes:return False
                seen[k]=member;v=nodes[k];spoken=bool(v.findtext('text'));children=[x.text for x in v.findall('next')]
                if spoken:return not member and not children
                if not children:return False
                if len(children)>1 and all(nodes[x].findtext('text') and not nodes[x].findall('next') for x in children):
                    groups.append(len(children))
                return all(walk(child,not member) for child in children)
            if walk('0') and set(seen)==set(nodes) and groups and max(groups)<=8:
                allowed_variants[name]=references[name]
        expected={'jup_a6_freedom_leader_start_dialog','jup_a6_stalker_barmen_start_dialog','jup_b47_merc_guards_start',
                  'jup_b16_biochemist_oasis_start','jup_a12_bandit_chief_dialog','jup_b1_stalkers_about_tunnel_dialog',
                  'pri_a15_sokolov_start_dialog','zat_b38_stalker_cop_start_dialog','zat_b7_bandit_boss_sultan_start_dialog'}
        assert expected<=allowed_variants.keys(),allowed_variants
        duty=originals['jup_a6_duty_leader_start_dialog']
        nodes={v.get('id'):v for v in duty.findall('phrase_list/phrase')}
        assert set(nodes)=={'0','1','11','12','13'}
        assert [x.text for x in nodes['1'].findall('next')]==['11','12','13']
        for key,condition in (('11','enemies'),('12','neutral'),('13','friend')):
            assert nodes[key].findtext('precondition')=='dialogs_jupiter.jup_b4_is_actor_'+condition+'_to_dolg'
        print('PRIVATE_COP_STATIC_OPENING_OK',len(allowed_variants),'pure multi-reply source families',sum(allowed_variants.values()),'actual profile references; exact Duty relation starter. Not runtime coverage.')
print('STATIC_OPENING_SOURCE_OK pure terminal variants, actual native edge order, authenticated once-only presentation')
