"""EXP-0096: raise translator profile weights to measured interpreted work.
Usage: raise_profile.py PROFILE ENTRIES SCALE > NEW_PROFILE
ENTRIES is hist_entries.py output; each entry's weight becomes at least
SCALE times its interpreted weight (the profile sums three routes). The
frame wait loop (001A4E/001A52) stays out, as in EXP-0068."""
import sys
prof, header = {}, []
for l in open(sys.argv[1]):
    if l.startswith('#') or not l.strip():
        header.append(l.rstrip('\n')); continue
    a, w = l.split(); prof[a] = int(w)
scale = int(sys.argv[3]); raised = added = 0
for l in open(sys.argv[2]):
    a, w = l.split()[:2]
    if a in ('001A4E', '001A52'): continue
    w = int(w) * scale
    if a not in prof: prof[a] = w; added += 1
    elif w > prof[a]: prof[a] = w; raised += 1
for h in header: print(h)
print(f"# EXP-0096: weights raised to {scale} x the interpreted work of the air")
print(f"# route on the EXP-0095 tree (MDRT_STEP_HIST, hist_entries.py):")
print(f"# {raised} raised, {added} added.")
for a, w in sorted(prof.items(), key=lambda kv: (-kv[1], kv[0])):
    print(a, w)
print(f"raised {raised} added {added}", file=sys.stderr)
