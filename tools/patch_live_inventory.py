"""Optional matched native read-only inventory event observations, not authority."""
def edits(engine, prior):
    root=engine/'src/xrGame'; result={}
    for fname,signature,header in (
        ('Inventory.cpp','void CInventory::InvalidateState() throw()','#include "Inventory.h"'),
        ('InventoryOwner.cpp','void CInventoryOwner::set_money(u32 amount, bool bSendEvent)','#include "InventoryOwner.h"'),
        ('xrServer_process_event.cpp','void xrServer::Process_event(NET_Packet& P, ClientID sender)','#include "xrServer.h"'),
        ('Actor_Events.cpp','void CActor::OnEvent(NET_Packet& P, u16 type)','#include "Inventory.h"'),
        ('xrServer_process_event_ownership.cpp','void xrServer::Process_event_ownership(NET_Packet& P, ClientID sender, u32 time, u16 ID, BOOL bForced)','#include "xrServer.h"'),
        ('xrServer_process_event_reject.cpp','bool xrServer::Process_event_reject(\n    NET_Packet& P, const ClientID sender, const u32 time, const u16 id_parent, const u16 id_entity, bool send_message)','#include "xrServer.h"')):
        p=root/fname;data=prior.get(p,p.read_bytes());nl=b'\r\n' if b'\r\n' in data else b'\n'
        find=header.encode();start=(signature+'\n{').encode().replace(b'\n',nl)
        if data.count(find)!=1 or data.count(start)!=1:raise SystemExit('Unexpected live inventory observation context: '+fname)
        data=data.replace(find,find+nl+b'#include "live_inventory_events.hpp"',1)
        data=data.replace(start,start+nl+b'    oxrmp::live_inventory::Events::note();',1)
        result[p]=data
    return result
