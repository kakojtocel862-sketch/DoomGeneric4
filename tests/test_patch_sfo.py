import os, struct, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "..", "tools", "patch_sfo.py")

def build_sfo(items):
    """items: (key, kind, value, maxlen). Minimal PARAM.SFO writer for the test."""
    keys, idx, data = b"", b"", b""
    for key, kind, value, mx in items:
        k = len(keys); keys += key.encode() + b"\0"
        if kind == "s":
            raw = value.encode() + b"\0"; fmt = 0x0204; ln = len(raw); body = raw.ljust(mx, b"\0")
        else:
            fmt = 0x0404; ln = 4; mx = 4; body = struct.pack("<I", value)
        idx += struct.pack("<HHIII", k, fmt, ln, mx, len(data)); data += body
    key_off = 20 + len(idx)
    keys += b"\0" * ((-len(keys)) % 4)
    data_off = key_off + len(keys)
    return struct.pack("<5I", 0x46535000, 0x101, key_off, data_off, len(items)) + idx + keys + data

def run(*args):
    return subprocess.run([sys.executable, TOOL, *args], capture_output=True, text=True)

with tempfile.TemporaryDirectory() as d:
    p = os.path.join(d, "param.sfo")
    open(p, "wb").write(build_sfo([("APP_VER", "s", "01.00", 8), ("CATEGORY", "s", "gd", 4),
        ("CONTENT_ID", "s", "IV0000-PSPS00001_00-PSPSPLAYER000000", 48),
        ("SYSTEM_VER", "i", 0, 4), ("TITLE", "s", "PsPs Player", 128), ("TITLE_ID", "s", "PSPS00001", 12)]))
    r = run(p, "--title", "Doom (Freedoom)", "--title-id", "DOOM00001",
            "--content-id", "IV0000-DOOM00001_00-DOOMPS4000000000")
    assert r.returncode == 0, r.stderr
    out = run(p, "--list").stdout
    assert "Doom (Freedoom)" in out and "DOOM00001" in out and "DOOMPS4000000000" in out, out
    assert "01.00" in out and "gd" in out and "SYSTEM_VER" in out        # untouched entries survive
    assert len(open(p, "rb").read()) == len(build_sfo([("APP_VER", "s", "01.00", 8), ("CATEGORY", "s", "gd", 4),
        ("CONTENT_ID", "s", "x", 48), ("SYSTEM_VER", "i", 0, 4), ("TITLE", "s", "x", 128), ("TITLE_ID", "s", "x", 12)]))
    bad = run(p, "--title-id", "WAY_TOO_LONG_TITLE_ID")
    assert bad.returncode != 0 and "too long" in bad.stderr
print("patch_sfo: all tests passed")
