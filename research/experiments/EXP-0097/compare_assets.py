"""EXP-0097: images and data for the Genesis/Saturn comparison page.
Usage: compare_assets.py PIC_DIR OUT_DIR STAGES_FILE
Writes OUT_DIR/img/{host,saturn,diff}-FRAME.png (320x224; the Saturn frame
cropped at offset 0,8) and OUT_DIR/checkpoints.json."""
import json, sys
from pathlib import Path
sys.path.insert(0, ".")
from tools.saturn.ppm_tools import read_ppm, write_png
from tools.saturn.picture_compare import compare, diff_image

pic, out, stages = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
starts = [(int(r.split()[0]), r.split()[1] + "/" + r.split()[2]) for r in stages.read_text().splitlines() if r.strip()]
def area(f):
    return [a for s, a in starts if s <= f][-1]
rows = []
for sat in sorted(pic.glob("base-*.ppm"), key=lambda p: int(p.stem.split("-")[1])):
    f = int(sat.stem.split("-")[1])
    hostp = pic / f"host-{f}.ppm"
    if not hostp.exists():
        continue
    host = read_ppm(hostp)
    s = read_ppm(sat)
    sw = s[0]
    crop = b"".join(s[2][3 * ((y + 8) * sw) : 3 * ((y + 8) * sw + 320)] for y in range(224))
    write_png(out / "img" / f"host-{f}.png", 320, 224, host[2])
    write_png(out / "img" / f"saturn-{f}.png", 320, 224, crop)
    write_png(out / "img" / f"diff-{f}.png", 320, 224, diff_image(host, s, (0, 8)))
    n = compare(host, s, (0, 8))
    rows.append({"frame": f, "area": area(f), "mismatched": n, "total": 320 * 224})
    print(f, area(f), n)
(out / "checkpoints.json").write_text(json.dumps(rows))
