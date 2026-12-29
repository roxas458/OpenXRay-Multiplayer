#pragma once
#include "oxrmp/checkpoint_preflight_timing.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

// Owner-thread remote *checkpoint preflight* orchestration. The transport
// and private staging providers supply exact receipts. No level/actor/load
// callback exists here, and a verified import is NOT a gameplay grant.
namespace oxrmp::remote_join_menu {
constexpr std::size_t invite_chars=96;
class InviteEntry final {
    std::array<char,invite_chars> data_{};
    std::size_t size_{};
public:
    InviteEntry()=default;
    InviteEntry(const InviteEntry&)=delete;
    InviteEntry& operator=(const InviteEntry&)=delete;
    InviteEntry(InviteEntry&&)=delete;
    ~InviteEntry(){clear();}
    void clear() noexcept{
        volatile char* bytes=data_.data();
        for(std::size_t n=0;n<data_.size();++n)bytes[n]=0;
        size_=0;
    }
    bool append(std::string_view text) noexcept{
        if(text.empty()||text.size()>data_.size()-size_)return false;
        // Atomic edit; a malformed paste never leaves a partial credential.
        for(char c:text)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;
        for(char c:text)data_[size_++]=c;
        return true;
    }
    bool backspace()noexcept{if(!size_)return false;data_[--size_]=0;return true;}
    std::size_t size()const noexcept{return size_;}
    bool complete()const noexcept{return size_==data_.size();}
    // Never use for a text label, log, clipboard or persistent menu config.
    std::string_view view()const noexcept{return {data_.data(),size_};}
};
enum class Result {idle,off,invalid_endpoint,invalid_invite,connecting,authenticating,checking_content,
    transferring,staging,verified_only,offline,changed,auth_failed,content_mismatch,transfer_failed,
    import_failed,timeout};
constexpr std::uint64_t idle_ms=60000;
constexpr std::uint64_t absolute_ms=std::chrono::duration_cast<std::chrono::milliseconds>(checkpoint_transfer::hard_timeout).count();
constexpr std::uint64_t selected_ms=std::chrono::duration_cast<std::chrono::milliseconds>(checkpoint_transfer::selected_timeout).count();
struct Request {bool explicit_intent{},cold_title{},shared_campaign{};std::string_view host;std::uint16_t port{};bool saved_member{},ip_approval{};};
struct Progress {std::uint64_t bytes{},total{};};
template<class Client>class Flow final {
    using Offer=typename Client::Offer;
    Client& client_;
    std::optional<Offer> offer_;
    std::uint64_t owner_{},started_{},advanced_{},selected_at_{},progress_{},total_{};
    Result result_=Result::idle;
    bool closed_{true};
    void finish(Result r) noexcept{
        try{client_.stop();}catch(...){}
        closed_=true;offer_.reset();result_=r;progress_=total_=0;
    }
    void advance(Result r,std::uint64_t now)noexcept{result_=r;advanced_=now;}
public:
    explicit Flow(Client& client):client_(client){}
    Flow(const Flow&)=delete;Flow& operator=(const Flow&)=delete;
    ~Flow(){cancel();}
    Result result()const noexcept{return result_;}
    bool busy()const noexcept{
        return result_==Result::connecting||result_==Result::authenticating||
            result_==Result::checking_content||result_==Result::transferring||result_==Result::staging;
    }
    std::uint64_t received()const noexcept{return progress_;}
    std::uint64_t total()const noexcept{return total_;}
    void cancel()noexcept{if(!closed_)finish(Result::idle);else result_=Result::idle;}
    void start(const Request& req,InviteEntry& invite,std::uint64_t now){
        if(busy()){invite.clear();return;} // duplicate submit cannot replace the running owner
        cancel();
        if(!req.explicit_intent||!req.cold_title||!req.shared_campaign){invite.clear();result_=Result::off;return;}
        if((req.saved_member&&req.ip_approval)||(!req.saved_member&&!req.ip_approval&&!invite.complete())){
            invite.clear();result_=Result::invalid_invite;return;
        }
        if(req.saved_member||req.ip_approval)invite.clear();
        try{
            if(!req.port||!client_.valid_endpoint(req.host)){invite.clear();result_=Result::invalid_endpoint;return;}
            if(owner_==UINT64_MAX){invite.clear();result_=Result::offline;return;}
            ++owner_;progress_=total_=0;started_=advanced_=now;closed_=false;
            // begin() must take protected ephemeral credential custody
            // synchronously, not hold our view into the edit buffer.
            const bool began=req.saved_member?client_.begin_saved(req.host,req.port,owner_):
                req.ip_approval?client_.begin_ip(req.host,req.port,owner_):
                client_.begin(req.host,req.port,invite.view(),owner_);
            invite.clear();
            if(!began){finish(Result::offline);return;}
            result_=Result::connecting;
        }catch(...){invite.clear();finish(Result::offline);}
    }
    void tick(std::uint64_t now){
        if(closed_)return;
        try{
            // The chosen level can require reading up to the mounted-content
            // cap. The host already gives this phase two minutes. Keep one
            // clock across the local scan and explicit member chooser:
            // a false wait or a repeated UI poll must never extend it.
            const bool selecting=result_==Result::checking_content||result_==Result::authenticating;
            if(now<started_||now<advanced_||now-started_>=absolute_ms||
               (selecting?(now<selected_at_||now-selected_at_>=selected_ms):now-advanced_>=idle_ms)){
                finish(Result::timeout);return;
            }
            if(!client_.poll(owner_)){
                // Only this explicit title owner may retain the already
                // provisioned credential and restart from byte zero. No
                // import/native route or previous progress survives.
                if((result_==Result::connecting||result_==Result::authenticating||result_==Result::transferring)&&
                   client_.retry_preflight(owner_)){
                    offer_.reset();progress_=total_=0;advance(Result::connecting,now);return;
                }
                finish(Result::offline);return;
            }
            const auto actual=client_.offer();
            if(!actual){if(offer_)finish(Result::changed);return;}
            if(!offer_){
                offer_=*actual;selected_at_=now;advance(Result::checking_content,now);
            }else if(!client_.same(*offer_,*actual)){finish(Result::changed);return;}
            // A presented map/manifest is not yet a trusted offer. Compare
            // mounted local content BEFORE admitting an ephemeral credential.
            // Both proofs must remain current through transfer and staging.
            const auto compatible=client_.content_matches(owner_,*offer_);
            if(!compatible){
                if(result_!=Result::checking_content)finish(Result::changed);
                return;
            }
            if(!*compatible){finish(Result::content_mismatch);return;}
            if(result_==Result::checking_content)advance(Result::authenticating,now);
            const auto auth=client_.authenticated(owner_,*offer_);
            if(!auth){
                if(result_!=Result::authenticating)finish(Result::changed);
                return;
            }
            if(!*auth){finish(Result::auth_failed);return;}
            if(result_==Result::authenticating)advance(Result::transferring,now);
            if(result_==Result::transferring){
                const auto progress=client_.progress(owner_,*offer_);
                if(progress.total){
                    if(progress.bytes>progress.total||(total_&&progress.total!=total_)||progress.bytes<progress_){
                        finish(Result::transfer_failed);return;
                    }
                    total_=progress.total;
                    if(progress.bytes>progress_){progress_=progress.bytes;advanced_=now;}
                }else if(progress.bytes||total_){finish(Result::transfer_failed);return;}
                const auto completed=client_.transfer_complete(owner_,*offer_);
                if(!completed)return;
                if(!*completed||!total_||progress_!=total_){finish(Result::transfer_failed);return;}
                const auto imported=client_.start_import(owner_,*offer_);
                if(!imported)return; // other/cancelled disk worker; no progress lease renewal
                if(!*imported){finish(Result::import_failed);return;}
                advance(Result::staging,now);
            }
            if(result_==Result::staging||result_==Result::verified_only){
                const auto verified=client_.verified_import(owner_,*offer_);
                if(!verified){if(result_==Result::verified_only)finish(Result::changed);return;}
                if(!*verified){finish(Result::import_failed);return;}
                if(result_==Result::staging)advance(Result::verified_only,now);
            }
        }catch(...){finish(result_==Result::staging?Result::import_failed:Result::offline);}
    }
    // Local menu may inspect the staged receipt; no call here opens it as
    // a stock save, transfers control, or synthesizes a native role ACK.
    bool verified_only()const noexcept{return !closed_&&result_==Result::verified_only;}
};
}
