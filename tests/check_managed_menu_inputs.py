#!/usr/bin/env python3
"""Read-only menu gate: edited endpoint invalidates preflight; explicit Join saves nickname."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
s=(root/'adapters/openxray16/coop_menu.hpp').read_text(encoding='utf-8-sig')
def section(a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(x,*items):
    start=0
    for item in items:
        start=x.index(item,start)+len(item)
assert 'bool checked_endpoint_current() const' in s,'live checked endpoint invalidation missing'
proof=section('bool checked_endpoint_current() const','void tick_probe()')
ordered(proof,'const auto* ip=ip_->GetText()','ip&&std::string_view(ip)=="127.0.0.1"','menu_session::parse(','cfg.port==probe_.observed_port()')
tick=section('void tick_probe()','void submit(')
ordered(tick,'if(!checked_endpoint_current())','stop_probe()','Result::changed','check_.tick(')
join=section('if(surface_&&from==surface_)','if(from==mode_)')
ordered(join,'const bool valid=','if(valid){','static_surface::native_managed_requested()&&!save_name(false)','return;','probe_.take_surface()','authorize_initial_pairing()','static_surface::queue(')
assert 'save_name(false)' not in section('void start_probe()','bool checked_endpoint_current() const')
assert 'static_surface::native_managed_requested()' in join
print('MANAGED_MENU_INPUTS_SOURCE_OK current exact checked endpoint and explicit guest nickname, no preflight side effect')
