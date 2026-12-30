#pragma once
// The order in which the wireless test goes on. iOS looks for the internet in the car's hotspot when it joins it. If there is none yet, the network
// of a car that it knows is good for CarPlay only from then on, has no way to our address, and iOS does not look again before it joins anew
// (logi66: it had joined before the car's SIM was online, and each knock ended with "no route to host"; logi68: joined anew, and it came at once).
// So: first the car has to be online. Then the hotspot is switched off and on (hotspot.h), which makes the phone join anew. Should the car not do
// that, the driver switches the phone's Wi-Fi off and on and says so. The source of the internet is switched only when the phone has had time to
// join and to look. An empty hotspot is switched as well: it may be off the air though the car says that it is on (logi72). No pairing anew is needed for any of this: in logi66 a phone that was paired opened its line for CarPlay again and again.
// A phone that has been here is not kept waiting for that (quick): it remembers for hours that the hotspot is good, does not look again when it joins, and
// takes the way to us also while the car is offline (all of logi69 to logi73; in logi73 47 of 74 s were lost by waiting). Should such a phone not come, all is
// put back once, and it goes the slow way: failed(), lever::anew.
namespace steps {
using U=unsigned;
enum : U { Online=0, Again=1, Wifi=2, Phone=3, Go=4 };    // what is waited for
enum : U { Join=12000, Settle=5000, Short=2500, Late=12000, Blind=30000, Silent=20000, Most=2 };   // ms: from joining to go; the same when it is seen that it joined: the phone took the car's Wi-Fi as its first network a second later (logi71); without seeing it; until a car that does not tell is taken for online
static U now,since,saidAt,times,inAt; static bool told,self,left,quick;
static void begin() { now=Online; since=saidAt=times=inAt=0; told=self=left=false; }
// It was told our address at startedAt, and nobody has come to our door
static bool failed(U t,U startedAt,bool door) { return quick && now==Go && startedAt && !door && (int)(t-startedAt)>(int)Late; }
// The phone may be told the hotspot's name
static bool open() { return now>=Wifi; }
// For the driver: 0 getting ready, 1 waits for the car's internet, 2 its hotspot goes off and on, 3 the phone's Wi-Fi by hand, 4 waits for the phone, 5 it is on its way.
// plain: the car needs none of the steps before the phone
static U stage(bool waiting,bool plain) { return now==Go ? 5 : plain ? 4 : waiting ? now+1 : 0; }
// Nobody can ask the radio for its paired phones safely (2.0.2), so it is seen by this: the phone was waited for so long, and did not come
enum : U { Patient=45000 };
static bool pair(U t,U stage,bool line) {
    static U at;
    if(stage!=4 || line) { at=0; return false; }
    if(!at) at=t|1;
    return (int)(t-at)>(int)Patient;
}
// waiting: lever.h is ready and waits. online: 1, 0, -1 not known. again: hotspot.h, 1 to be switched off and on, 2 it is off, 3 told to go on, 4 on
// again, 5 it did not go off. devices: how many are in the hotspot, as the car says. line: the phone was told the hotspot over a line that is open,
// at toldAt. done: the driver's button. Returns what is new for the screen, 0: nothing
static U step(U t,bool waiting,int online,volatile U &again,U devices,bool line,U toldAt,volatile U &done) {
    if(!waiting || now==Go) return 0;
    if(!since) since=t|1;
    if(now==Online) {
        done=0;
        if(quick || online==1 || (online<0 && (int)(t-since)>(int)Silent)) {
            ihu_log(L"[steps] the car is online: %d (-1: it does not tell), after %u ms",online,t-since);
            if(times<Most) { ++times; now=Again; left=false; again=1; return 50; }
            now=Wifi; return 48;
        }
        if(!told) { told=true; return 47; }
        return 0;
    }
    if(now==Again) {                                       // whether the car is online is looked at when the hotspot is back
        if(again==5) { now=Wifi; done=0; return 48; }
        if(again>1 && !devices) left=true;
        if(again!=4) return 0;
        now=Phone; self=true; inAt=0; saidAt=t; ihu_log(L"[steps] the hotspot is on again, devices %u",devices);
        return 51;
    }
    if(!online && !quick) { now=Online; since=t|1; told=true; done=0; ihu_log(L"[steps] the car is not online any more"); return 47; }
    if(now==Wifi) {
        if(!done) return 0;
        now=Phone; self=false; saidAt=t; ihu_log(L"[steps] the phone's Wi-Fi was switched off and on");
        return 49;
    }
    if(self) {                                             // counted from when it is seen to join, if the car tells
        if(!devices) { left=true; inAt=0; } else if(left && !inAt) { inAt=t|1; ihu_log(L"[steps] a device has joined, after %u ms",t-saidAt); }
    }
    const U settle=quick ? Short : Settle;                 // the switch itself takes three seconds more
    const bool in=!self ? (int)(t-saidAt)>(int)Join : inAt ? (int)(t-inAt)>(int)settle : (int)(t-saidAt)>(int)(left ? 2*Blind : Blind);      // seen to leave and not to come: twice as long
    if(line && in && (int)(t-toldAt)>(int)(self && devices ? settle : Join)) { now=Go; ihu_log(L"[steps] the phone had time to join"); }
    return 0;
}
}
