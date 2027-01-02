#pragma once
// Without the car's internet a phone does not come to us: iOS asks for Apple's test page when it joins the hotspot, and without an answer it has no way to
// our address (logi80, logi81). While the way is open (lever.h) the module hands its guests' questions on to where the car's internet comes from: to the radio.
// So the radio answers that one question itself, for the driver's own phone: the name of the test page is ours, and here is the page. Any other question stays
// without an answer, as before. Once the phone is with us that ends: it then finds that there is no internet, and takes its own for everything else.
// The questions may be for the radio itself or for a name server elsewhere. The latter is seen by reading along; its address is then the radio's too until the end,
// which is how the question reaches a socket. In logi82 the module asked the name servers at the root of the internet, one after the other: all that it was seen to ask
// were of those 13. With three of them the radio's, each only once it was seen, the phone had its page 7 to 14 s after it joined. So all 13 are the radio's from the start.
// The report gets ports and the kind of an address, and of names only whether it was Apple's page.
#include "lever.h"
namespace questions {
using u8=unsigned char; using U=unsigned;
enum : U { Most=24, Names=24, Sites=8 };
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
    if(s.kind==17 && s.port==53) { ++names; s.apple=holds(p+head+8,k-head-8,(const char*)Page,8) || holds(p+head+8,k-head-8,"\14captive-",9); }
    for(U i=0;i<n;i++) if(seen[i].to==to && seen[i].port==s.port && seen[i].kind==s.kind && (seen[i].apple || !s.apple)) return false;
    if(n>=Most) return false;
    seen[n++]=s;
    return true;
}
// The answer to a question for a name, in out (512 bytes). 0: none, it is not about the test page. Asked for another kind of address: there is none
// The name in a question, if it is one of the test page's: how long it is with the 0 at its end, else 0. The page has more names than one. A name
// server that has had the true answer before knows where captive.apple.com leads, and asks only for the last of those names: in a car whose SIM had
// run out (2027-01-02) every question was for captive.g.aaplimg.com, none got an answer, and the phone never came. So: any name whose first part is
// "captive", or begins with "captive-" as captive-cidr.origin-apple.com.akadns.net in between does. In a car without internet it leads nowhere else.
static bool pages(const u8 *q,U k) {
    const U i=12;
    if(k<i+9 || q[i]<7 || q[i]>63 || (q[i]>7 && q[i+8]!='-')) return false;
    for(U j=0;j<7;j++) { const u8 c=q[i+1+j]; if((c>='A' && c<='Z' ? c+32 : c)!=Page[1+j]) return false; }
    return true;
}
// How long the name in a question is, with the 0 at its end; 0: there is none that can be read.
// Every name gets the radio's address, not the page's names alone: which name reaches the radio is up to the module's name server, and a car has
// shown three ways in one afternoon (2027-01-02): the page's last name; a server elsewhere asked for something else; and no question at all, the
// phone going straight to an address of Apple's that it had kept (see site()). It lasts until the phone is with us, and an answer holds for 5 s.
static U named(const u8 *q,U k) {
    U i=12;
    if(k<i+2 || !q[i]) return 0;                         // the root itself is asked for its name servers: that has no address
    while(i<k && q[i]) { if(q[i]>63) return 0; i+=q[i]+1u; }
    return i<k ? i+1-12 : 0;
}
static U answer(const u8 *q,U k,u8 *out,U ip) {
    if(k>512 || k<12 || q[2]&0xf8 || q[4] || q[5]!=1) return 0;
    const U size=named(q,k);
    if(!size || k<12+size+4) return 0;
    const U end=12+size,kind=(U)q[end]<<8|q[end+1];
    if(q[end+2] || q[end+3]!=1) return 0;
    memset(out,0,12);
    out[0]=q[0]; out[1]=q[1]; out[2]=(u8)(0x80|(q[2]&1)); out[3]=0x80; out[5]=1; out[7]=kind==1;
    memcpy(out+12,q+12,size+4);
    U o=end+4;
    if(kind==1) { const u8 a[16]={0xc0,12,0,1,0,1,0,0,0,5,0,4,(u8)(ip>>24),(u8)(ip>>16),(u8)(ip>>8),(u8)ip}; memcpy(out+o,a,16); o+=16; }      // for five seconds
    return o;
}
static const char Success[]="HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: 69\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
    "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>\n";
