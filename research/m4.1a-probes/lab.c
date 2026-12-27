#include "md_bus.h"
#include "md_pad_script.h"
#include "md_render.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
static md_system_t S; static uint8_t W[MD_WRAM_SIZE],V[MD_VRAM_SIZE],rgb[320*240*3];
static uint8_t *cov; static uint32_t frame;
typedef struct{uint32_t frame,pc,addr,old,val;}ev; static ev *E; static uint32_t nE,capE;
typedef struct{uint32_t frame,pc,d[8],a[8],caller;}hit; static hit *H; static uint32_t nH; static uint8_t *brk;
static uint16_t wa[64];static uint8_t wv[64];static int nw; static uint32_t lastpc;
static uint8_t *iow; /* first pcs touching */
static void chk(uint32_t pc){for(int i=0;i<nw;i++)if(W[wa[i]]!=wv[i]){if(nE<200000)E[nE++]=(ev){frame,pc,wa[i],wv[i],W[wa[i]]};wv[i]=W[wa[i]];}}
/* instructions and cycles outside the frame wait: [0] in the sound driver, [1] in all */
static uint64_t ni[2],nc[2],cyc;static int in[2];
static void cost(const m68k_t*c,uint32_t pc){uint64_t d=c->cycles-cyc;cyc=c->cycles;for(int k=0;k<2;k++)if(in[k]&&d<100000)nc[k]+=d;
 in[0]=pc>=0x1a8000&&pc<0x1d000a;in[1]=!((pc>=0x11b8&&pc<0x11d0)||(pc>=0x2202&&pc<0x221a));for(int k=0;k<2;k++)ni[k]+=in[k];}
uint64_t lab_cost(int k){return k<2?ni[k]:nc[k-2];}
void mdrt_trace_insn(const m68k_t *c){uint32_t pc=c->pc&0xffffff;cost(c,pc);if(nw)chk(lastpc);lastpc=pc;
 if(cov&&pc<0x400000)cov[pc]=1;
 if(brk&&pc<0x400000&&brk[pc]&&nH<400000){hit*h=&H[nH++];h->frame=frame;h->pc=pc;memcpy(h->d,c->d,32);memcpy(h->a,c->a,32);uint32_t sp=(c->a[7]+(pc==0x92e||pc==0x1be0?2:0))&0xffff;h->caller=(uint32_t)W[sp]<<24|W[(sp+1)&0xffff]<<16|W[(sp+2)&0xffff]<<8|W[(sp+3)&0xffff];}}
/* Every sound write of the 68000: port 4 the PSG, 0 to 3 the YM2612 (md_bus.h); port << 8 | byte */
static uint16_t snd[1<<18];static uint32_t nsnd;static void sound(void*c,uint8_t port,uint8_t v){(void)c;if(nsnd<1<<18)snd[nsnd++]=port<<8|v;}
uint16_t*lab_snd(uint32_t*n){*n=nsnd;nsnd=0;return snd;}
void lab_init(const uint8_t*rom,uint32_t n,int region,int six,int lagfree){md_system_init(&S,W,V,rom,n,region==1);if(region==2)md_system_set_pal(&S);S.six_button=six;S.sound_write=sound;md_system_set_no_lag(&S,lagfree);
 if(lagfree==2)S.no_lag_reads_flag=false; /* 2: the rule of SoR1 and SoR2 */
 if(!cov){cov=calloc(1,0x400000);brk=calloc(1,0x400000);E=malloc(200000*sizeof(ev));H=malloc(400000*sizeof(hit));}frame=0;nw=0;nE=nH=0;}
