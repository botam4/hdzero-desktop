// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include "radio.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
namespace desktop {
using Clock = std::chrono::steady_clock;
constexpr int band[] = {5658,5695,5732,5769,5806,5843,5880,5917};
struct Image {
    int w=0,h=0;
    std::vector<uint8_t> pixels;
    Clock::time_point at{};
    bool fill(const kp::Frame &f) {
        if(!f.finished() || !f.data || f.width<=0 || f.height<=0 || f.width>4096 || f.height>2160) return false;
        w=f.width; h=f.height;
        pixels.resize(size_t(w)*h*4);
        f.copy_rows(pixels.data(),0,h);
        for(size_t i=0;i<pixels.size();i+=4) std::swap(pixels[i],pixels[i+2]);
        at=Clock::now();
        return true;
    }
};
// Flat telemetry fields only. Keep the original JSON in the diagnostic log.
inline std::string field(const std::string& s,const std::string& key){
    auto token="\""+key+"\":";
    auto i=s.find(token);
    if(i==s.npos) return "-";
    i+=token.size();
    if(s[i]=='"'){++i;return s.substr(i,s.find('"',i)-i);}
    return s.substr(i,s.find_first_of(",}",i)-i);
}
inline std::string loss(const std::string& s) {
    double b=std::atof(field(s,"banks").c_str());
    double d=std::atof(field(s,"stream_dropped").c_str());
    if(b+d<=0) return "-";
    char out[32];
    std::snprintf(out,sizeof(out),"%.1f%%",100*d/(b+d));
    return out;
}
struct Receiver {
    std::mutex guard;
    Image latest;
    std::string status="Ready";
    bool fresh=false,wide=true;
    std::atomic<bool> stop{false};
    std::thread worker;
    void message(std::string s,bool aspect=true) {
        std::lock_guard lock(guard);
        status=std::move(s); wide=aspect;
    }
    void run(int channel,bool hd) {
        Image next;
        std::atomic<unsigned> count{0};
        try {
            kp::Radio radio([&](const kp::Frame& f){
                if(!next.fill(f)) return;
                std::lock_guard lock(guard);
                std::swap(next,latest); fresh=true; ++count;
            });
            radio.open(-1);
            if(stop) return;
            radio.set_watch_rate(1,!hd);
            radio.watch(band[channel]*1e6,hd?kp::Kind::Hdz:kp::Kind::Analog);
            while(!stop) {
                for(int n=0;n<20 && !stop;n++) std::this_thread::sleep_for(std::chrono::milliseconds(50));
                if(stop) break;
                auto s=radio.status_json();
                std::fprintf(stderr,"%s\n",s.c_str()); std::fflush(stderr);
                auto err=field(s,"rx_error");
                message(std::string(field(s,"usb3")=="true"?"USB 3":"Check USB speed")+
                    "   Banks "+field(s,"banks")+"   Loss "+loss(s)+"   Restarts "+field(s,"restarts")+
                    "   FPS ~"+std::to_string(count.exchange(0))+(err.empty()?"":"   "+err),
                    hd && field(s,"aspect")!="4:3");
            }
            radio.close();
        } catch(const std::exception& e){message(std::string("Radio error: ")+e.what());}
    }
    void halt(){
        stop=true;
        if(worker.joinable()) worker.join();
        fresh=false; latest={}; status="Stopped";
    }
    void start(int channel,bool hd) {
        halt(); stop=false; status="Opening receiver...";
        worker=std::thread(&Receiver::run,this,channel,hd);
    }
    ~Receiver(){halt();}
};
}
