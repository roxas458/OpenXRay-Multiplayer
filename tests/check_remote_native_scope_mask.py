#!/usr/bin/env python3
"""Read-only original CoP scope UI resource/lifecycle oracle; no game run."""
from pathlib import Path
import hashlib
import re
import sys
import zipfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[1]
ENGINE=Path(sys.argv[1])
def read(path):return (ROOT/path).read_text(encoding='utf-8')
def ordered(text,*needles):
    p=-1
    for s in needles:
        q=text.find(s,p+1)
        assert q>p,s
        p=q

mask=read('adapters/openxray16/remote_native_scope_mask.hpp')
ordered(mask,'XmlWitness ordinary_scope','XmlWitness widescreen_scope','XmlWitness texture_source',
        'digest_matches','checkpoint_digest::sha256(reader->pointer(),reader->length())',
        'bytes.find(\'\\0\')','xml.Set(bytes.c_str(),false)&&xml.GetRoot()&&!xml.IsErrored()')
ordered(mask,'bool installed_atlas','CUITextureMaster::FindItem(shared_str(id),loaded)',
        'source.GetNodesNum("",0,"file")','source.GetNodesNum(row,"texture")','++matches!=1',
        'std::string_view(loaded.file.c_str())!=file','same_rect(rect,loaded.rect)',
        'matches!=1||!FS.exist(path,"$game_textures$",loaded.file.c_str(),".dds")',
        'CUITextureMaster::InitTexture(shared_str(id)','shader->inited()',
        'shader->GetBaseTextureResolution(size)','same_rect(observed,rect)','rect.x2<=size.x','rect.y2<=size.y')
ordered(mask,'class ScopeMask final:public pureUIReset','std::unique_ptr<CUIWindow,Delete> root_',
        'void forget()','root_.reset()','bool current()','root_->GetChildNum()!=count_',
        'width_!=Device.dwWidth||height_!=Device.dwHeight','CUITextureMaster::FindItem(shared_str(ids_[i]),live)',
        'same_rect(crops_[i],live.rect)','same_rect(item->GetTextureRect(),crops_[i])','bool build()','!default_ui()',
        'scope.correct_file_name(UI_PATH_DEFAULT,"scopes.xml")','"scopes_16.xml"',
        'parse_original(scope,wide?widescreen_scope:ordinary_scope)','parse_original(atlas,texture_source)',
        'const unsigned count=wide?3u:1u',
        'scope.GetNodesNum("wpn_crosshair",0,"auto_static")!=count','installed_atlas(atlas,ids_[i],rects[i])',
        'CUIXmlInit::InitWindow(scope,"wpn_crosshair",0,candidate.get(),false)','candidate->GetChildNum()!=count',
        'smart_cast<CUIStatic*>(child)','!item->GetStretchTexture()','!item->GetShader()->inited()',
        'same_rect(item->GetTextureRect(),rects[i++])','root_=std::move(candidate)','Device.seqUIReset.Add(this)',
        '~ScopeMask(){clear();}','OnUIReset()override{forget();}',
        'clear()noexcept{forget();if(registered_){Device.seqUIReset.Remove(this)',
        'void disarm()noexcept{frame_.reset();}','prepare()','disarm();','if(root_&&!current())forget();',
        'if(!build()){retry_after_=now+std::chrono::seconds(1);return false;}','frame_=Device.dwFrame',
        'draw(bool current_local_hold)','*frame_!=Device.dwFrame||!current_local_hold||!g_bRendering||!current()','root_->Update();root_->Draw();frame_.reset()')
