#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
#include "oxrmp/native_guest_actor.hpp"
#include "pending_resident_book.hpp"
#include <thread>
class CActor;
class CSE_Abstract;
class CSE_ALifeCreatureActor;
class xrClientData;
class IGame_Persistent;
class CInifile;
class CLevel;
namespace oxrmp::native_guest {
class Registry;
// Exact native host scene ownership, NOT native gameplay admission. Only the
// owner Registry can allocate, register, sample and erase this actual CActor.
// A stock CActor owns a distinct real CInventory; no stock actor singleton,
// ALife, ASPLAYER, net_Ready, native packet, solver or Lua transition here.
class HostParticipant final {
    friend class Registry;
    using Observation=native_guest_actor::Observation;
    const std::thread::id thread_=std::this_thread::get_id();
    const observer_control::Scope scope_;
    const CSE_Abstract* const entity_;
    const xrClientData* const native_client_;
    const xrClientData* const story_client_;
    const lifetime::Mark registry_,row_,client_;
    const Observation identity_;
    IGame_Persistent* const persistent_;
    const CInifile* const settings_;
    CActor* actor_{};
    bool registered_=false;
    HostParticipant(observer_control::Scope,const CSE_Abstract*,const xrClientData*,const xrClientData*,
        lifetime::Mark,lifetime::Mark,lifetime::Mark,Observation);
    CLevel* anchor()const noexcept;
    bool dormant()const noexcept;
    static std::unique_ptr<HostParticipant> create(observer_control::Scope,const CSE_Abstract*,const xrClientData*,
        const xrClientData*,lifetime::Mark,lifetime::Mark,lifetime::Mark,const Observation&);
    bool attach();
    bool linked()const noexcept;
    bool refresh(const Observation&);
    bool matches(const Observation&)const noexcept;
    bool close()noexcept;
public:
    ~HostParticipant();
    HostParticipant(const HostParticipant&)=delete;
    HostParticipant& operator=(const HostParticipant&)=delete;
};
}
#endif
