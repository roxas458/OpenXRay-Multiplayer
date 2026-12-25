#pragma once
class CInventoryItem;class CGameObject;class IGameObject;
namespace oxrmp::managed_supply {
// Actual stock local child owned by the same private native bag. Resource-
// specific construction and validation belong to its closed stock recipe;
// only StockRuck assigns parent, private native ID and CSE child ownership.
class LocalUnit {
public:
    virtual ~LocalUnit()=default;
    virtual CInventoryItem& item()=0;
    virtual CGameObject& object()=0;
    virtual bool ordinary_flags()const=0;
    virtual void parent(IGameObject*)=0;
};
}
