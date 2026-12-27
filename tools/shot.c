/* collaudo in mGBA. uso: shot rom prefisso < copione.  righe: "<n> <tasti hex>" tiene i tasti n fotogrammi; "shot nome"; "fps n"; "dbg"; "poke ind val" */
#include <mgba/core/core.h>
#include <mgba/core/blip_buf.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/internal/arm/arm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void nolog(struct mLogger*l,int c,enum mLogLevel v,const char*f,va_list a){}
static unsigned long rom[0x10000/4];
static unsigned long hist[0x8000/4],other,tot,cnt[0x8000/4];
static struct mLogger lg={.log=nolog};
static FILE*wav;   /* con WAV=file registra l'audio: 16 bit mono a 18157 Hz */
static void frame(struct mCore*c){ c->runFrame(c); if(!wav)return; short s[4096]; int m=blip_samples_avail(c->getAudioChannel(c,0)); if(m>4096)m=4096; m=blip_read_samples(c->getAudioChannel(c,0),s,m,0); fwrite(s,2,m,wav); blip_clear(c->getAudioChannel(c,1)); }
int main(int argc,char**argv){
  mLogSetDefaultLogger(&lg); unsigned DBG=strtoul(getenv("DBG"),0,16);
  struct mCore*c=mCoreFind(argv[1]); c->init(c); mCoreInitConfig(c,0); static color_t buf[256*256]; c->setVideoBuffer(c,buf,240); mCoreLoadFile(c,argv[1]); c->reset(c); if(getenv("WAV")){ wav=fopen(getenv("WAV"),"wb"); c->setAudioBufferSize(c,2048); for(int i=0;i<2;i++)blip_set_rates(c->getAudioChannel(c,i),c->frequency(c),18157); }
  char line[128],a[64],b[64]; int f=0;
  while(fgets(line,sizeof line,stdin)){ a[0]=b[0]=0; sscanf(line,"%63s %63s",a,b);
    if(!strcmp(a,"shot")){ char p[200]; sprintf(p,"%s%s.ppm",argv[2],b); FILE*o=fopen(p,"wb"); fprintf(o,"P6 240 160 255\n"); for(int y=0;y<160;y++)for(int x=0;x<240;x++){ unsigned v=buf[y*240+x]; fputc(v&255,o);fputc(v>>8&255,o);fputc(v>>16&255,o);} fclose(o); }
    else if(!strcmp(a,"fps")){ int n=atoi(b); unsigned d0=c->busRead32(c,DBG+12); for(int i=0;i<n;i++)frame(c); printf("fps %.1f\n",(c->busRead32(c,DBG+12)-d0)*59.73/n); }
    else if(!strcmp(a,"dbg")){ unsigned v[8]; for(int i=0;i<8;i++)v[i]=c->busRead32(c,DBG+i*4); printf("%s prep %.1fms render %.1fms poly %u pos %.2f %.2f %.2f st %u\n",b,v[0]/16.384,v[1]/16.384,v[2],(int)v[4]/4096.,(int)v[5]/4096.,(int)v[6]/4096.,v[7]); }
    else if(!strcmp(a,"st")){ printf("nodi %u vert %u righe %u span %u polydis %u flat %u floorspan %u\n",c->busRead32(c,0x203F000),c->busRead32(c,0x203F004),c->busRead32(c,0x203F008),c->busRead32(c,0x203F00C),c->busRead32(c,0x203F010),c->busRead32(c,0x203F014),c->busRead32(c,0x203F018)); }
    else if(!strcmp(a,"prof")){ struct ARMCore*cpu=c->cpu; memset(hist,0,sizeof hist);memset(rom,0,sizeof rom);memset(cnt,0,sizeof cnt);other=tot=0; unsigned d0=c->busRead32(c,DBG+12); while(c->busRead32(c,DBG+12)==d0)c->step(c); d0++; while(c->busRead32(c,DBG+12)==d0){ for(int k=0;k<50;k++){ unsigned pc=cpu->gprs[15]; int t0=mTimingCurrentTime(c->timing); c->step(c); int t=mTimingCurrentTime(c->timing)-t0; if(t<0)t=1; tot+=t; if(pc>>24==3){hist[(pc&0x7fff)/4]+=t;cnt[(pc&0x7fff)/4]++;} else { other+=t; if(pc>>24==8&&(pc&0xffffff)<0x10000)rom[(pc&0xffff)/4]+=t; else if(pc<0x4000)rom[0]+=t; } } }
      FILE*o=fopen("build/p.txt","w"); fprintf(o,"%lu %lu\n",tot,other); for(int i=0;i<0x2000;i++)if(cnt[i])fprintf(o,"%x %lu %lu\n",0x3000000+i*4,hist[i],cnt[i]); for(int i=0;i<0x4000;i++)if(rom[i])fprintf(o,"%x %lu 0\n",0x8000000+i*4,rom[i]); fclose(o); }
    else if(!strcmp(a,"regs")){ struct ARMCore*q=c->cpu; for(int k=0;k<12;k++){ printf("pc %08x lr %08x sp %08x cpsr %08x r0 %08x r1 %08x\n",q->gprs[15],q->gprs[14],q->gprs[13],q->cpsr.packed,q->gprs[0],q->gprs[1]); for(int i=0;i<997;i++)c->step(c); } }
    else if(!strcmp(a,"stack")){ unsigned p=strtoul(b,0,16); while(p<0x3007F00&&c->busRead32(c,p)==0xA5A5A5A5)p+=4; printf("pila: minimo %08x\n",p); }
    else if(!strcmp(a,"paint")){ unsigned p=strtoul(b,0,16); struct ARMCore*q=c->cpu; for(;p<q->gprs[13]-64&&p<0x3007F00;p+=4)c->busWrite32(c,p,0xA5A5A5A5); }
    else if(!strcmp(a,"poke")){ unsigned ad,v; sscanf(line,"%*s %x %d",&ad,(int*)&v); c->busWrite32(c,ad,v); }
    else if(a[0]>='0'&&a[0]<='9'){ int n=atoi(a); c->setKeys(c,strtol(b,0,16)); for(int i=0;i<n;i++){ frame(c); f++; } } }
  if(wav)fclose(wav); return 0; }
