# -*- coding: utf-8 -*-
"""
kiem_tra_spec.py - so hang so trong docs/firmware-spec.md voi code.

docs/firmware-spec.md la BAN GOC DUY NHAT mo ta firmware. Script nay bat hai
loai troi:
  1. LECH  : hang so co trong spec nhung gia tri khac code
  2. THIEU : hang so co trong code nhung spec khong ghi (hoac nguoc lai)

Cach chay:
  - Tu dong: moi lan `pio run` (gan qua extra_scripts trong platformio.ini).
    Chi IN CANH BAO, khong lam hong build.
  - Bang tay:  python cong_cu/kiem_tra_spec.py      (tra ve ma 1 neu co loi)

Chi dung thu vien chuan Python (chay duoc bang python cua PlatformIO).
"""
import glob
import os
import re
import sys

GOC = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPEC = os.path.join(GOC, "docs", "firmware-spec.md")
NGUON = [os.path.join(GOC, "include", "config.h")] + sorted(glob.glob(os.path.join(GOC, "src", "*.cpp")))

# static const / static constexpr <kieu> TEN = gia_tri;
RE_CODE = re.compile(r"^\s*static\s+(?:constexpr|const)\s+[\w:]+\s+([A-Z][A-Z0-9_]+)\s*=\s*([^;]+);", re.M)
# | `TEN` | gia_tri | ...
RE_SPEC = re.compile(r"^\|\s*`([A-Z][A-Z0-9_]+)`\s*\|\s*([^|]+?)\s*\|", re.M)


def chuan_hoa(s, bang):
    """Doi chuoi gia tri (trong code hoac spec) thanh so de so sanh."""
    s = s.strip()
    if s in ("true", "false"):
        return 1.0 if s == "true" else 0.0
    s = s.replace(",", ".")
    # bo hau to kieu: 0.5f, 1000000UL, 20U
    s = re.sub(r"(?<=[0-9.])(?:[fF]|[uU][lL]?|[lL])\b", "", s)
    # thay ten hang so da biet (cho bieu thuc nhu 1000000 / SAMPLE_RATE_HZ)
    s = re.sub(r"\b[A-Z][A-Z0-9_]+\b", lambda m: repr(bang[m.group(0)]) if m.group(0) in bang else m.group(0), s)
    if not re.fullmatch(r"[0-9a-fA-FxX.+\-*/() eE]+", s):
        return None
    try:
        return float(eval(s, {"__builtins__": {}}, {}))
    except Exception:
        return None


def doc_code():
    tho = {}
    noi = {}
    for p in NGUON:
        with open(p, encoding="utf-8", errors="replace") as f:
            for ten, gt in RE_CODE.findall(f.read()):
                tho[ten] = gt
                noi[ten] = os.path.relpath(p, GOC)
    so = {}
    for _ in range(3):  # vai vong de giai bieu thuc phu thuoc hang so khac
        for ten, gt in tho.items():
            v = chuan_hoa(gt, so)
            if v is not None:
                so[ten] = v
    return tho, so, noi


def kiem_tra():
    if not os.path.exists(SPEC):
        return ["Khong tim thay " + SPEC]
    tho, so_code, noi = doc_code()
    with open(SPEC, encoding="utf-8") as f:
        spec = {}
        for ten, gt in RE_SPEC.findall(f.read()):
            spec[ten] = gt

    loi = []
    for ten, gt in spec.items():
        if ten not in tho:
            loi.append("THUA  %-28s spec ghi %s nhung code khong co hang so nay" % (ten, gt))
            continue
        a, b = chuan_hoa(gt, so_code), so_code.get(ten)
        if a is None or b is None:
            loi.append("KHONG DOC DUOC %-20s spec='%s' code='%s'" % (ten, gt, tho[ten]))
        elif abs(a - b) > 1e-6 * max(1.0, abs(b)):
            loi.append("LECH  %-28s spec = %s, code = %s (%s)" % (ten, gt, tho[ten].strip(), noi[ten]))
    for ten in tho:
        if ten not in spec:
            loi.append("THIEU %-28s co trong %s (= %s) nhung spec chua ghi" % (ten, noi[ten], tho[ten].strip()))
    return loi


def in_ket_qua(loi):
    if not loi:
        print("[kiem_tra_spec] OK - docs/firmware-spec.md khop voi code.")
        return
    print("")
    print("=" * 78)
    print("[kiem_tra_spec] CANH BAO: docs/firmware-spec.md KHONG KHOP voi code (%d muc)" % len(loi))
    print("  Sua spec cho dung code TRUOC khi viet tiep bao cao.")
    for d in loi:
        print("  - " + d)
    print("=" * 78)
    print("")


if __name__ == "__main__":
    ds = kiem_tra()
    in_ket_qua(ds)
    sys.exit(1 if ds else 0)