static volatile bool ready;                               // questions reach us, and the page is there
static volatile U servedAt;                               // when a phone last got the page
static volatile U lookedAt;                               // when somebody was last seen to look for Apple's page: its name asked for, the page asked for here or at an address of Apple's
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
// A socket at one address of ours. An address that was made a moment ago is not ready yet for some 3 s (10049): tried again, while the others go on
struct Door { U ip,port; int type; U s,since,at; bool done; };
static void ask(Door &d,U ip,U port,int type) { d={ip,port,type,No,GetTickCount(),0,false}; }
static bool tryIt(Door &d,const wchar_t *what) {          // true: just now ready
    const U t=GetTickCount();
    if(d.done || (d.at && t-d.at<200)) return false;
    d.at=t|1;
    const u8 at[16]={2,0,(u8)(d.port>>8),(u8)d.port,(u8)(d.ip>>24),(u8)(d.ip>>16),(u8)(d.ip>>8),(u8)d.ip}; int e=0;
    const U s=api.open(2,d.type,d.type==1 ? 6 : d.type==2 ? 17 : 0);
    if(s==No) e=api.error();
    else {
        unsigned yes=1;
        if(!api.bind(s,at,16) && (d.type!=1 || !api.listen(s,4))) { api.control(s,(long)0x8004667e,&yes); d.s=s; d.done=true; if(what) ihu_log(L"[questions] %s: ready after %u ms",what,t-d.since); return true; }
        e=api.error(); api.close(s);
        if(e==10049 && t-d.since<8000) return false;
    }
    d.done=true; ihu_log(L"[questions] %s: error %d",what ? what : L"a name server's address",e);
    return false;
}
static wchar_t file[320];                                 // the addresses that were added, for a start after a run that broke off
static struct { U ip,context; Door line; } extra[Names]; static U extras;
static void keep() {
    if(!extras) { DeleteFileW(file); return; }
    HANDLE f=CreateFileW(file,GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); DWORD k;
    if(f==INVALID_HANDLE_VALUE) return;
    for(U i=0;i<extras;i++) if(extra[i].context) WriteFile(f,&extra[i].context,4,&k,0);
    CloseHandle(f);
}
static bool own(U ip,U port,int type) {
    for(U i=0;i<extras;i++) if(extra[i].ip==ip) return false;
    if(extras>=Names || !lever::card_ || (ip&lever::NetMask)==lever::Net) return false;
    U one=0,two=0;
    const U e=lever::api.address(traces::turned(ip),0xffffffffu,lever::card_,&one,&two);
    if(e) ihu_log(L"[questions] the address of a %s, .%u, cannot be the radio's: %u",type==1 ? L"test page" : L"name server",ip&255,e);
    extra[extras].ip=ip; extra[extras].context=e ? 0 : one;
    ask(extra[extras].line,ip,port,type); extra[extras].line.done=e!=0;
    ++extras; keep();
    return !e;
}
static bool server(U ip) { return own(ip,53,2); }
// A phone or the module's name server may have kept where Apple's page is from a day with internet: then nobody is asked for the name, the page is
// asked for at that address, and it never comes (seen: port 80 to four such addresses, the page given 0 times). All of them are Apple's own, 17.x.x.x.
// So such an address is the radio's too until the end, with the page at it; the phone tries again within seconds. Those seen stay known for the next
// round, which begins with them.
static U sites[Sites],sited;
static bool site(U ip) {
    if(ip>>24!=17) return false;
    U i=0; while(i<sited && sites[i]!=ip) ++i;
    if(i==sited) { if(sited<Sites) ++sited; for(U j=sited-1;j;j--) sites[j]=sites[j-1]; sites[0]=ip; }
    return own(ip,80,1);
}
// a to m, as they are at root-servers.org
static const u8 Roots[][4]={{198,41,0,4},{170,247,170,2},{192,33,4,12},{199,7,91,13},{192,203,230,10},{192,5,5,241},{192,112,36,4},{198,97,190,53},{192,36,148,17},{192,58,128,30},{193,0,14,129},{199,7,83,42},{202,12,27,33}};
static void drop() {
    U n=0,bad=0;
    for(U i=0;i<extras;i++) { shut(extra[i].line.s); if(extra[i].context) { ++n; if(lever::api.unaddress(extra[i].context)) ++bad; } }
    if(extras) { extras=0; keep(); ihu_log(L"[questions] %u addresses of name servers are taken away, %u of them not",n,bad); }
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
        const U end=12+named(q,(U)k);
        static U others;
        if(pages(q,(U)k)) { lookedAt=GetTickCount()|1; if(asked++<8) ihu_log(L"[questions] the name of Apple's test page is asked for (%u letters: 19 is captive.apple.com, else where that leads), kind %u: %u bytes, %d sent",end-12,(U)q[end]<<8|q[end+1],o,sent); }
        else if(others++<8) ihu_log(L"[questions] another name is asked for, kind %u: the radio's address for it too, %d sent",(U)q[end]<<8|q[end+1],sent);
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
    if(sent==(int)sizeof Success-1) lookedAt=servedAt=GetTickCount()|1;
    if(told++<8) ihu_log(L"[questions] the test page is asked for: %u bytes, %d sent",k,sent);
    Sleep(50);
    api.close(c);
}
static void once() {
    static u8 b[2048];
    static Door raw,web,dns[2];
    ask(raw,lever::Ours,0,3); ask(web,lever::Ours,80,1); ask(dns[0],lever::Ours,53,2); ask(dns[1],lever::inner_,53,2); if(!lever::inner_) dns[1].done=true;
    U n_=0,up=0; const U t=GetTickCount();
    for(auto &a:Roots) if(server((U)a[0]<<24|a[1]<<16|a[2]<<8|a[3])) ++n_;
    ihu_log(L"[questions] %u of 13 name servers are the radio's for now, after %u ms",n_,GetTickCount()-t);
    { U k=0; for(U i=sited;i--;) if(own(sites[i],80,1)) ++k; if(sited) ihu_log(L"[questions] %u of %u addresses where the test page was asked for before are the radio's for now",k,sited); }
    while(ours()) {
        if(tryIt(raw,L"reading along")) { const DWORD on=1; DWORD got=0; if(api.io(raw.s,0x98000001u,&on,4,0,0,&got,0,0)) { ihu_log(L"[questions] reading along: refused, error %d",api.error()); shut(raw.s); } }
        tryIt(web,L"the test page"); tryIt(dns[0],L"questions for our address"); tryIt(dns[1],L"questions for the radio");
        for(U i=0;i<extras;i++) if(tryIt(extra[i].line,0) && extra[i].line.type==2 && ++up==n_) ihu_log(L"[questions] the name servers' addresses: ready after %u ms",GetTickCount()-t);
        if(!ready && web.s!=No && up>=n_) ready=true;
        for(int most=64;raw.s!=No && most--;) {
            const int k=api.recv(raw.s,b,sizeof b,0);
            if(k<=0) break;
            if(!take(b,(U)k)) continue;
            const Seen q=seen[n-1];
            ihu_log(L"[questions] kind %u (6 TCP, 17 UDP), port %u, to %s .%u%s",(U)q.kind,(U)q.port,traces::kind(q.to),q.to&255,q.apple ? L": Apple's test of the internet" : L"");
            if(q.kind==17 && q.port==53 && server(q.to)) ihu_log(L"[questions] the address of a name server, .%u, is the radio's for now",q.to&255);
            if(q.kind==6 && q.port==80 && q.to>>24==17) lookedAt=GetTickCount()|1;
            if(q.kind==6 && q.port==80 && site(q.to)) ihu_log(L"[questions] the test page is looked for at an address of Apple's, .%u: it is the radio's for now",q.to&255);
        }
        for(Door &d:dns) if(d.s!=No) name(d.s);
        for(U i=0;i<extras;i++) if(extra[i].line.s!=No) { if(extra[i].line.type==1) page(extra[i].line.s); else name(extra[i].line.s); }
        if(web.s!=No) page(web.s);
        Sleep(10);
    }
    ihu_log(L"[questions] %s: %u packets for somebody else, %u of them ask for a name; the page was given: %u",with ? L"the phone is with us, no more answers" : L"over",packets,names,(U)(servedAt!=0));
    ready=false; drop(); shut(raw.s); shut(web.s); for(Door &d:dns) shut(d.s);
}
static DWORD run(void*) {
    if(!load()) { ihu_log(L"[questions] nothing can be answered"); return 0; }
    while(!over) { if(ours()) once(); Sleep(50); }
    return 0;
}
#endif
}
