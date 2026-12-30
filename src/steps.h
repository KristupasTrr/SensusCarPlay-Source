#pragma once
// The order in which the wireless test goes on. iOS looks for the internet in the car's hotspot once, when it joins it. If there is none yet, the
// hotspot is good for CarPlay only from then on, has no way to our address, and iOS does not look again before it joins anew (logi66: it had joined
// before the car's SIM was online, and each knock ended with "no route to host"). So: first the car has to be online, then the driver switches the
// phone's Wi-Fi off and on and says so, and the source of the internet is switched only when the phone has had time to join and to look.
namespace steps {
using U=unsigned;
enum : U { Online=0, Wifi=1, Phone=2, Go=3, Join=12000, Silent=20000 };   // what is waited for; ms: for the phone to join; until a car that does not tell is taken for online
static U now,since,saidAt; static bool told;
static void begin() { now=Online; since=saidAt=0; told=false; }
// The phone may be told the hotspot's name
static bool open() { return now!=Online; }
// waiting: lever.h is ready and waits. online: 1, 0, -1 not known. line: the phone was told the hotspot over a line that is open, at toldAt.
// done: the driver's button. Returns what is new for the screen, 0: nothing
static U step(U t,bool waiting,int online,bool line,U toldAt,volatile U &done) {
    if(!waiting || now==Go) return 0;
    if(!since) since=t|1;
    if(now==Online) {
        done=0;
        if(online==1 || (online<0 && (int)(t-since)>(int)Silent)) { now=Wifi; told=false; ihu_log(L"[steps] the car is online: %d (-1: it does not tell), after %u ms",online,t-since); return 48; }
        if(!told) { told=true; return 47; }
        return 0;
    }
    if(!online) { now=Online; since=t|1; told=true; done=0; ihu_log(L"[steps] the car is not online any more"); return 47; }
    if(now==Wifi) {
        if(!done) return 0;
        now=Phone; saidAt=t; ihu_log(L"[steps] the phone's Wi-Fi was switched off and on");
        return 49;
    }
    if(line && (int)(t-saidAt)>(int)Join && (int)(t-toldAt)>(int)Join) { now=Go; ihu_log(L"[steps] the phone had time to join"); }
    return 0;
}
}
