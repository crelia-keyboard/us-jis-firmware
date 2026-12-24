#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Offline, exact-image builder. No USB, download, or flash operations."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

BASE = 0x08000000
FLASH_SIZE = 0x40000
PROFILES = {
    "k3-he-ansi-v102": {
        "stock": "1bdec1cfd0be8fb184e6721f60ce5ab7ffc4a2a2cfcbd189b66843dd0e28652f",
        "extension": "7b57f7552753c3a46ee1387c46600731535c698e558ab07070ed27319b607240",
        "full": "bf49c3d8221226be7d9273cdc6a5b0842d9e9f6d5b752bf952dfe57ca5476791",
        "hex": "181165a88901a36f04046c117ff3e667edb1380793b89a2915a852dfb43b801d",
        "restore": "0d73380bd54c8509c55887053b0b79a1f8e04735c75e019bfe9bd56e7c55e3d9",
        "address": BASE + 0x19000, "size": 648,
    },
    "flow2-84-ansi-v16": {
        "stock": "f8eae6e99b2d9d2ef412613262049241b2fced4164c101bfcd93f5c24e777cc9",
        "extension": "8e5f15c0e8d2315b38edd044ae8173d3621ba73c5990f98bb9763d9c32817821",
        "full": "1860667be81c7c0c24a47870f66e628f90e79f7d8cd375ee8a50721622b82c92",
        "hex": "ea863e182ff565a06ec585b7e4dd3766f4cd17ac6b62ab369c6eaa39e527d73b",
        "address": BASE + 61860, "size": 946,
    },
}

def require(ok, message):
    if not ok:
        raise ValueError(message)

def sha(data):
    return hashlib.sha256(data).hexdigest()

def read_exact(path, size):
    with path.open("rb") as f:
        data = f.read(size + 1)
    require(len(data) == size, f"{path.name}: expected exactly {size} bytes")
    return data

def extract_text(path, spec):
    with path.open("rb") as f:
        d = f.read(2 * 1024 * 1024 + 1)
    require(len(d) <= 2 * 1024 * 1024, "ELF too large")
    require(len(d) >= 52 and d[:7] == b"\x7fELF\x01\x01\x01", "expected ELF32 little endian")
    require(struct.unpack_from("<H", d, 18)[0] == 40, "expected ARM ELF")
    shoff = struct.unpack_from("<I", d, 32)[0]
    entsize, count, index = struct.unpack_from("<HHH", d, 46)
    require(entsize == 40 and 0 < count <= 256 and index < count and shoff + entsize*count <= len(d), "invalid section table")
    sh = [struct.unpack_from("<10I", d, shoff+i*entsize) for i in range(count)]
    strings = sh[index]
    require(strings[4] + strings[5] <= len(d), "invalid section names")
    names = d[strings[4]:strings[4]+strings[5]]
    matches = []
    for s in sh:
        require(s[0] < len(names), "invalid section name")
        end = names.find(b"\0", s[0])
        require(end >= 0, "unterminated section name")
        if names[s[0]:end] == b".text":
            matches.append(s)
    require(len(matches) == 1, "expected exactly one .text")
    s = matches[0]
    require(s[3] == spec["address"] and s[5] == spec["size"] and s[4] + s[5] <= len(d), "wrong extension address/size")
    ext = d[s[4]:s[4]+s[5]]
    require(sha(ext) == spec["extension"], "extension does not match the tested build.")
    return ext

def branch(src, dst, link=True):
    delta = dst-src-4
    require(delta % 2 == 0 and -(1<<24) <= delta < (1<<24), "branch out of range")
    val = delta & 0x1ffffff
    s, i1, i2 = (val>>24)&1, (val>>23)&1, (val>>22)&1
    return struct.pack("<HH", 0xf000|(s<<10)|((val>>12)&0x3ff),
        (0xd000 if link else 0x9000)|((~(i1^s)&1)<<13)|((~(i2^s)&1)<<11)|((val>>1)&0x7ff))

def replace(p, off, expected, new):
    require(p[off:off+len(expected)] == expected and len(expected) == len(new), f"unexpected bytes at 0x{BASE+off:08x}")
    p[off:off+len(expected)] = new

def record(addr, typ, data):
    raw = bytes([len(data)]) + struct.pack(">H", addr) + bytes([typ]) + data
    return ":"+(raw + bytes([-sum(raw)&255])).hex().upper()

