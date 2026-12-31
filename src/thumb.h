#pragma once
// A small BMP of a JPEG that is too large for the driver display (under.h): of each block of 8 by 8 only its mean is taken, which the file
// holds as a number of its own. So a cover of 600 becomes one of 75, without a whole decoder. Baseline and progressive ones, grey or colour.
namespace thumb {
enum : unsigned { Side=160, Header=54, Room=Header+Side*Side*3 };       // of the result
struct Codes { unsigned char many[17],value[256]; bool there; };
struct Part { unsigned id,h,v,table,dc,ac,wide; int last; };
static Codes codes[2][4]; static unsigned scale[4]; static Part part[3];
static short mean[3][(Side+4)*(Side+4)];
static const unsigned char *at,*end; static unsigned bits,left; static bool spent;
static unsigned bit() {
    if(!left) {
        unsigned b=0;
        if(at>=end || (at[0]==0xff && (at+1>=end || at[1]))) spent=true;       // a marker, or the end: zeros from here on
        else { b=*at++; if(b==0xff) ++at; }
        bits=b; left=8;
    }
    return bits>>--left&1;
}
static int number(unsigned n) { int v=0; for(unsigned i=0;i<n;i++) v=v*2+(int)bit(); return n && v<1<<(n-1) ? v-(1<<n)+1 : v; }
static unsigned symbol(const Codes &c) {
    int code=0,first=0; unsigned index=0;
    for(unsigned n=1;n<=16;n++) {
        code=code*2+(int)bit(); const int many=c.many[n];
        if(code-first<many) return c.value[(index+(unsigned)(code-first))&255];
        index+=(unsigned)many; first=(first+many)*2;
    }
    spent=true;
    return 0;
}
static unsigned char byte(int v) { return (unsigned char)(v<0 ? 0 : v>255 ? 255 : v); }
// How many bytes of the BMP; 0: not a picture of a kind we know
static unsigned make(const unsigned char *p,unsigned n,unsigned char *to) {
    const unsigned char *const stop=p+n; unsigned wide=0,high=0,parts=0,most=1,tall=1,again=0; bool later=false;
    auto two=[](const unsigned char *q) { return (unsigned)q[0]<<8|q[1]; };
    memset(codes,0,sizeof codes); memset(scale,0,sizeof scale);
    if(n<4 || p[0]!=0xff || p[1]!=0xd8) return 0;
    for(p+=2;;) {
        while(p<stop && *p!=0xff) ++p;
        while(p<stop && *p==0xff) ++p;
        if(p+3>stop) return 0;
        const unsigned mark=*p++,size=two(p);
        if(size<2 || size>(unsigned)(stop-p)) return 0;
        const unsigned char *q=p+2,*const e=p+size; p=e;
        if(mark==0xdb) while(q<e) { const unsigned t=*q++,each=t>>4 ? 2 : 1; if((t&15)>3 || (unsigned)(e-q)<64*each) return 0; scale[t&15]=each==2 ? two(q) : *q; q+=64*each; }
        else if(mark==0xc4) while(q+17<=e) {
            const unsigned t=*q++; unsigned sum=0; if(t>>4>1 || (t&15)>3) return 0;
            Codes &c=codes[t>>4][t&15]; for(unsigned i=1;i<17;i++) sum+=c.many[i]=*q++;
            if(sum>256 || sum>(unsigned)(e-q)) return 0;
            memcpy(c.value,q,sum); c.there=true; q+=sum;
        } else if(mark>=0xc0 && mark<=0xc2) {
            if(parts || size<8 || q[0]!=8) return 0;
            later=mark==0xc2; high=two(q+1); wide=two(q+3); parts=q[5];
            if(!wide || !high || wide>Side*8 || high>Side*8 || (parts!=1 && parts!=3) || size<8+3*parts) return 0;
            for(unsigned i=0;i<parts;i++) { Part &c=part[i]; c.id=q[6+i*3]; c.h=q[7+i*3]>>4; c.v=q[7+i*3]&15; c.table=q[8+i*3]&3; c.last=0; if(!c.h || !c.v || c.h>2 || c.v>2) return 0; if(c.h>most) most=c.h; if(c.v>tall) tall=c.v; }
            if(parts==1) part[0].h=part[0].v=most=tall=1;
        } else if(mark==0xdd && size>=4) again=two(q);
        else if(mark==0xda) {
            if(!parts || q[0]!=parts || size<6+2*parts) return 0;
            for(unsigned i=0;i<parts;i++) { Part &c=part[i]; if(q[1+i*2]!=c.id) return 0; c.dc=q[2+i*2]>>4&3; c.ac=q[2+i*2]&3; if(!codes[0][c.dc].there || (!later && !codes[1][c.ac].there)) return 0; }
            q+=1+2*parts;
            if(later && (q[0] || q[1] || q[2]>>4)) return 0;             // the means have to come first
            const unsigned shift=later ? q[2]&15 : 0,across=(wide+most*8-1)/(most*8),down=(high+tall*8-1)/(tall*8);
            at=e; end=stop; left=0; spent=false; unsigned count=0;
            for(unsigned i=0;i<parts;i++) part[i].wide=across*part[i].h;
            for(unsigned y=0;y<down;y++) for(unsigned x=0;x<across;x++,count++) {
                if(again && count && count%again==0) {
                    left=0; spent=false; while(at+1<end && !(at[0]==0xff && at[1]>=0xd0 && at[1]<=0xd7)) ++at;
                    at+=2; for(auto &c:part) c.last=0;
                }
                for(unsigned i=0;i<parts;i++) for(unsigned b=0;b<part[i].h*part[i].v;b++) {
                    Part &c=part[i]; c.last+=number(symbol(codes[0][c.dc])&15);
                    if(!later) for(unsigned k=1;k<64 && !spent;k++) { const unsigned s=symbol(codes[1][c.ac]); if(s&15) { k+=s>>4; number(s&15); } else if(s==0xf0) k+=15; else break; }
                    mean[i][(y*c.v+b/c.h)*c.wide+x*c.h+b%c.h]=(short)(c.last*(int)(scale[c.table]<<shift)/8);
                }
            }
            break;
        }
    }
    const unsigned w=(wide+7)/8,h=(high+7)/8,line=(w*3+3)&~3u,all=Header+line*h;
    memset(to,0,all);
    auto four=[&](unsigned o,unsigned v) { for(unsigned i=0;i<4;i++) to[o+i]=(unsigned char)(v>>i*8); };
    to[0]='B'; to[1]='M'; four(2,all); four(10,Header); four(14,40); four(18,w); four(22,h); to[26]=1; to[28]=24; four(34,line*h);
    for(unsigned y=0;y<h;y++) for(unsigned x=0;x<w;x++) {
        int v[3]={0,0,0};
        for(unsigned i=0;i<parts;i++) v[i]=mean[i][y*part[i].v/tall*part[i].wide+x*part[i].h/most];
        unsigned char *o=to+Header+(h-1-y)*line+x*3; const int l=v[0]+128;
        o[0]=byte(l+(v[1]*454>>8)); o[1]=byte(l-((v[1]*88+v[2]*183)>>8)); o[2]=byte(l+(v[2]*359>>8));
    }
    return all;
}
}
