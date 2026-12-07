#!/usr/bin/env python3
"""Rewrite TITLE / TITLE_ID / CONTENT_ID inside an existing PS4 param.sfo.

Usage: patch_sfo.py param.sfo --title "Doom" --title-id DOOM00001 --content-id IV0000-...
       patch_sfo.py param.sfo --list
Only string entries are touched and their reserved size is kept, so the file stays valid.
"""
import argparse, struct, sys

def parse(buf):
    magic, ver, key_off, data_off, n = struct.unpack_from("<5I", buf, 0)
    if magic != 0x46535000:
        raise SystemExit("not a PARAM.SFO file")
    entries = []
    for i in range(n):
        k, fmt, ln, mx, doff = struct.unpack_from("<HHIII", buf, 20 + 16 * i)
        end = buf.index(b"\0", key_off + k)
        entries.append(dict(name=buf[key_off + k:end].decode(), fmt=fmt, len=ln, max=mx,
                            data=data_off + doff, index=i))
    return entries

def set_string(buf, entries, key, value):
    e = next((x for x in entries if x["name"] == key), None)
    if e is None:
        raise SystemExit("entry %s not found in param.sfo" % key)
    if e["fmt"] not in (0x0004, 0x0204):
        raise SystemExit("entry %s is not a string" % key)
    raw = value.encode("utf-8")
    need = len(raw) + (1 if e["fmt"] == 0x0204 else 0)
    if need > e["max"]:
        raise SystemExit("%s too long: %d bytes, the file reserves %d" % (key, need, e["max"]))
    buf[e["data"]:e["data"] + e["max"]] = (raw + b"\0" * e["max"])[:e["max"]]
    struct.pack_into("<I", buf, 20 + 16 * e["index"] + 4, need)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("sfo")
    ap.add_argument("--title"); ap.add_argument("--title-id"); ap.add_argument("--content-id")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    buf = bytearray(open(a.sfo, "rb").read())
    entries = parse(buf)
    if a.list:
        for e in entries:
            if e["fmt"] in (0x0004, 0x0204):
                print("%-20s %s" % (e["name"], bytes(buf[e["data"]:e["data"] + e["len"]]).rstrip(b"\0").decode("utf-8", "replace")))
            else:
                print("%-20s %d" % (e["name"], struct.unpack_from("<I", buf, e["data"])[0]))
        return
    for key, val in (("TITLE", a.title), ("TITLE_ID", a.title_id), ("CONTENT_ID", a.content_id)):
        if val is not None:
            set_string(buf, entries, key, val)
    open(a.sfo, "wb").write(buf)

if __name__ == "__main__":
    main()
