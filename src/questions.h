#pragma once
// Without the car's internet a phone does not come to us: iOS asks for Apple's test page when it joins the hotspot, and without an answer it has no way to
// our address (logi80, logi81). While the way is open (lever.h) the module hands its guests' questions on to where the car's internet comes from: to the radio.
// So the radio answers that one question itself, for the driver's own phone: the name of the test page is ours, and here is the page. Any other question stays
// without an answer, as before. Once the phone is with us that ends: it then finds that there is no internet, and takes its own for everything else.
// The questions may be for the radio itself or for a name server elsewhere. The latter is seen by reading along; its address is then the radio's too until the end,
// which is how the question reaches a socket. The report gets ports and the kind of an address, and of names only whether it was Apple's page.
#include "lever.h"
namespace questions {
using u8=unsigned char; using U=unsigned;
enum : U { Most=12, Names=3 };
struct Seen { U to; WORD port; u8 kind; bool apple; };
static Seen seen[Most]; static U n,packets,names;
static const u8 Page[]="\7captive\5apple\3com";           // as it stands in a question, with the 0 at its end
static bool holds(const u8 *p,U k,const char *what,U size) { for(U i=0;i+size<=k;i++) if(!memcmp(p+i,what,size)) return true; return false; }
// One packet, from its IP head on. True: something new for the report
static bool take(const u8 *p,U k) {
    if(k<20 || p[0]>>4!=4) return false;
    const U head=(p[0]&15)*4u,to=(U)p[16]<<24|p[17]<<16|p[18]<<8|p[19];
    if(head<20 || k<head+8 || places::inner(to) || to>>28>=14 || to>>24==127 || to==lever::Ours) return false;       // for the radio itself, or for all
    Seen s={to,0,p[9],false};
    if(s.kind==6 || s.kind==17) s.port=(WORD)(p[head+2]<<8|p[head+3]);
    ++packets;
    if(s.kind==17 && s.port==53) { ++names; s.apple=holds(p+head+8,k-head-8,(const char*)Page,18); }
    for(U i=0;i<n;i++) if(seen[i].to==to && seen[i].port==s.port && seen[i].kind==s.kind && (seen[i].apple || !s.apple)) return false;
    if(n>=Most) return false;
    seen[n++]=s;
    return true;
}
// The answer to a question for a name, in out (512 bytes). 0: none, it is not about the test page. Asked for another kind of address: there is none
static U answer(const u8 *q,U k,u8 *out,U ip) {
    if(k<12+sizeof Page+4 || k>512 || q[2]&0xf8 || q[4] || q[5]!=1) return 0;
    for(U i=0;i<sizeof Page;i++) { const u8 c=q[12+i]; if((c>='A' && c<='Z' ? c+32 : c)!=Page[i]) return 0; }
    const U end=12+sizeof Page,kind=(U)q[end]<<8|q[end+1];
    if(q[end+2] || q[end+3]!=1) return 0;
    memset(out,0,12);
    out[0]=q[0]; out[1]=q[1]; out[2]=(u8)(0x80|(q[2]&1)); out[3]=0x80; out[5]=1; out[7]=kind==1;
    memcpy(out+12,q+12,sizeof Page+4);
    U o=end+4;
    if(kind==1) { const u8 a[16]={0xc0,12,0,1,0,1,0,0,0,5,0,4,(u8)(ip>>24),(u8)(ip>>16),(u8)(ip>>8),(u8)ip}; memcpy(out+o,a,16); o+=16; }      // for five seconds
    return o;
}
static const char Success[]="HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 69\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
    "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>\n";
static volatile U servedAt;                               // when a phone last got the page
#ifndef TEST
static volatile bool over,with;                           // with: the phone is with us, nothing is answered any more
static struct { int (*startup)(WORD,void*); unsigned (*open)(int,int,int); int (*bind)(unsigned,const void*,int),(*listen)(unsigned,int); unsigned (*accept)(unsigned,void*,int*);
    int (*recv)(unsigned,void*,int,int),(*from)(unsigned,void*,int,int,void*,int*),(*to)(unsigned,const void*,int,int,const void*,int),(*send)(unsigned,const void*,int,int),(*close)(unsigned),(*control)(unsigned,long,unsigned*),(*error)(),
        (*io)(unsigned,DWORD,const void*,DWORD,void*,DWORD,DWORD*,void*,void*); } api;
static bool load() {
    static u8 data[1024];
    HANDLE w=LoadLibraryW(L"ws2.dll");
    const struct { void *to; const wchar_t *name; } all[]={{&api.startup,L"WSAStartup"},{&api.open,L"socket"},{&api.bind,L"bind"},{&api.listen,L"listen"},{&api.accept,L"accept"},{&api.recv,L"recv"},{&api.from,L"recvfrom"},
        {&api.to,L"sendto"},{&api.send,L"send"},{&api.close,L"closesocket"},{&api.control,L"ioctlsocket"},{&api.error,L"WSAGetLastError"},{&api.io,L"WSAIoctl"}};
    for(auto &a:all) { void *p=w ? (void*)GetProcAddressW(w,a.name) : 0; if(!p) { ihu_log(L"[questions] the radio has no %s",a.name); return false; } memcpy(a.to,&p,sizeof p); }
    return !api.startup(0x0202,data);
}
enum : U { No=~0u };
static bool ours() { return !over && !with && lever::state==lever::Set && !lever::anew; }
static void shut(U &s) { if(s!=No) api.close(s); s=No; }
// A socket at one address of ours. An address that was made a moment ago is not ready yet (10049 in logi77 to logi81): again for some seconds
static U make(U ip,U port,int type,const wchar_t *what) {
    const u8 at[16]={2,0,(u8)(port>>8),(u8)port,(u8)(ip>>24),(u8)(ip>>16),(u8)(ip>>8),(u8)ip}; int e=0; const U t=GetTickCount();
    do {
        const U s=api.open(2,type,type==1 ? 6 : type==2 ? 17 : 0);
        if(s==No) { e=api.error(); break; }
        unsigned yes=1;
        if(!api.bind(s,at,16) && (type!=1 || !api.listen(s,4))) { api.control(s,(long)0x8004667e,&yes); ihu_log(L"[questions] %s: ready after %u ms",what,GetTickCount()-t); return s; }
        e=api.error(); api.close(s);
        Sleep(200);
    } while(e==10049 && ours() && GetTickCount()-t<8000);
    ihu_log(L"[questions] %s: error %d",what,e);
    return No;
}
static wchar_t file[320];                                 // the addresses that were added, for a start after a run that broke off
static struct { U ip,context,line; } extra[Names]; static U extras;
static void keep() {
    if(!extras) { DeleteFileW(file); return; }
    HANDLE f=CreateFileW(file,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); DWORD k;
    if(f==INVALID_HANDLE_VALUE) return;
    for(U i=0;i<extras;i++) WriteFile(f,&extra[i].context,4,&k,0);
    CloseHandle(f);
}
static void server(U ip) {
    for(U i=0;i<extras;i++) if(extra[i].ip==ip) return;
    if(extras>=Names || !lever::card_ || (ip&lever::NetMask)==lever::Net) return;
    U one=0,two=0;
    const U e=lever::api.address(traces::turned(ip),0xffffffffu,lever::card_,&one,&two);
    ihu_log(L"[questions] the address of a name server, .%u, is the radio's for now: %u (0 is good)",ip&255,e);
    if(e) { extra[extras++]={ip,0,No}; return; }          // not again
    extra[extras++]={ip,one,No}; keep();
    extra[extras-1].line=make(ip,53,2,L"its questions");
}
static void drop() {
    for(U i=0;i<extras;i++) { shut(extra[i].line); if(extra[i].context) ihu_log(L"[questions] the address .%u is taken away: %u (0 is good)",extra[i].ip&255,lever::api.unaddress(extra[i].context)); }
    if(extras) { extras=0; keep(); }
}
static void repair(const wchar_t *base) {
    check::path(file,base,L"name-servers");
    HANDLE f=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE) return;
    U c=0; DWORD k=0;
    // After a restart of the radio they are gone, and the number is nobody's
    if(lever::library()) while(ReadFile(f,&c,4,&k,0) && k==4) ihu_log(L"[questions] an address left by an earlier run: taken away, %u (0 is good)",lever::api.unaddress(c));
    CloseHandle(f); DeleteFileW(file);
}
static void name(U s) {
    static u8 q[600],a[600]; static U asked,other;
    for(int most=8;most--;) {
        u8 from[28]; int size=sizeof from;
        const int k=api.from(s,q,sizeof q,0,from,&size);
        if(k<=0) return;
        const U o=answer(q,(U)k,a,lever::Ours);
        if(!o) { if(other++<3) ihu_log(L"[questions] a question for another name: no answer"); continue; }
        const int sent=api.to(s,a,(int)o,0,from,16);
        if(asked++<8) ihu_log(L"[questions] the name of Apple's test page is asked for, kind %u: %u bytes, %d sent",(U)q[12+sizeof Page]<<8|q[13+sizeof Page],o,sent);
    }
}
static void page(U s) {
    static u8 b[2048]; static U told;
    u8 from[28]; int size=sizeof from;
    const U c=api.accept(s,from,&size);
    if(c==No) return;
    unsigned yes=1; api.control(c,(long)0x8004667e,&yes);
    U k=0; const U t=GetTickCount();
    while(ours() && k<sizeof b && GetTickCount()-t<2000) {
        const int r=api.recv(c,b+k,(int)(sizeof b-k),0);
        if(r>0) { k+=(U)r; if(holds(b,k,"\r\n\r\n",4)) break; } else if(!r) break; else Sleep(10);
    }
    const bool asks=k>4 && !memcmp(b,"GET ",4);
    const int sent=asks ? api.send(c,Success,(int)sizeof Success-1,0) : 0;
    if(sent==(int)sizeof Success-1) servedAt=GetTickCount()|1;
    if(told++<8) ihu_log(L"[questions] the test page is asked for: %u bytes, %d sent",k,sent);
    Sleep(50);
    api.close(c);
}
static void once() {
    static u8 b[2048];
    U raw=make(lever::Ours,0,3,L"reading along"),web=make(lever::Ours,80,1,L"the test page"),dns[2]={make(lever::Ours,53,2,L"questions for our address"),lever::inner_ ? make(lever::inner_,53,2,L"questions for the radio") : (U)No};
    if(raw!=No) { const DWORD on=1; DWORD got=0; if(api.io(raw,0x98000001u,&on,4,0,0,&got,0,0)) { ihu_log(L"[questions] reading along: refused, error %d",api.error()); shut(raw); } }
    while(ours()) {
        for(int most=64;raw!=No && most--;) {
            const int k=api.recv(raw,b,sizeof b,0);
            if(k<=0) break;
            if(!take(b,(U)k)) continue;
            const Seen q=seen[n-1];
            ihu_log(L"[questions] kind %u (6 TCP, 17 UDP), port %u, to %s .%u%s",(U)q.kind,(U)q.port,traces::kind(q.to),q.to&255,q.apple ? L": Apple's test of the internet" : L"");
            if(q.kind==17 && q.port==53) server(q.to);
        }
        for(U s:dns) if(s!=No) name(s);
        for(U i=0;i<extras;i++) if(extra[i].line!=No) name(extra[i].line);
        if(web!=No) page(web);
        Sleep(10);
    }
    ihu_log(L"[questions] %s: %u packets for somebody else, %u of them ask for a name; the page was given: %u",with ? L"the phone is with us, no more answers" : L"over",packets,names,(U)(servedAt!=0));
    drop(); shut(raw); shut(web); for(U &s:dns) shut(s);
}
static DWORD run(void*) {
    if(!load()) { ihu_log(L"[questions] nothing can be answered"); return 0; }
    while(!over) { if(ours()) once(); Sleep(50); }
    return 0;
}
#endif
}
