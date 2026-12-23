// No xrServer registration, AI or socket. The real CGameGraph decodes a tiny
// fixture using the pinned graph header/vertex layouts.
void graph_fixture(CMemoryWriter& w){
    const xrGUID guid{{1,2}};Fvector pos{};pos.set(0,0,0);
    w.w_u8(XRAI_CURRENT_VERSION);w.w_u16(4);w.w_u32(0);w.w_u32(0);w.w(&guid,sizeof(guid));w.w_u8(1);
    w.w_stringZ("fixture");w.w_fvector3(pos);w.w_u8(4);w.w_stringZ("fixture");w.w(&guid,sizeof(guid));
    for(unsigned i=0;i<4;i++){const auto start=w.tell();
        w.w_fvector3(pos);w.w_fvector3(pos);w.w_u32((42u<<8)|4u);
        for(unsigned j=0;j<GameGraph::LOCATION_TYPE_COUNT;j++)w.w_u8(0);
        w.w_u32(0);w.w_u32(0);w.w_u8(0);w.w_u8(0);
        if(w.tell()-start!=sizeof(CGameGraph::CGameVertex))std::abort();
    }
    w.w_u32(0);
}
struct RegistryFixture {
    xrClientData* host;CSE_Abstract* member;
    IClient* GetServerClient(){return host;}
    CSE_Abstract* ID_to_entity(u16 id){return member && id==member->ID?member:nullptr;}
};
