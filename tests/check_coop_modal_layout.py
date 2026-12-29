#!/usr/bin/env python3
"""Read-only source geometry oracle for original native title modal.
No compiler, game assets, build or driver required. The C++ header also
contains constexpr overlap/bounds assertions checked by the next build.
"""
from pathlib import Path
import sys, re
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16';engine=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
s=(a/'coop_menu_layout.hpp').read_text();menu=(a/'coop_menu.hpp').read_text(encoding='utf-8-sig');widgets=(a/'coop_menu_widgets.hpp').read_text()
# Evaluate the actual numeric row offsets from the C++ layout, rather than
# copying the old positions into another unrelated UI implementation.
match=lambda pat: re.search(pat,s).groups()
number=lambda t: float(t.rstrip('f'))
bw,bh=map(number,match(r'base_w=(\d+\.f),base_h=(\d+\.f)'))
lo,hi=map(number,match(r'k=clamp\(aspect,(\.?\d+f),(\d+\.f)\)'))
# C++ clamp min .78f: regex accepts leading dot.
pw=number(match(r'panel_width=(\d+\.f)\*k')[0])
py,ph=map(number,match(r'g.panel=\{x,(\d+),panel_width,(\d+)'))
pad=number(match(r'left=x\+(\d+\.f)\*k')[0]);gap=number(match(r'g.gap=(\d+\.f)\*k')[0]);start=number(match(r'float y=(\d+)')[0])
settings_h=number(match(r'if\(settings\)\{g.shared=g.split\(row\(y,(\d+)\)')[0]);settings_step=number(match(r'g.mode=g.split\(row\(y,\d+\),1,2\);y\+=(\d+)')[0]);frac=number(match(r'right_width=w\*(\.\d+f)')[0]);
rows={k:(number(y),number(h)) for k,y,h in re.findall(r'g\.(title|subtitle|actions|latency|keys)=row\((\d+),(\d+)\)',s)}
assert set(rows)=={'title','subtitle','actions','latency','keys'}
seq=[]
for pat,names in [(r'g.ip_label=\{left,y,left_width,(\d+)\};g.port_label=\{right_x,y,right_width,\d+\};y\+=(\d+)',('ip_label','port_label')),
                  (r'g.ip=\{left,y,left_width,(\d+)\};g.port=\{right_x,y,right_width,\d+\};y\+=(\d+)',('ip','port')),
                  (r'g.nick_label=\{left,y,left_width,(\d+)\};y\+=(\d+)',('nick_label',)),
                  (r'g.nick=\{left,y,left_width,(\d+)\};g.apply=\{right_x,y,right_width,\d+\};y\+=(\d+)',('nick','apply'))]:
    seq.append((names,*map(number,match(pat))))
for name in ('nick_hint','world','aux','map','help','status','admission','admission_buttons'):
    h,step=map(number,match(r'g\.'+name+r'=row\(y,(\d+)\);y\+=(\d+)'));seq.append(((name,),h,step))
def geometry(screen,settings,aux,admission):
    width,height=screen;k=max(lo,min(hi,height*bw/(width*bh)));panel_width=pw*k;x=(bw-panel_width)/2
    panel=(x,py,panel_width,ph);left=x+pad*k;w=panel_width-2*pad*k;g=gap*k
    right_width=w*frac;left_width=w-right_width-g;right_x=left+left_width+g
    cell={n:(left,y,w,h) for n,(y,h) in rows.items()};y=start
    def split(row,i,count):
        x,y,w,h=row;cw=(w-g*(count-1))/count;return (x+(cw+g)*i,y,cw,h)
    if settings:
        row=(left,y,w,settings_h);cell['shared']=split(row,0,2);cell['mode']=split(row,1,2);y+=settings_step
    for names,h,step in seq:
        n=names[0]
        if n=='aux' and not aux or n.startswith('admission') and not admission:continue
        cell[n]=(left,y,left_width if n in ('ip_label','ip','nick_label','nick') else w,h)
        if len(names)==2:cell[names[1]]=(right_x,y,right_width,h)
        y+=step
    if not settings and not admission:
        x,y,w,h=panel;panel=(x,y+50,w,h-100)
        for n in ('actions','latency','keys'):
            x,y,w,h=cell[n];cell[n]=(x,y-100,w,h)
        for n,(x,y,w,h) in list(cell.items()):cell[n]=(x,y+50,w,h)
    return panel,cell,split

