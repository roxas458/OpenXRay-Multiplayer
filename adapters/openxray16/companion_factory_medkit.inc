// Inside the isolated RegistryLab only; no native frontend, transfer event,
// production class registration, externally supplied item section or item ID.
private:
    static bool medkit_config(){
        constexpr auto sec="medkit";
        if(!pSettings||!pSettings->section_exist(sec)||pSettings->line_count(sec)!=3)return false;
        const auto key=[](const char* k,const char* val){
            if(!pSettings->line_exist("medkit",k))return false;
            const auto v=pSettings->r_string("medkit",k);return v&&!xr_strcmp(v,val);};
        // Actual pinned class mapping: CLSID_IITEM_MEDKIT -> CMedkit / CSE_ALifeItem.
        // No custom_data, script_binding, task relation, upgrade or generic raw section.
        return key("class","II_MEDKI")&&key("inv_weight","0.3")&&key("cost","150");
    }
    static bool ordinary(const CSE_ALifeItem& obj){
        return typeid(obj)==typeid(CSE_ALifeItem)&&obj.s_name.c_str()&&!xr_strcmp(obj.s_name.c_str(),"medkit")&&
            obj.m_tClassID==xray::make_clsid("II_MEDKI")&&obj.m_self==&obj&&obj.m_fCondition==1.f&&
            obj.m_fMass==0.3f&&obj.m_dwCost==150&&obj.m_upgrades.empty()&&!obj.m_ini_file&&
            (!obj.m_ini_string.c_str()||!*obj.m_ini_string.c_str())&&obj.client_data.empty()&&
            !obj.m_alife_simulator&&!obj.m_bOnline&&obj.m_story_id==INVALID_STORY_ID&&
            obj.m_spawn_story_id==INVALID_SPAWN_STORY_ID&&obj.m_tSpawnID==ALife::_SPAWN_ID(-1)&&
            obj.ID_Phantom==u16(-1)&&!obj.RespawnTime&&obj.children.empty()&&
            !obj.s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&!obj.s_flags.is(M_SPAWN_OBJECT_LOCAL)&&
            !obj.s_flags.is(M_SPAWN_OBJECT_PHANTOM);
    }
    bool chain_ok(const CSE_Abstract& parent,const std::optional<Child>& child,bool guest){
        if(!child)return parent.children.empty();
        auto* obj=child->item;
        return obj&&child->birth&&child->possession&&child->id!=parent.ID&&parent.children.size()==1&&parent.children.front()==child->id&&
            ID_to_entity(child->id)==obj&&obj->ID==child->id&&obj->ID_Parent==parent.ID&&
            obj->owner==&local_&&ordinary(*obj)&&obj->can_save()==!guest&&
            !!obj->m_flags.is(obj->flCanSave)==!guest&&obj->m_bDirectControl==!guest&&obj->m_bALifeControl==!guest;
    }
    bool attach_kit(CSE_Abstract& parent,std::optional<Child>& child,bool guest){
        if(stamp_==UINT64_MAX||child||!parent.children.empty()||!medkit_config()||ID_to_entity(parent.ID)!=&parent||parent.owner!=&local_)return false;
        // Allocate before touching IDs or native ownership so all following
        // changes after successful map publication are non-allocating.
        parent.children.reserve(1);
        CSE_Abstract* raw=F_entity_Create("medkit",true);
        struct Delete{void operator()(CSE_Abstract* p)const{F_entity_Destroy(p);}};
        std::unique_ptr<CSE_Abstract,Delete> held(raw);
        auto* kit=dynamic_cast<CSE_ALifeItem*>(raw);
        if(!kit||!ordinary(*kit)||kit->owner||kit->ID!=u16(-1)||kit->ID_Parent!=u16(-1)||!kit->can_save())return false;
        if(guest){
            kit->m_bALifeControl=false;kit->m_bDirectControl=false;
            kit->m_flags.set(kit->flCanSave|kit->flInteractive|kit->flUsefulForAI|kit->flVisibleForAI,false);
        }
        if(kit->can_save()==guest)return false;
        const auto id=PerformIDgen(u16(-1));
        try{if(!entities.emplace(id,kit).second){allocator_fault_=true;return false;}}
        catch(...){FreeID(id,Device.TimerAsync());throw;}
        kit->ID=id;kit->ID_Parent=parent.ID;kit->owner=&local_;parent.children.push_back(id);
        const auto token=++stamp_;child=Child{kit,id,token,token};held.release();return true;
    }
    bool remove_kit(CSE_Abstract& parent,std::optional<Child>& owned,bool guest){
        if(!owned||!chain_ok(parent,owned,guest)||ID_to_entity(parent.ID)!=&parent||parent.owner!=&local_)return false;
        auto* item=owned->item;const auto id=owned->id;
        parent.children.clear();item->ID_Parent=u16(-1);item->owner=nullptr;
        entities.erase(id);FreeID(id,Device.TimerAsync());owned.reset();F_entity_Destroy(item);return true;
    }
    Row* owned_row(const Handle& h,const personal::Binding& b){
        if(!contains(h)||!story_.g_Alive())return nullptr;
        for(auto& row:rows_)if(row&&row->serial==h.incarnation_&&row->id==h.id_&&row->c->g_Alive()&&
            endpoint_.companion_lab_current(row->link,b))return &*row;
        return nullptr;
    }
