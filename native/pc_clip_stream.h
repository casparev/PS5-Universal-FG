#ifndef UFG_PC_CLIP_STREAM_H
#define UFG_PC_CLIP_STREAM_H

#include <array>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <poll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <vector>
#include "lsfg_native.h"

class PcClipStream {
public:
    static constexpr unsigned width=320,height=180,phases=32;
    static constexpr size_t pixels=width*height, frame_bytes=pixels*4, header_bytes=24;

    PcClipStream()=default;
    PcClipStream(const PcClipStream&)=delete;
    PcClipStream& operator=(const PcClipStream&)=delete;
    ~PcClipStream(){ stop(); }

    bool start(const std::array<uint8_t,16>& key,uint16_t port){
        stop();
        token=key;
        listener=socket(AF_INET,SOCK_STREAM|SOCK_NONBLOCK,0);
        if(listener<0)return startup_failed("socket_nonblock");
        int reuse=1;
        sockaddr_in address{};
#if defined(__PROSPERO__) || defined(__FreeBSD__)
        address.sin_len=sizeof(address);
#endif
        address.sin_family=AF_INET;
        address.sin_addr.s_addr=htonl(INADDR_ANY);
        address.sin_port=htons(port);
        if(setsockopt(listener,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse))!=0)
            return startup_failed("setsockopt_reuseaddr");
        if(bind(listener,reinterpret_cast<sockaddr*>(&address),sizeof(address))!=0)
            return startup_failed("bind");
        if(listen(listener,1)!=0)return startup_failed("listen");
        cache.resize(phases*pixels);
        packet.resize(header_bytes+frame_bytes);
        startup={"listening",0};
        return true;
    }

    void stop(){
        disconnect();
        if(listener>=0)close(listener);
        listener=-1;
        ready=fresh=0;
        stats={};
        startup={"inactive",0};
    }

    void reset_stats(){ stats={}; }
    UfgStreamStartup startup_status() const { return startup; }

    UfgStreamStats snapshot() const {
        UfgStreamStats result=stats;
        result.listening=listener>=0;
        result.connected=peer>=0;
        return result;
    }

    // At most eight nonblocking reads per source step and one unacknowledged packet.
    void poll(const std::vector<uint32_t>& reference){
        if(listener<0)return;
        if(peer<0){
            // Some targets may ignore SOCK_NONBLOCK on the listening socket.
            // The render loop is the only consumer of incoming connections.
            struct pollfd pending{listener,POLLIN,0};
            const int count=::poll(&pending,1,0);
            if(count<=0){
                if(count<0 && errno!=EINTR)record_listener_error(errno);
                return;
            }
            if(pending.revents&(POLLERR|POLLHUP|POLLNVAL)){
                record_listener_error((pending.revents&POLLNVAL)?EBADF:EIO);
                return;
            }
            if(!(pending.revents&POLLIN))return;
            peer=accept(listener,nullptr,nullptr);
            if(peer<0){
                if(errno!=EINTR && errno!=EAGAIN && errno!=EWOULDBLOCK)record_listener_error(errno);
                return;
            }
            stats.connections++;
        }
        for(unsigned attempt=0;attempt<8;attempt++){
            const auto count=recv(peer,packet.data()+used,packet.size()-used,MSG_DONTWAIT);
            if(count==0){ disconnect(); return; }
            if(count<0){
                if(errno==EAGAIN || errno==EWOULDBLOCK){
                    if(++idle_steps>=300)disconnect();
                }else if(errno!=EINTR)disconnect();
                return;
            }
            idle_steps=0;
            used+=static_cast<size_t>(count);
            if(used>=token.size() && std::memcmp(packet.data(),token.data(),token.size())!=0){
                reject();
                return;
            }
            if(used==packet.size()){
                uint32_t serial,phase;
                std::memcpy(&serial,packet.data()+16,4);
                std::memcpy(&phase,packet.data()+20,4);
                serial=ntohl(serial);
                phase=ntohl(phase);
                const auto *body=packet.data()+header_bytes;
                if(serial==0 || serial!=last_serial+1 || phase>=phases ||
                   reference.size()!=phases*pixels ||
                   std::memcmp(body,reference.data()+size_t(phase)*pixels,frame_bytes)!=0){
                    reject();
                    return;
                }
                std::memcpy(cache.data()+size_t(phase)*pixels,body,frame_bytes);
                const uint32_t bit=UINT32_C(1)<<phase;
                ready|=bit;
                fresh|=bit;
                last_serial=serial;
                stats.received++;
                used=0;
                const uint32_t ack=htonl(serial);
                if(send(peer,&ack,sizeof(ack),MSG_DONTWAIT|MSG_NOSIGNAL)!=sizeof(ack))disconnect();
                return;
            }
        }
    }

    const uint32_t* select(unsigned phase,bool measured){
        const uint32_t bit=UINT32_C(1)<<phase;
        if(!(ready&bit)){
            if(measured)stats.fallback++;
            return nullptr;
        }
        if(measured){
            if(fresh&bit)stats.fresh_inputs++;
            else stats.cached_inputs++;
            fresh&=~bit;
        }
        return cache.data()+size_t(phase)*pixels;
    }

private:
    bool startup_failed(const char *operation){
        const int error=errno;
        stop();
        startup={operation,error};
        return false;
    }
    void record_listener_error(int error){
        stats.listener_errors++;
        stats.listener_errno=error;
    }
    void disconnect(){
        if(peer>=0){close(peer);stats.disconnects++;}
        peer=-1;
        used=last_serial=idle_steps=0;
    }
    void reject(){ stats.rejected++; disconnect(); }

    int listener=-1,peer=-1;
    size_t used=0;
    unsigned idle_steps=0;
    uint32_t last_serial=0,ready=0,fresh=0;
    std::array<uint8_t,16> token{};
    std::vector<uint32_t> cache;
    std::vector<uint8_t> packet;
    UfgStreamStats stats{};
    UfgStreamStartup startup{"inactive",0};
};
#endif
