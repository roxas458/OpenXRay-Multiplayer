#pragma once
#include <cstdint>
#include <optional>
#include <string_view>

// UI-owned nonblocking probe. Only the exact live offer, bounded typed snapshot and
// current generated export are verified. No Ready, role selection, save load or install
// capability is available to this code: a prepared package is not a playable guest actor.
namespace oxrmp::dropin_menu {
constexpr std::uint64_t timeout_ms=20000;
enum class Result {idle,off,front_only,shared_only,guest_only,loopback_only,bad_port,no_candidate,
    connecting,receiving,checking_file,offline,changed,file_busy,bad_package,timeout,verified_locked};
struct Request {
    bool opt_in=false,cold=false,party=false,guest=false;
    std::string_view host;std::uint16_t port=0;
};
template<class Client> class Flow{
    using Ticket=typename Client::Ticket;
    Client& client_;
    std::optional<Ticket> offer_;
    std::uint64_t since_=0;
    Result result_=Result::idle;
    void finish(Result r) noexcept{try{client_.stop();}catch(...){}offer_.reset();result_=r;}
public:
    explicit Flow(Client& client):client_(client){}
    Result result()const noexcept{return result_;}
    bool busy()const noexcept{return result_==Result::connecting||result_==Result::receiving||result_==Result::checking_file;}
    void cancel(){if(busy()){finish(Result::idle);return;}offer_.reset();result_=Result::idle;}
    void start(const Request& r,std::uint64_t now){
        if(busy())return;
        if(!r.opt_in){result_=Result::off;return;}
        if(!r.cold){result_=Result::front_only;return;}
        if(!r.party){result_=Result::shared_only;return;}
        if(!r.guest){result_=Result::guest_only;return;}
        if(r.host!="127.0.0.1"){result_=Result::loopback_only;return;}
        if(!r.port){result_=Result::bad_port;return;}
        since_=now;
        try{
            const auto began=client_.begin(r.port);
            if(began!=Result::connecting){finish(began);return;}
            result_=Result::connecting;
        }catch(...){finish(Result::offline);}
    }
    void tick(std::uint64_t now){
        if(!busy())return;
        try{
        if(now<since_||now-since_>=timeout_ms){finish(Result::timeout);return;}
        if(!client_.poll()){finish(Result::offline);return;}
        const auto live=client_.current();
        if(!live){if(offer_)finish(Result::changed);return;}
        if(!offer_){
            if(!client_.match(*live)){finish(Result::changed);return;}
            offer_=*live;result_=Result::receiving;
        }
        if(!client_.same(*offer_,*live)){finish(Result::changed);return;}
        if(!client_.complete()){
            if(result_==Result::checking_file)finish(Result::changed);
            return;
        }
        if(result_==Result::receiving){
            if(!client_.verify(*live)){finish(Result::file_busy);return;}
            result_=Result::checking_file;return;
        }
        const auto bytes=client_.verified();
        if(bytes)finish(*bytes?Result::verified_locked:Result::bad_package);
        }catch(...){finish(result_==Result::checking_file?Result::bad_package:Result::offline);}
    }
};
}