for forbidden in ['->OnZoomIn(', '->OnZoomOut(', '->SetZoomFactor(', '->Action(', 'F_entity_Create(', 'submit_checkpoint_']:
    assert forbidden not in mask,forbidden
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(scene,'ManagedActionPanel inventory_actions_;','remote_native_optic::ScopeMask scope_mask_',
        'input_.precision_held()','checkpoint_native_inventory_optic_view(*own)','installed_fov(*held,g_fov)',
        'installed_optic&&remote_native_optic::fixed_scope(*held)&&!scope_mask_.prepare())installed_optic.reset()',
        'apply_remote_prepared_camera(*source_.socket,*live_offer_,own->socket,*actual,installed_optic)')
ordered(scene,'void close(bool authority_lost=false)','scope_mask_.clear()','renderer_.camera_ready(false)','renderer_.finish_render()')
ordered(scene,'void OnFrame()override','scope_mask_.disarm()','if(closing_)return;','void OnRender()override',
        'render_frame_==Device.dwFrame','renderer_.finish_render()','scope_mask_.draw(input_.precision_held())','journal_.visible()')
ordered(scene,'void clear()noexcept','scope_mask_.clear()','persistent_.retire()','renderer_.finish_render()','camera_scene_.clear()','renderer_.clear()')
assert '#include "remote_native_scope_mask.hpp"' in read('adapters/openxray16/static_surface_native.inc')
assert "'remote_native_scope_mask.hpp'" in read('tools/patch_openxray.py')
weapon=(ENGINE/'src/xrGame/Weapon.cpp').read_text(encoding='utf-8')
ordered(weapon,'static class CUIWpnScopeXmlManager : public pureUIReset','m_xml.Load(CONFIG_PATH, UI_PATH, UI_PATH_DEFAULT, "scopes.xml")',
        'void CWeapon::LoadScope','CUIXmlInit::InitWindow(*pWpnScopeXml, section.c_str(), 0, m_UIScope)',
        'void CWeapon::render_item_ui()','ZoomTexture()->Update();','ZoomTexture()->Draw();')
ui=(ENGINE/'src/xrUICore/XML/UIXmlInitBase.cpp').read_text(encoding='utf-8')
ordered(ui,'bool CUIXmlInitBase::InitWindow','InitAutoStaticGroup(xml_doc, path, index, pWnd)',
        'void CUIXmlInitBase::InitAutoStaticGroup','xr_new<CUIStatic>(buff)','InitStatic(xml_doc, "auto_static", cnt_static, pUIStatic)',
        'pUIStatic->SetAutoDelete(true)','pParentWnd->AttachChild(pUIStatic)')
print('REMOTE_NATIVE_SCOPE_MASK_SOURCE_OK exact original normal/wide local mounted stock UI and current alias/shader proof, actual stock UI children/Draw, one current native scene frame; no gameplay authority')

# Optional user-provided original archive oracle, read only. The archive is
# NOT a repository input or runtime dependency and no XML/textures are copied.
if len(sys.argv)>2:
    with zipfile.ZipFile(sys.argv[2]) as z:
        for path,kind,count in [('scopes.xml','ordinary_scope',1),('scopes_16.xml','widescreen_scope',3),('textures_descr/ui_ingame.xml','texture_source',None)]:
            b=z.read('configs/ui/'+path)
            line=re.search(r'XmlWitness '+kind+r'\{[^\n]*?,(\d+),\s*"([a-f0-9]+)"',mask)
            assert line and len(b)==int(line[1]) and hashlib.sha256(b).hexdigest()==line[2]
            tree=ET.fromstring(b)
            ids=['wpn_crosshair','wpn_crosshair_add_l','wpn_crosshair_add_r']
            if count:
                rows=tree.find('wpn_crosshair').findall('auto_static')
                assert len(rows)==count
                assert [r.findtext('texture') for r in rows]==ids[:count]
            else:
                for name in ids:
                    assert sum(1 for f in tree if f.get('name')=='wpn\\wpn_crosshair' for t in f if t.get('id')==name)==1
        print('PRIVATE_COP_SCOPE_RESOURCE_WITNESSES_OK 3/3 exact original mounted resource shapes; archive bytes not copied')
