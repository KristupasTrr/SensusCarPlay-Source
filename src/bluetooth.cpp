// SensusCarPlayBluetooth.exe: the way to CarPlay without a cable, as a program of its own, so that neither a
// crash nor what it does to the car's Bluetooth outlives it or touches the receiver. Started by the app.
#include <ihu/ihu.h>
static unsigned begun;
#define ihu_log(text,...) ihu_log(L"%u " text,GetTickCount()-begun,##__VA_ARGS__)
#include "shared.h"
#include "bluetooth.h"
#include "hotspot.h"
#include "source.h"
#include "places.h"
#include "traces.h"
#include "lever.h"
#include "steps.h"
#include "watch.h"
#include "names.h"
#include "live.h"
extern "C" int ihu_main(void) {
    static wchar_t base[260],file[320];
    int n=(int)GetModuleFileNameW(0,base,260);
    for(int level=0;level<2;level++) { if(level) n--; while(n>0 && base[n-1]!=L'\\') n--; }
    base[n]=0;
    SetLastError(0);
    CreateMutexW(0,FALSE,L"SensusCarPlayBluetoothRun");
    if(GetLastError()==183) return 1;
    check::path(file,base,L"bluetooth.txt");
    // The reports of the last three tests stay: a second test had wiped the one that mattered (logi54)
    { static const wchar_t *const old[]={L"bluetooth.txt",L"bluetooth-1.txt",L"bluetooth-2.txt",L"bluetooth-3.txt"}; static wchar_t from[320],to[320];
      auto move=(BOOL(*)(const wchar_t*,const wchar_t*))GetProcAddressW(LoadLibraryW(L"coredll.dll"),L"MoveFileW");
      for(int i=3;i>0 && move;i--) { check::path(to,base,old[i]); check::path(from,base,old[i-1]); DeleteFileW(to); move(from,to); } }
    DeleteFileW(file);
    ihu_log_to_file(file);
    begun=GetTickCount();
    ihu_log(L"[bluetooth] SensusCarPlay 2.0.7-beta");
    static const wchar_t *const reports[]={L"bluetooth.txt",L"bluetooth-1.txt",L"bluetooth-2.txt",L"bluetooth-3.txt"};
    live::begin(base,reports,4,0);
    source::repair(base);                                 // a test cut short last time may have left the car's internet switched
    lever::repair();
    if(!shared::open()) { live::finish(); return 2; }
    auto &b=shared::area->blue; auto &air=shared::area->air; auto &status=shared::area->status;
    b.beat=1; steps::begin();
    // The receiver first: the phone has to be told its door.
    for(int i=0;i<200 && !__atomic_load_n(&air.known,__ATOMIC_ACQUIRE) && !b.stop && status.step!=check::StepDone;i++) { b.beat=GetTickCount()-begun+1; Sleep(100); }
    blue::Net &net=blue::net;
    net.port=air.port; memcpy(net.id,air.id,sizeof net.id); memcpy(net.mac,air.mac,sizeof net.mac); memcpy(net.number,air.number,6); net.ip=places::ours;
    if(!air.known) { ihu_log(L"[bluetooth] the receiver is not there"); shared::area->stop=1; __atomic_store_n(&b.done,1u,__ATOMIC_RELEASE); live::finish(); return 3; }
    HANDLE side=CreateThread(0,0,hotspot::run,0,0,0);
    lever::say=watch::say=shared::tellScreen; shared::tellScreen(1,0);
    HANDLE eye=CreateThread(0,0,watch::run,0,0,0);
    unsigned stepSeen=0,triesSeen=0,hotSeen=0,doorSeen=0,opened=0,allSeen=0,waitSeen=0,waitAt=0,waitTold=0; bool openSeen=false,lineSeen=false; unsigned callSeen=0,listSeen=0,readyAt=0,setAt=0,switchTold=0,lostAt=0;
    unsigned lookAt=0,begunSeen=0,upSeen=0,told=0; HANDLE pull=0;
    blue::run([&]{ return b.stop!=0 || status.step==check::StepDone; },[&]{
        b.step=blue::best; b.error=blue::code; b.tries=blue::tries_; b.hotspot=hotspot::state(); b.devices=hotspot::devices; b.beat=GetTickCount()-begun+1;
        if(blue::best!=stepSeen) { stepSeen=blue::best; shared::tellScreen(2,stepSeen); }
        if(b.hotspot==1 && !hotSeen) { hotSeen=1; shared::tellScreen(4,0); }
        if(blue::startedAt && blue::tries_+1!=triesSeen) { triesSeen=blue::tries_+1; shared::tellScreen(8,triesSeen); }
        if(!told && blue::best>=blue::Trusted) { told=1; traces::tell(L"a phone is there"); }
        if(!pull && !lever::state && hotspot::ready()) { lever::state=lever::Working; net.ips=0; pull=CreateThread(0,0,lever::run,base,0,0); if(!pull) lever::state=lever::Not; }
        if(lookAt && (int)(GetTickCount()-lookAt)<(lever::go ? 250 : 1000)) return;      // quicker once the source is switched
        lookAt=GetTickCount()|1;
        places::look(); b.way=places::way;
        // Only the address that lever.h has made, and only while the module sends guests to the radio. Never the car's inner one, where no guest
        // gets to, and never the one the phone has given the radio: 1.0.20 told those, and the phone went away.
        const bool made=lever::state==lever::Set,open=made && watch::able && watch::gate==1;
        if(open && !openSeen) ++opened;
        openSeen=open;
        // The way opens before the internet over Bluetooth is up (14 s in logi53), so the phone hears of us when both are there. Not for ever:
        // the way held without that internet too (logi51).
        const bool internet=places::way>(made ? 1u : 0u);
        if(!open || !blue::open_) readyAt=0; else if(!readyAt) readyAt=lookAt;
        // From the SIM: see steps.h. Then the source is switched. It is told the
        // address when the way opens, or after 1.5 s all the same: it knocks for 30 s, and iOS gives the hotspot up soon.
        if(lever::waiting && !lever::go && blue::open_ && blue::told_) {
            if(!switchTold) { switchTold=1; shared::tellScreen(42,0); }
        }
        hotspot::keep=lever::waiting && !lever::go;
        if(const unsigned news=steps::step(GetTickCount(),lever::waiting && !lever::go,hotspot::online,hotspot::again,hotspot::devices,blue::open_ && blue::told_,blue::toldAt,b.said)) shared::tellScreen(news,0);
        b.asks=lever::waiting && steps::now==steps::Wifi;
        if(lever::waiting && steps::now==steps::Go) lever::go=1;
        const unsigned stage=steps::stage(lever::waiting,lever::direct || lever::state==lever::Not); const bool line=blue::open_ && blue::told_,late=!status.joined && steps::pair(GetTickCount(),stage,line);
        if(stage!=b.stage || line!=(b.line!=0) || late!=(b.pair!=0)) ihu_log(L"[screen] stage %u, the phone's line %u, pair it again: %u",stage,(unsigned)line,(unsigned)late);
        b.stage=stage; b.line=line; b.pair=late;
        if(made && !setAt) setAt=lookAt;
        lever::opened=opened!=0;                          // from then on the module is told nothing more
        // The way closes when the driver takes another source for the car's internet, and CarPlay ends with it (logi63)
        if(open || !opened || !made || lever::direct) lostAt=0; else if(!lostAt) lostAt=lookAt; else if(lostAt!=1 && (int)(lookAt-lostAt)>2000) { lostAt=1; shared::tellScreen(45,0); }
        if(lever::direct) net.ips=open && (internet || blue::startedAt || (readyAt && lookAt-readyAt>45000)) ? 1 : 0;
        else net.ips=made && (open || lookAt-setAt>1500) ? 1 : 0;
        net.all=opened;
        // All that the radio has, for the screen: 35 to 38 stand for the first number, the other three follow
        unsigned list=1,parts[places::Most],kinds[places::Most];
        for(unsigned i=0;i<places::count;i++) {
            unsigned a=0; places::parse(places::ours[i],a); list=list*31+a;
            const unsigned first=a>>24; kinds[i]=first==10 ? 35 : first==172 ? 36 : first==192 ? 37 : first==198 ? 38 : 0; parts[i]=a&0xffffff;
        }
        if(list!=listSeen) { listSeen=list; for(unsigned i=0;i<places::count;i++) if(kinds[i]) shared::tellScreen(kinds[i],parts[i]); }
        if(places::all!=allSeen) { allSeen=places::all; shared::tellScreen(31,internet); }
        if(blue::open_!=lineSeen) { lineSeen=blue::open_; shared::tellScreen(32,lineSeen); ihu_log(L"[bluetooth] the phone's line for CarPlay: %u (1 open)",(unsigned)lineSeen); }
        if(blue::calls!=callSeen) { callSeen=blue::calls; shared::tellScreen(46,callSeen); }
        // What is waited for, when it lasts
        const unsigned wait=!made ? (lever::waiting && steps::now==steps::Phone && !blue::open_ ? 6 : 0) : lever::direct ? 7 : !open ? 1 : !lineSeen && blue::best<blue::Told ? 3 : blue::byName ? 5 : !net.ips ? 4 : 0;
        if(wait!=waitSeen) { waitSeen=wait; waitAt=lookAt; waitTold=0; }
        if(wait && !waitTold && GetTickCount()-waitAt>=(wait==3 ? 10000u : wait==6 && blue::mayCall && blue::api.connect ? 40000u : 2000u)) { waitTold=1; shared::tellScreen(wait==1 ? 43 : wait==3 ? 34 : wait==4 ? 39 : wait==5 ? 40 : wait==6 ? 44 : 41,0); }
        unsigned half,up;
        places::knocks(net.port,half,up);
        if(half!=begunSeen || up!=upSeen) { begunSeen=half; upSeen=up; ihu_log(L"[places] at our door: %u begun and not finished, %u open",half,up); }
        traces::visitors(net.port);
        if(half || up || status.joined) { if(!doorSeen) { doorSeen=1; shared::tellScreen(12,0); } }
        if(half) b.knocks|=1;
        if(up) b.knocks|=2;
    },[&]{
        if(!hotspot::ready() || (!steps::open() && !lever::direct && lever::state!=lever::Not)) return false;
        if(!net.name[0]) { memcpy(net.name,hotspot::name,sizeof net.name); memcpy(net.key,hotspot::key,sizeof net.key); }
        return true;
    },[&]{ return status.now ? 2 : shared::area->screen.phone ? 1 : 0; });
    lever::over=1;                                        // all is put back before anything else
    if(pull) { for(int i=0;i<350 && WaitForSingleObject(pull,100);i++) b.beat=GetTickCount()-begun+1; CloseHandle(pull); }
    traces::tell(L"at the end");
    watch::over=1; if(eye) { WaitForSingleObject(eye,3000); CloseHandle(eye); }
    shared::tellScreen(16,0);
    hotspot::over=1;
    if(side) { for(int i=0;i<80 && WaitForSingleObject(side,100);i++) b.beat=GetTickCount()-begun+1; CloseHandle(side); }
    shared::area->stop=1;                                 // the receiver has nobody to wait for now
    b.step=blue::best; b.error=blue::code;
    __atomic_store_n(&b.done,1u,__ATOMIC_RELEASE);
    names::run();                                         // last, for the report: see names.h
    live::finish();
    return 0;
}