def sparse_hex(data, pages):
    upper = None
    lines = []
    for page in pages:
        for i in range(page, page+2048, 16):
            addr = BASE+i
            if addr>>16 != upper:
                upper = addr>>16
                lines.append(record(0, 4, struct.pack(">H", upper)))
            lines.append(record(addr&65535, 0, data[i:i+16]))
    lines.append(record(0, 1, b""))
    return ("\n".join(lines)+"\n").encode("ascii")

def flow_hex(data):
    lines = [record(0,4,b"\x08\x00")]
    lines.extend(record(i,0,data[i:i+16]) for i in range(0,len(data),16))
    lines.extend([record(0,5,(BASE+0x1b9).to_bytes(4,"big")),record(0,1,b"")])
    return ("\r\n".join(lines)+"\r\n").encode("ascii")

def build(profile, stock, second, elf):
    spec = PROFILES[profile]
    require(stock == second, "two independently obtained backups differ")
    require(sha(stock) == spec["stock"], "unknown stock image. Do not force or loosen this check.")
    ext = extract_text(elf, spec)
    p = bytearray(stock)
    if profile == "k3-he-ansi-v102":
        require(p[0x19000:0x19800] == b"\xff"*2048, "extension page is not erased")
        replace(p,0x8e30,bytes.fromhex("01207047"),branch(BASE+0x8e30,BASE+0x19000,False))
        replace(p,0xae66,bytes.fromhex("fff74dfc"),branch(BASE+0xae66,BASE+0x19136))
        for off in (0x2a8,0x11264,0x17310,0x17314,0x17318):
            replace(p,off,struct.pack("<I",0x2000b4f8),struct.pack("<I",0x2000b520))
        p[0x19000:0x19000+len(ext)] = ext
        pages = sorted({i//2048*2048 for i,(old,new) in enumerate(zip(stock,p)) if old!=new})
        require(pages == [0,0x8800,0xa800,0x11000,0x17000,0x19000], "wrong page set")
        out = {"candidate.hex":sparse_hex(p,pages),"restore_same_device.hex":sparse_hex(stock,pages)}
        require(sha(out["restore_same_device.hex"]) == spec["restore"], "unexpected recovery HEX")
    else:
        require(sha(p[:61860]) == "9eef94b15c35f199c543afbee6c578df8dbdd7c85ccb8f31be3a26d8c2e2039d" and not any(p[61860:]), "wrong v16 prefix or suffix")
        replace(p,0x55aa,bytes.fromhex("fdf741f8"),branch(BASE+0x55aa,BASE+61860))
        replace(p,0x72ee,bytes.fromhex("fff7edff"),branch(BASE+0x72ee,0x0800f37c))
        for off in (0x1a4,0xe930,0xe934,0xe938,0xab08):
            require(struct.unpack_from("<I",p,off)[0] in (0x200049bc,0x200049c0),"RAM boundary mismatch")
            struct.pack_into("<I",p,off,0x200049f0)
        p[61860:61860+len(ext)] = ext
        require(not any(p[62976:]), "unexpected suffix")
        out = {"candidate.hex":flow_hex(p[:62976])}
        # The reference stock HEX is obtained from the manufacturer, not regenerated or redistributed.
    require(sha(p) == spec["full"], "full output failed exact match")
    require(sha(out["candidate.hex"]) == spec["hex"], "HEX failed exact match")
    out["manifest.json"] = (json.dumps({"profile":profile,"stock_sha256":sha(stock),
        "expected_full_readback_sha256":sha(p),"candidate_hex_sha256":sha(out["candidate.hex"]),
        "warning":"Experimental. No hardware access by builder. Keep inputs and generated HEX private."},indent=2)+"\n").encode()
    return out

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile",choices=PROFILES,required=True)
    parser.add_argument("--before",type=Path,required=True)
    parser.add_argument("--second",type=Path,required=True)
    parser.add_argument("--elf",type=Path,required=True)
    parser.add_argument("--output-dir",type=Path,required=True)
    args = parser.parse_args()
    try:
        require(args.before.resolve() != args.second.resolve(), "provide two distinct independently read backup files")
        require(not args.output_dir.exists(), "output already exists")
        a,b=read_exact(args.before,FLASH_SIZE),read_exact(args.second,FLASH_SIZE)
        out=build(args.profile,a,b,args.elf)
        args.output_dir.mkdir(parents=False,exist_ok=False)
        for name,data in out.items():
            with (args.output_dir/name).open("xb") as f:
                f.write(data)
        print("PASS: exact local inputs and output identities. Does not authorize a hardware write.")
    except (ValueError,OSError,struct.error) as exc:
        raise SystemExit(f"STOP: {exc}") from None

if __name__=="__main__":
    main()