/* run_mdrt's --hold-life; set after lab_init */
static md_hold_life_fn hold;void lab_hold(const uint8_t*rom,uint32_t n){hold=rom?md_hold_life_for(rom,n):NULL;}
int lab_run(uint32_t n,int p1,int p2){md_system_set_pad(&S,0,p1);md_system_set_pad(&S,1,p2);for(uint32_t i=0;i<n;i++){frame++;md_system_step_frame(&S);if(hold)hold(W);if(S.cpu.faulted)return 1;}return 0;}
/* lag-free only: end the tick, as the next frame would first */
void lab_finish(void){md_system_finish_logic(&S);}
uint8_t*lab_w(void){return W;}uint8_t*lab_v(void){return V;}uint8_t*lab_cov(void){return cov;}uint8_t*lab_brk(void){return brk;}uint8_t*lab_z(void){return S.zram;}
uint32_t lab_frame(void){return frame;}uint32_t lab_pc(void){return S.cpu.pc;}uint32_t lab_fault(void){return S.cpu.fault_pc;}uint64_t lab_stat(int k){return k==0?S.no_lag_catchups:k==1?S.no_lag_giveups:k==2?S.ym_writes:k==3?S.z80_ram_writes:k==4?S.z80_ram_reads:k==5?S.psg_writes:k==6?S.cpu.sr:k==7?S.vdp.reg[1]:k==8?S.dma_remaining:S.vdp.vint_pending;}
void lab_watch(const uint16_t*a,int n){nw=n;for(int i=0;i<n;i++){wa[i]=a[i];wv[i]=W[a[i]];}}
ev*lab_ev(uint32_t*n){*n=nE;return E;}hit*lab_hit(uint32_t*n){*n=nH;return H;}void lab_clr(void){nE=nH=0;}
/* From now on, count each instruction that reads Z80 RAM (nR) or the driver's work RAM (nD) */
static uint8_t(*r8)(void*,uint32_t);static uint16_t(*r16)(void*,uint32_t);static uint32_t *nR,*nD;
static void rd(uint32_t a){a&=0xffffff;uint32_t p=lastpc&0x3fffff;if(a>=0xA00000&&a<0xA02000)nR[p]++;else if(a>=0xE00000&&(a&0xffff)>=0x9F00&&(a&0xffff)<0xA800)nD[p]++;}
static uint8_t rd8(void*c,uint32_t a){rd(a);return r8(c,a);}static uint16_t rd16(void*c,uint32_t a){rd(a);return r16(c,a);}
void lab_reads(void){m68k_bus_t*b=&S.cpu.bus;if(b->read8==rd8)return;r8=b->read8;r16=b->read16;b->read8=rd8;b->read16=rd16;b->fast_wram=NULL;if(!nR){nR=calloc(0x400000,4);nD=calloc(0x400000,4);}}
uint32_t*lab_readers(int driver){return driver?nD:nR;}
size_t lab_size(void){return sizeof S+sizeof W+sizeof V+4;}
void lab_save(uint8_t*b){memcpy(b,&S,sizeof S);memcpy(b+sizeof S,W,sizeof W);memcpy(b+sizeof S+sizeof W,V,sizeof V);memcpy(b+sizeof S+sizeof W+sizeof V,&frame,4);}
void lab_load(const uint8_t*b){memcpy(&S,b,sizeof S);memcpy(W,b+sizeof S,sizeof W);memcpy(V,b+sizeof S+sizeof W,sizeof V);memcpy(&frame,b+sizeof S+sizeof W+sizeof V,4);}
uint8_t*lab_pic(int*w,int*h){md_render_frame(&S.vdp,rgb);*w=md_vdp_width(&S.vdp);*h=md_vdp_height(&S.vdp);return rgb;}
/* run one routine of the ROM to its RTS; returns 1 when it came back */
int lab_call(uint32_t pc,const uint32_t*d,const uint32_t*a,uint32_t*oa){m68k_t*c=&S.cpu;memcpy(c->d,d,32);memcpy(c->a,a,32);c->sr=0x2700;c->a[7]=0xFFFFF7F0u;uint32_t s=0xF7F0;W[s]=0;W[s+1]=0;W[s+2]=2;W[s+3]=0;c->pc=pc;
 for(long i=0;i<40000000&&c->pc!=0x200&&!c->faulted;i++)m68k_run(c,1);memcpy(oa,c->a,32);return c->pc==0x200;}
uint32_t lab_d0(void){return S.cpu.d[0];}
int lab_sr(void){return S.cpu.sr;}