public:
    class MedkitReceipt final{
        friend class RegistryLab;
        Handle actor_;
        u16 item_;
        std::uint64_t birth_,possession_;
        MedkitReceipt(const Handle& actor,const Child& c):actor_(actor),item_(c.id),birth_(c.birth),possession_(c.possession){}
    public:
        u16 id()const{return item_;}
        std::uint64_t instance()const{return birth_;}
    };
    class SpentMedkit final{
        friend class RegistryLab;
        MedkitReceipt before_;
        explicit SpentMedkit(const MedkitReceipt& before):before_(before){}
    };
private:
    bool possesses(const Handle& owner,const Row& row,const MedkitReceipt& before){
        return before.actor_.scope_.lock()==scope_&&before.actor_.id_==owner.id_&&
            before.actor_.incarnation_==owner.incarnation_&&row.child&&before.item_==row.child->id&&
            before.birth_==row.child->birth&&before.possession_==row.child->possession&&chain_ok(*row.c,row.child,true);
    }
public:
    // A real, separate *test* story medkit. Its only purpose is to prove that
    // even knowing this valid stock ID cannot redeem or clone host stock.
    std::optional<u16> seed_story_medkit(){
        if(!anchor()||!attach_kit(story_,story_kit_,false))return {};
        return story_kit_->id;
    }
    std::optional<MedkitReceipt> issue_medkit(const Handle& owner,const personal::Binding& b){
        auto* row=owned_row(owner,b);if(!row||row->child||row->spent)return {};
        std::optional<personal::Guid>* slot=nullptr;
        for(auto& existing:issued_){if(existing==b.player())return {};if(!existing&&!slot)slot=&existing;}
        // Fixed test fixture allocation. Never restores an arbitrary dynamic
        // profile, supplies a second kit on reconnect, or draws from the host.
        if(!slot||!attach_kit(*row->c,row->child,true))return {};
        *slot=b.player();return MedkitReceipt(owner,*row->child);
    }
    std::optional<MedkitReceipt> observe_medkit(const Handle& owner,const personal::Binding& b,u16 claimed){
        auto* row=owned_row(owner,b);
        if(!row||!row->child||row->child->id!=claimed||!chain_ok(*row->c,row->child,true))return {};
        return MedkitReceipt(owner,*row->child);
    }
    std::optional<SpentMedkit> consume_medkit(const Handle& owner,const personal::Binding& b,const MedkitReceipt& before){
        auto* row=owned_row(owner,b);
        if(!row||!possesses(owner,*row,before)||!remove_kit(*row->c,row->child,true))return {};
        row->spent=Debit{before.item_,before.birth_,before.possession_};return SpentMedkit(before);
    }
    bool spent_for(const SpentMedkit& spent,const Handle& owner,const personal::Binding& b){
        auto* row=owned_row(owner,b);const auto& old=spent.before_;
        return row&&!row->child&&row->spent&&row->spent->id==old.item_&&row->spent->birth==old.birth_&&row->spent->possession==old.possession_&&old.actor_.scope_.lock()==scope_&&
                old.actor_.incarnation_==owner.incarnation_&&old.actor_.id_==owner.id_;
    }
    bool no_guest_save_rows(){
        if(!anchor())return false;
        CALifeObjectRegistry borrowed(nullptr);
        struct Unborrow{CALifeObjectRegistry& reg;~Unborrow(){reg.objects().clear();}}unborrow{borrowed};
        // Stock registry normally never sees either transient. Feed both objects
        // to an in-memory stock save anyway as the strongest negative check.
        for(auto& row:rows_)if(row){
            if(!chain_ok(*row->c,row->child,true)||!borrowed.objects().emplace(row->id,row->c).second)return false;
            if(row->child&&!borrowed.objects().emplace(row->child->id,row->child->item).second)return false;
        }
        for(const auto& g:ground_)if(g&&(!ground_ok(*g)||
            !borrowed.objects().emplace(g->child.id,g->child.item).second))return false;
        CMemoryWriter bytes;borrowed.save(bytes);IReader read(bytes.pointer(),bytes.size());
        return read.find_chunk(OBJECT_CHUNK_DATA)==sizeof(u32)&&read.r_u32()==0;
    }
