# Local replay notes

Use a fresh ignored build/sdk-compare directory (O) with the repository root in R.
Extract the pinned Linux AMD64 Yaul filesystem into root, the Janus archive into
janus and build Blink in blink. Set C to the pinned Chevoz checkout.
Save each named block below under O, creating root/work first. From O with Bash run

```bash
chmod +x ya
(
 cd root/work
 cp "$R"/src/common/*.{h,c,inc} .
 cp "$R"/src/sor{1,2}/{game,saturn,sound}/*.{c,h} .
 cp "$R"/src/sor2/render/*.{c,h} .
 mkdir -p ../game
 cp "$R"/src/sor2/game/*.h ../game/
 cp "$R"/src/audio/{ym_scsp.h,ym_scsp.c,scsp_seq68k.inc} .
 echo '#define SAT_AUDIO_TRACK "AUDIO/TEST.ADP"' >sat_audio_track.h
)
python3 compare.py y11 y11s mix14 j14 j14s
python3 -c 'import compare;print(compare.run(("mix14","probe")))'
(cd "$C" && clang++ -O2 -std=c++20 -I. -Isrc "$O/run.cpp" src/sh2/sh2.cpp -Wl,-dead_strip -o "$O/run")
bash bench.sh
shasum -a 256 *.bin
```

Compare CSV by arm and unit. FAIL cells are expected. Keep the runner local and
separate from game builds. It includes the external Chevoz test harness.

## ya

```
#!/bin/sh
export YAUL_INSTALL_ROOT=/opt/tool-chains/sh2eb-elf YAUL_ARCH_SH_PREFIX=sh2eb-elf TMPDIR=/tmp
export PATH=$YAUL_INSTALL_ROOT/bin:/usr/bin
exec "$O/blink/o/blink/blink" -m -C "$O/root" "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-gcc" "$@"
```

## compare.py

```
import subprocess as sp, pathlib as pl,os,concurrent.futures as cf,sys,csv
P=pl.Path
root=P.cwd();os.environ['O']=str(root)
J=next((root/'janus').glob('janus-*'))
B=str(J/'bin/sh2eb-elf-')
W=root/'root/work'
units='sat_crc32 sat_spak sat_pak_table sor1_data sor1_b09 sor1_b46 sor1_b53 sor1_b75 sor2_data sor2_bg_scrolls sor2_player_grab_states sor2_objects sor2_draw sor2_vdp_port sat_pad sat_cd sat_audio sat_video sat_vdp_boot sor2_rnd sat_exec sat_loading sat_hw'.split()
base='-std=c11 -m2 -mb -fomit-frame-pointer -fstrict-aliasing -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -DSAT_AUDIO_FRAME_SECTOR_LIMIT=1u -DSAT_AUDIO_FRAME_FIFO_BYTES=2048u'.split()
def run(job):
 arm,name=job
 folder=W/arm;folder.mkdir(exist_ok=True)
 opts=base+(['-DSOR_GAME_ID=1','-DSOR1_SLICE','-DSOR1_RENDER'] if name.startswith('sor1') else ['-DSOR_GAME_ID=2'])
 opts+=['-Os' if arm.endswith('s') else '-O2']
 if arm.startswith('y'):
  cmd=[str(root/'ya'),'-specs=yaul.specs','-Iwork',*opts,'-c','work/'+name+'.c','-o',f'work/{arm}/{name}.o']
  cwd=root/'root'
 else:
  cwd=W
  if arm.startswith('mix'):
   opts+=['-flto','-ffat-lto-objects']
   inc=root/'root/opt/tool-chains/sh2eb-elf/sh2eb-elf/include'
   opts+=['-ffreestanding','-ffast-math','-nostdinc','-isystem',str(inc),'-isystem',str(J/'lib/gcc/sh2eb-elf/14.3.0/include')]
   sdk='yaul'
  else:
   inc=J/'sh2eb-elf/include';sdk='janus';opts+=['-flto','-ffat-lto-objects','-D_DEFAULT_SOURCE','-Ishim']
  opts+=['-I'+str(inc/sdk)]+['-I'+str(d) for d in sorted((inc/sdk).rglob('*')) if d.is_dir()]
  cmd=[B+'gcc','-I.',*opts,'-c',name+'.c','-o',f'{arm}/{name}.o']
 log=folder/(name+'.log')
 res=sp.run(cmd,cwd=cwd,stdout=sp.PIPE,stderr=sp.STDOUT,text=True,timeout=180)
 log.write_text(res.stdout)
 if res.returncode:return [arm,name,'FAIL','','']
 size=sp.check_output([B+'size',folder/(name+'.o')],text=True).splitlines()[-1].split()
 return [arm,name,*size[:3]]
if __name__=='__main__':
 (W/'shim').mkdir(exist_ok=True)
 (W/'shim/yaul.h').write_text('#include <janus.h>\n')
 with cf.ThreadPoolExecutor(5) as pool,open('metrics.csv','w') as f:
  w=csv.writer(f);w.writerow(['arm','unit','text','data','bss'])
  for row in pool.map(run,[(a,n) for a in sys.argv[1:] for n in units]):
   w.writerow(row);f.flush()
```

## root/work/probe.c

```
#include "sat_pak.h"
#include "sat_crc32.h"
__attribute__((section(".start"))) unsigned probe(unsigned mode){
 unsigned *idx=(unsigned*)0x06080000;
 sat_spak_t p={.index=(void*)idx,.data=(void*)(idx+4096),.count=1024};
 for(unsigned i=0;i<1024;i++){
 idx[i*4]=i*64;idx[i*4+1]=32;idx[i*4+2]=i*32;idx[i*4+3]=32;}
 if(!mode)return sat_crc32(idx,16384);
 unsigned h=0;
 for(unsigned i=0;i<1024;i++){
 uint32_t j=i*317&1023,a=j*64+(i&63),s=0,b=j&~31u;
 const unsigned char *x=mode==1?sat_spak_lookup(&p,a,&s):sat_spak_lookup_range(&p,a,&s,b,b+32);
 h=h*33+(x?(unsigned)(x-p.data)+s:7);}
 return h;
}
```

## probe.ld

```
ENTRY(_probe)
SECTIONS { . = 0x06004000; .text : { KEEP(*(.start)) *(.text*) *(.rodata*) } }
```

## run.cpp

```
#define main unused_main
#include "tests/sh2/oracle.cpp"
#undef main
int main(int argc,char**argv){
 FlatBus bus;
 std::ifstream(argv[1],std::ios::binary).read((char*)bus.ram.data()+0x4000,0x70000);
 saturn::Sh2 cpu(bus,"test");
 cpu.pc=0x06004000; cpu.pr=0x06001000;cpu.r[15]=0x060ff000;cpu.r[4]=atoi(argv[2]);
 auto t=cpu.cycles;
 for(int i=0;i<5000000;i++){
 if(cpu.pc==0x06001000){printf("%08x %d %lld\n",cpu.r[0],i,(long long)(cpu.cycles-t));return 0;}
 cpu.step();}
 return 1;
}
```

## bench.sh

```
set -eu
B=$(echo "$PWD"/janus/*/bin)/sh2eb-elf
for a in y11 mix14 j14 y11s j14s; do
 "$B-ld" --gc-sections -T probe.ld root/work/mix14/probe.o root/work/$a/sat_spak.o root/work/$a/sat_crc32.o -o "$a.elf"
 "$B-objcopy" -O binary "$a.elf" "$a.bin"
 for m in 0 1 2; do printf '%s %s ' "$a" "$m"; ./run "$a.bin" "$m"; done
done
```