def contained(rect,box):
    x,y,w,h=rect;bx,by,bw,bh=box;return w>0 and h>0 and x>=bx-.001 and y>=by-.001 and x+w<=bx+bw+.001 and y+h<=by+bh+.001

def overlap(a,b):
    x,y,w,h=a;X,Y,W,H=b;return x<X+W-.001 and X<x+w-.001 and y<Y+H-.001 and Y<y+h-.001

for screen in ((794,596),(640,480),(1024,768),(1280,720),(1920,1080),(2560,1080),(3440,1440)):
    for settings,aux,admission in ((False,False,False),(False,True,False),(False,True,True),(True,False,False),(True,True,False)):
        panel,cells,split=geometry(screen,settings,aux,admission);assert contained(panel,(0,0,bw,bh))
        for n,A in cells.items():
            assert contained(A,panel),(screen,n,A,panel)
            for m,B in cells.items():
                assert n==m or not overlap(A,B),(screen,n,m,A,B)
        for n in ('actions','aux','admission_buttons'):
            if n not in cells:continue
            for count in (1,2,3):
                bs=[split(cells[n],i,count) for i in range(count)];assert all(contained(b,cells[n]) for b in bs)
                assert all(not overlap(a,b) for i,a in enumerate(bs) for b in bs[i+1:])
                assert min(b[2]*screen[0]/bw for b in bs)>100 # narrowest actual click target
        assert cells['status'][3]*screen[1]/bh>=35 # wrapping has room at 640x480, not one clipped line
        assert cells['help'][3]*screen[1]/bh>=32
print('COOP_MODAL_GEOMETRY_OK 794x596, min 640x480 through ultrawide; create/join/continue/settings/probe/approval rows and full-width footer non-overlap')
for token in ('#include "coop_menu_widgets.hpp"','layout::geometry(float(Device.dwWidth),float(Device.dwHeight)','place(world_assets_,g.world)','place(map_assets_,g.map)','place(help_,g.help)','place(status_,g.status)','g.admission_buttons','primary[actions++]=back_','place(primary[n],g.split(g.actions,n,actions))','if(remote_panel_){layout_controls();return;}','SDL_GetModState()&KMOD_SHIFT','remote_button_->IsShown()&&remote_button_->IsEnabled()','underlying->Show(false)','underlying->Show(root_shown);underlying->Enable(root_enabled)'):
    assert token in menu,token
for token in ('ClipMenuCell','UI().PushScissor(r)','UI().PopScissor()','MenuTextFit','lines->ParseText(true)','lines->GetVisibleHeight()','fonts.pFontLetterica16Russian','MenuButton final','MenuEdit final','CUIStatic::DrawTexture()','hud" DELIMITER "crosshair'):
    assert token in widgets,token
assert 'SetTextComplexMode(true)' in menu and 'SetColoringMode(false)' in menu
core=engine/'src/xrUICore'
assert 'm_pFont->OnRender();' in (core/'Lines/UILines.cpp').read_text()
assert 'void CUI3tButton::SetWidth(float width)' in (core/'Buttons/UI3tButton.cpp').read_text()
assert 'void CUIEditBox::InitCustomEdit(Fvector2 pos, Fvector2 size)' in (core/'EditBox/UIEditBox.cpp').read_text()
print('COOP_MODAL_WIDGETS_OK actual pinned stock wrapping+scissor/font flush, resizeable edit frames, visible native buttons and restored original menu')
