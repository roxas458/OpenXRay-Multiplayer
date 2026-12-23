// Inside the cold xrServer laboratory. No frontend or ALife is attached.
// The native CSE remains in this same server map for the entire transfer.
private:
    using Point=std::array<float,3>;
    static bool finite_point(const Point& p){
        for(float x:p)if(!std::isfinite(x)||std::abs(x)>100000.f)return false;
        return true;
    }
    static Point point(const CSE_Abstract& o){return {o.o_Position.x,o.o_Position.y,o.o_Position.z};}
    static bool nearby(const Point& a,const Point& b,float radius){
        if(!finite_point(a)||!finite_point(b))return false;
        double dd=0;for(unsigned i=0;i<3;++i){const double d=double(a[i])-b[i];dd+=d*d;}
        return dd<=double(radius)*radius;
    }
    bool ground_ok(const GroundRow& g){
        const auto& c=g.child;const auto* item=c.item;
        if(!item||!c.birth||!c.possession||!g.world||ID_to_entity(c.id)!=item||item->ID!=c.id||
           item->ID_Parent!=u16(-1)||item->owner!=&local_||!ordinary(*item)||item->can_save()||
           item->m_flags.is(item->flCanSave)||item->m_bDirectControl||item->m_bALifeControl||
           !finite_point(point(*item))||story_.ID==c.id||
           std::find(story_.children.begin(),story_.children.end(),c.id)!=story_.children.end())return false;
        for(const auto& row:rows_)if(row&&(row->id==c.id||(row->child&&row->child->id==c.id)||
            std::find(row->c->children.begin(),row->c->children.end(),c.id)!=row->c->children.end()))return false;
        for(const auto& other:ground_)if(other&&&*other!=&g&&(other->child.id==c.id||other->child.item==item))return false;
        return true;
    }
    bool erase_ground(std::optional<GroundRow>& row){
        if(!row||!ground_ok(*row))return false;
        auto* item=row->child.item;const auto id=row->child.id;
        entities.erase(id);FreeID(id,Device.TimerAsync());item->owner=nullptr;row.reset();F_entity_Destroy(item);return true;
    }
public:
    class GroundReceipt final{
        friend class RegistryLab;
        std::weak_ptr<Tag> scope_;
        std::uint32_t world_;
        u16 id_;
        std::uint64_t birth_,possession_;
        Point pos_;
        GroundReceipt(const std::shared_ptr<Tag>& scope,const GroundRow& row):
            scope_(scope),world_(row.world),id_(row.child.id),birth_(row.child.birth),
            possession_(row.child.possession),pos_(point(*row.child.item)){}
    public:
        u16 id()const{return id_;}
        std::uint64_t instance()const{return birth_;}
        const Point& position()const{return pos_;} // observation only; never used to authorize pickup
    };
private:
    std::optional<MedkitReceipt> claim_ground(const Handle& owner,const personal::Binding& b,const GroundReceipt& receipt,bool cancel){
        auto* row=owned_row(owner,b);const auto epoch=endpoint_.ground_generation();
        if(!row||!epoch||receipt.world_!=epoch||receipt.scope_.lock()!=scope_||stamp_==UINT64_MAX||
           row->child||!row->c->children.empty())return {};
        for(auto& g:ground_)if(g&&g->world==epoch&&g->child.id==receipt.id_&&
            g->child.birth==receipt.birth_&&g->child.possession==receipt.possession_){
            if((cancel&&g->donor!=row->serial)||!ground_ok(*g)||
               !nearby(point(*row->c),point(*g->child.item),2.f))return {};
            // Reserve before mutating; after this point only non-throwing
            // writes. The single object stays registered; no create/spawn packet.
            row->c->children.reserve(1);
            auto same=g->child;same.possession=++stamp_;
            row->c->children.push_back(same.id);same.item->ID_Parent=row->id;
            row->child=same;row->spent.reset();g.reset();
            return MedkitReceipt(owner,*row->child);
        }
        return {};
    }
public:
    // The test director sets synthetic native actor positions. This is not a
    // motion callback and no network input is allowed to supply a pickup pose.
    bool stage_position(const Handle& actor,const personal::Binding& b,const Point& at){
        auto* row=owned_row(actor,b);if(!row||!finite_point(at))return false;
        row->c->o_Position.set(at[0],at[1],at[2]);return true;
    }
    std::optional<GroundReceipt> drop_medkit(const Handle& owner,const personal::Binding& b,const MedkitReceipt& before){
        auto* row=owned_row(owner,b);const auto world=endpoint_.ground_generation();
        if(!row||!world||stamp_==UINT64_MAX||!possesses(owner,*row,before)||!finite_point(point(*row->c)))return {};
        for(auto& dest:ground_)if(!dest){
            auto same=*row->child;same.possession=++stamp_;
            same.item->o_Position.set(row->c->o_Position);same.item->ID_Parent=u16(-1);
            row->c->children.clear();row->child.reset();
            dest=GroundRow{same,world,row->serial};
            return GroundReceipt(scope_,*dest);
        }
        return {};
    }
    std::vector<GroundReceipt> visible_ground(const Handle& actor,const personal::Binding& b){
        std::vector<GroundReceipt> views;auto* row=owned_row(actor,b);if(!row)return views;
        const auto world=endpoint_.ground_generation();
        for(const auto& g:ground_)if(g&&world&&world==g->world&&ground_ok(*g)&&
            nearby(point(*row->c),point(*g->child.item),32.f))views.push_back(GroundReceipt(scope_,*g));
        return views; // host-side observations, not network delivery or a rendered mesh
    }
    std::optional<MedkitReceipt> pickup_medkit(const Handle& owner,const personal::Binding& b,const GroundReceipt& receipt){
        return claim_ground(owner,b,receipt,false);
    }
    std::optional<MedkitReceipt> cancel_drop(const Handle& owner,const personal::Binding& b,const GroundReceipt& receipt){
        return claim_ground(owner,b,receipt,true);
    }
