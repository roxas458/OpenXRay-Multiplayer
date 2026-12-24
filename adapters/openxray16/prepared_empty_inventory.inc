// Actual stock CInventoryOwner private methods for Prepared's exact
// quarantined native actor only. No ordinary engine owner reload or callback.
// This binds an EMPTY resource, never an item or live inventory authority.
bool CInventoryOwner::OXRMP_PreparedEmptyInventory(const CInventoryOwner* expected) const noexcept
{
    const auto* i=m_inventory;
    if(!i||i->m_pOwner!=expected||i->FirstSlot()!=KNIFE_SLOT||i->LastSlot()<i->FirstSlot()||i->LastSlot()>64||
       i->m_slots.size()!=std::size_t(i->LastSlot())+1u||i->m_blocked_slots.size()!=i->m_slots.size()||
       i->GetActiveSlot()!=NO_ACTIVE_SLOT||i->GetNextActiveSlot()!=NO_ACTIVE_SLOT||i->GetPrevActiveSlot()!=NO_ACTIVE_SLOT||
       !i->m_all.empty()||!i->m_ruck.empty()||!i->m_belt.empty()||!i->m_activ_last_items.empty()||
       !i->m_available_grenade_types.empty()||i->m_isActivatingNextGrenade||!i->m_next_items_exceptions.empty()||
       i->m_next_item_iteration_time||i->m_drop_last_frame)return false;
    for(const auto& slot:i->m_slots)if(slot.m_pIItem)return false;
    for(const auto blocked:i->m_blocked_slots)if(blocked)return false;
    return true;
}
bool CInventoryOwner::OXRMP_BindPreparedEmptyInventory() noexcept
{
    if(!OXRMP_PreparedEmptyInventory(nullptr))return false;
    m_inventory->m_pOwner=this;
    return true;
}
bool CInventoryOwner::OXRMP_PreparedEmptyInventoryOwned() const noexcept
{
    return OXRMP_PreparedEmptyInventory(this);
}
bool CInventoryOwner::OXRMP_ReleasePreparedEmptyInventory() noexcept
{
    if(!OXRMP_PreparedEmptyInventory(this))return false;
    m_inventory->m_pOwner=nullptr;
    return true;
}
