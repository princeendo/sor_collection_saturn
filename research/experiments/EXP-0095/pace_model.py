"""EXP-0095: step-ahead pacing replayed on a run's frame costs (local/exp95/rom.csv, frame_records csv of EXP-0094's rom run), scaled."""
import csv, math, sys
rows=list(csv.DictReader(open('local/exp95/rom.csv')))
R=3507
cost=[int(r['step'])+int(r['conv']) for r in rows]
vb=[int(r['vblanks']) for r in rows]
def sim(c, k):
    # frame i may start once frame i-1 is ready and no earlier than k refreshes before i-1's slot
    ready=0.0; slot=0; lost=[]
    for x in c:
        start=max(ready, (slot-k)*R)
        ready=start+x
        s=max(slot+1, math.ceil(ready/R))
        lost.append(s-slot-1); slot=s
    return lost
lo,hi=94239,105787
play=lambda L: sum(v for i,v in enumerate(L) if i>=514 and cost[i]<=2*R)
meas=[v-1 for v in vb]
print('measured: route', play(meas), 'sway', sum(meas[lo-1:hi-1]))
for k in (0,1,2):
    L=sim(cost,k); print(f'model k={k}: route', play(L), 'sway', sum(L[lo-1:hi-1]))
print('scale  route  sway  (k=1)')
for s in [1.06,1.04,1.03,1.02,1.0,0.98,0.96,0.95,0.94,0.93,0.92,0.91,0.90,0.89,0.88,0.87,0.86,0.85,0.84,0.82,0.80]:
    L=sim([x*s for x in cost],1)
    print(f'{s:.2f} {play(L):6d} {sum(L[lo-1:hi-1]):5d}')
