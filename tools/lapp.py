#!/usr/bin/env python3
"""LUMOS .lapp paketleyici — uygulama/oyun dosyasi uretir.

Format: ZIP (stdlib zipfile), icinde:
  lumos-app.json  -> manifest {name, version, sdk, entry, files}
  <kaynak dosyalar>

Kullanim:
  python3 tools/lapp.py build uygulama/ -o uyg.lapp
  python3 tools/lapp.py info uyg.lapp
"""
import argparse
import json
import os
import sys
import zipfile

MANIFEST = "lumos-app.json"
SDK_TYPES = ("android", "console")


def cmd_build(args):
    src = args.src.rstrip("/")
    if not os.path.isdir(src):
        print(f"lapp: klasor yok: {src}", file=sys.stderr)
        return 1
    man_path = os.path.join(src, MANIFEST)
    if not os.path.exists(man_path):
        print(f"lapp: {MANIFEST} yok (ornek: sdk/android/lumos-app.json)",
              file=sys.stderr)
        return 1
    with open(man_path, "r", encoding="utf-8") as f:
        man = json.load(f)
    for key in ("name", "version", "sdk", "entry"):
        if key not in man:
            print(f"lapp: manifest'te '{key}' eksik", file=sys.stderr)
            return 1
    if man["sdk"] not in SDK_TYPES:
        print(f"lapp: sdk tipi '{man['sdk']}' gecersiz {SDK_TYPES}",
              file=sys.stderr)
        return 1
    if not os.path.exists(os.path.join(src, man["entry"])):
        print(f"lapp: entry dosyasi yok: {man['entry']}", file=sys.stderr)
        return 1

    out = args.out or (os.path.basename(src) + ".lapp")
    files = []
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
        for root, _dirs, names in os.walk(src):
            for n in sorted(names):
                if n == MANIFEST:
                    continue
                full = os.path.join(root, n)
                rel = os.path.relpath(full, src)
                z.write(full, rel)
                files.append(rel)
        man["files"] = sorted(files)
        z.writestr(MANIFEST, json.dumps(man, ensure_ascii=False, indent=2))
    print(f"lapp: {out} ({len(files)+1} dosya, sdk={man['sdk']}, "
          f"{os.path.getsize(out)} bayt)")
    return 0


def cmd_info(args):
    if not zipfile.is_zipfile(args.package):
        print("lapp: gecersiz paket (ZIP degil)", file=sys.stderr)
        return 1
    with zipfile.ZipFile(args.package) as z:
        if MANIFEST not in z.namelist():
            print("lapp: manifest yok", file=sys.stderr)
            return 1
        man = json.loads(z.read(MANIFEST))
        print(f"ad:      {man.get('name')}")
        print(f"surum:   {man.get('version')}")
        print(f"sdk:     {man.get('sdk')}")
        print(f"entry:   {man.get('entry')}")
        print(f"dosyalar ({len(man.get('files', []))}):")
        for n in man.get("files", []):
            print(f"  - {n}")
    return 0


def main():
    ap = argparse.ArgumentParser(description="LUMOS .lapp paketleyici")
    sub = ap.add_subparsers(dest="cmd", required=True)
    b = sub.add_parser("build", help="klasorden .lapp uret")
    b.add_argument("src")
    b.add_argument("-o", "--out", default=None)
    b.set_defaults(func=cmd_build)
    i = sub.add_parser("info", help="paket ozeti goster")
    i.add_argument("package")
    i.set_defaults(func=cmd_info)
    args = ap.parse_args()
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
