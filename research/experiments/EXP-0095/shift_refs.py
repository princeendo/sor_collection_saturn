"""EXP-0095: functions whose literal pools hold a libgcc shift helper address. Usage: shift_refs.py OBJDUMP_D_OUTPUT"""
import re, bisect, collections, sys
dis=sys.argv[1]
mem={}; funcs=[]; syms={}
for line in open(dis):
    m=re.match(r'^([0-9a-f]{8}) <(.+)>:$', line)
    if m: funcs.append((int(m.group(1),16), m.group(2))); syms[m.group(2)]=int(m.group(1),16); continue
    m=re.match(r'^ *([0-9a-f]+):\t((?:[0-9a-f]{2} )+)', line)
    if m:
        a=int(m.group(1),16)
        for i,b in enumerate(m.group(2).split()): mem[a+i]=int(b,16)
funcs.sort(); starts=[f[0] for f in funcs]
lo=syms['___ashiftrt_r4_31']; hi=syms['___ashrsi3']+2
names={v:k for k,v in syms.items()}
cnt=collections.Counter()
for a in sorted(mem):
    if a%4: continue
    try: w=(mem[a]<<24)|(mem[a+1]<<16)|(mem[a+2]<<8)|mem[a+3]
    except KeyError: continue
    if lo<=w<hi:
        i=bisect.bisect_right(starts,a)-1
        cnt[(funcs[i][1], names.get(w,hex(w)))]+=1
for (f,w),n in sorted(cnt.items(), key=lambda x:(-x[1],x[0])):
    print(n, f, w)
