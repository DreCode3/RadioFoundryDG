#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 The RadioFoundry Authors
"""usb_bulk_loader: the vendor's update file for radios whose loader takes it over USB bulk endpoints (board.toml
[flash] family "usb-bulk-loader"; the format and the loader are on each board's hardware page, for the CS120D
docs/spec/hardware-cs120d.md 2.3 and 2.4).

    usb_bulk_loader.py check STOCK                       derive and check the transform from your stock file, check
                                                         that unwrapping and wrapping it again gives the same file
    usb_bulk_loader.py unwrap STOCK OUT                  the raw image inside your stock file
    usb_bulk_loader.py wrap --stock STOCK IMAGE OUT      a raw RadioFoundry image (linked for the board's app base) as
                                                         an update file, for the vendor's updater
    usb_bulk_loader.py --self-test                       synthetic files only

The file: a 128-byte header, the image under a repeating 256-byte XOR transform (index 0 at file offset 0x80), and two
trailer bytes. The vendor's updater sends file size - 0x82 bytes and reads only header bytes 0x6C to 0x6F, which must
be zero; the length at 0x14 is kept equal to the image length. The loader writes the image in 44-byte blocks from the
app base, after erasing 4 KB sectors by the block count.

The transform is the vendor's: it is never stored in this repository or in a file this tool writes. The tool takes it
from your own stock file each time (the 256 bytes at the board's mask_offset, checked by SHA-256), so wrapping needs
that file. A wrapped RadioFoundry image reveals the transform to anyone who also has the raw image: keep wrapped files
to yourself, like the stock file.

Size guard: the loader erases floor(blocks x 44 / 4096) + 1 sectors from the app base. The tool refuses an image whose
erase passes the board's write_end (the loader writes nothing there), and one whose erase passes proven_end (what the
stock update itself erases) unless --beyond-stock is given: nothing above that is known to be free until a readback of
the program flash shows it.
"""
import argparse
import hashlib
import os
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "rfoundry"))
from rfoundry import boards as rfoundryboards  # noqa: E402  (the board registry: app base and update_file)

FAMILY = "usb-bulk-loader"
HEADER = 0x80
TRAILER = 2
MASK_LEN = 256
LENGTH_AT = 0x14           # 32-bit little-endian image length (application files)
CONTROL = (0x6C, 0x70)     # the bytes the updater reads: all zero selects the 0x43/0x42/0x44 transfer
BLOCK = 44                 # image bytes per update block
SECTOR = 0x1000            # the loader's erase unit
MAX_BLOCKS = 0xFFFF        # the block count is a 16-bit field
PAD = 0xFF                 # what an erased sector reads


class UpdateFileError(Exception):
    pass


class Target:
    """A board's loader: where the image goes and how far it may reach (board.toml [flash.update_file])."""

    def __init__(self, id, app_base, write_end, proven_end, stock):
        self.id, self.app_base, self.write_end, self.proven_end = id, app_base, write_end, proven_end
        self.stock = stock      # [{"version", "size", "mask_offset", "mask_sha256"}]


def targets():
    return {b.id: Target(b.id, b.app_base, b.update_file["write_end"], b.update_file["proven_end"],
                         b.update_file["stock"])
            for b in rfoundryboards.BOARDS.values() if b.family == FAMILY and b.update_file}


def pick_target(board=None):
    t = targets()
    if board is not None:
        if board not in t:
            raise UpdateFileError("%s doesn't take this update file (boards that do: %s)" % (board, ", ".join(t) or "none"))
        return t[board]
    if len(t) != 1:
        raise UpdateFileError("name the board with --board (%s)" % ", ".join(t))
    return next(iter(t.values()))


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def xor(data, mask):
    """The transform, index 0 at the first byte of data (file offset 0x80). It is its own inverse."""
    reps = len(data) // MASK_LEN + 1
    return bytes(a ^ b for a, b in zip(data, mask * reps))


def split(f):
    """(header, payload, trailer) of an update file, checked as the vendor's updater and loader read it."""
    if len(f) < HEADER + TRAILER + 1:
        raise UpdateFileError("%d bytes: too short for an update file" % len(f))
    header, payload, trailer = f[:HEADER], f[HEADER:-TRAILER], f[-TRAILER:]
    if any(header[CONTROL[0]:CONTROL[1]]):
        raise UpdateFileError("header bytes 0x6C-0x6F aren't zero: the updater would pick another transfer")
    return header, payload, trailer


def stock_profile(target, f):
    for p in target.stock:
        if p["size"] == len(f):
            return p
    raise UpdateFileError("%d bytes: not a stock file %s knows (%s)" % (
        len(f), target.id, ", ".join("%s, %d bytes" % (p["version"], p["size"]) for p in target.stock)))


def derive_mask(target, stock):
    """The transform from the owner's stock file: the 256 bytes at the profile's mask_offset, a cycle that starts at
    index 0 inside the zero-filled end of the image, checked by its SHA-256. Returns (profile, mask)."""
    prof = stock_profile(target, stock)
    _, payload, _ = split(stock)
    off = prof["mask_offset"]
    if (off - HEADER) % MASK_LEN or off < HEADER or off + MASK_LEN > HEADER + len(payload):
        raise UpdateFileError("mask_offset 0x%X isn't a whole cycle at index 0 inside the image" % off)
    mask = stock[off:off + MASK_LEN]
    if sha256(mask) != prof["mask_sha256"]:
        raise UpdateFileError("the transform derived from this file doesn't match %s %s's SHA-256: is it the stock "
                              "file, unmodified?" % (target.id, prof["version"]))
    # the derivation assumes the image is zero from there to its end: check the rest of that region
    tail = xor(payload[off - HEADER:], mask)
    if any(tail):
        raise UpdateFileError("the image isn't zero after mask_offset: the derivation doesn't hold for this file")
    return prof, mask


def unwrap(f, mask):
    """The raw image inside an update file."""
    header, payload, _ = split(f)
    n = struct.unpack_from("<I", header, LENGTH_AT)[0]
    if n != len(payload):
        raise UpdateFileError("the header's length (%d) isn't the image's (%d)" % (n, len(payload)))
    return xor(payload, mask)


def blocks(n):
    return (n + BLOCK - 1) // BLOCK


def erase_end(target, n):
    """The end of what the loader erases for an image of n bytes (one sector more when n is sector aligned)."""
    return target.app_base + (blocks(n) * BLOCK // SECTOR + 1) * SECTOR


def check_size(target, n, beyond_stock=False):
    """Refuse an image the loader can't take, or that reaches past the proven area without beyond_stock."""
    if n == 0:
        raise UpdateFileError("the image is empty")
    end = erase_end(target, n)
    if blocks(n) > MAX_BLOCKS or end > target.write_end:
        raise UpdateFileError("%d bytes: the erase would end at 0x%08X, past 0x%08X, where the loader stops writing "
                              "(at most %d bytes)" % (n, end, target.write_end, max_image(target, target.write_end)))
    if end > target.proven_end and not beyond_stock:
        raise UpdateFileError("%d bytes: the erase would end at 0x%08X, past 0x%08X, the end of what the stock update "
                              "erases (at most %d bytes). Nothing above it is known to be free; --beyond-stock "
                              "writes there anyway" % (n, end, target.proven_end, max_image(target, target.proven_end)))
    return end


def max_image(target, limit):
    """The largest image (whole blocks) whose erase ends at or below limit."""
    sectors = (limit - target.app_base) // SECTOR       # erase_end = base + (blocks*44//4096 + 1) * 4096 <= limit
    return (sectors * SECTOR - 1) // BLOCK * BLOCK


def wrap(raw, mask, header, trailer=b"\0\0", pad=True):
    """An update file around raw: header (the stock file's, with the length set), the transformed image, trailer.
    pad fills the last block with 0xFF, so the loader's 44-byte write of it programs nothing unknown."""
    if pad and len(raw) % BLOCK:
        raw = raw + bytes([PAD]) * (BLOCK - len(raw) % BLOCK)
    if len(header) != HEADER or len(trailer) != TRAILER:
        raise UpdateFileError("header or trailer of the wrong size")
    h = bytearray(header)
    h[CONTROL[0]:CONTROL[1]] = bytes(CONTROL[1] - CONTROL[0])
    struct.pack_into("<I", h, LENGTH_AT, len(raw))
    return bytes(h) + xor(raw, mask) + trailer


def round_trip(target, stock):
    """Unwrap the stock file and wrap it again with its own header and trailer: the same file, byte for byte."""
    prof, mask = derive_mask(target, stock)
    header, _, trailer = split(stock)
    raw = unwrap(stock, mask)
    again = wrap(raw, mask, header, trailer, pad=False)
    if again != stock:
        raise UpdateFileError("unwrapping and wrapping the stock file again doesn't give the same file")
    return prof, raw


def looks_wrapped(target, data):
    return any(p["size"] == len(data) for p in target.stock)


# self-test: synthetic files only (random transform, made-up image and header)
def self_test():
    import random
    fails = []

    def check(cond, what):
        if not cond:
            fails.append(what)
            print("FAIL:", what)

    def refused(fn, what):
        try:
            fn()
        except UpdateFileError:
            return
        check(False, what + ": not refused")

    rng = random.Random(1206)
    mask = bytes(rng.randrange(256) for _ in range(MASK_LEN))
    image = bytes(rng.randrange(256) for _ in range(5000)) + bytes(1000)     # a zero-filled end, as the stock image
    header = bytearray(rng.randrange(1, 256) for _ in range(HEADER))
    header[CONTROL[0]:CONTROL[1]] = bytes(4)
    struct.pack_into("<I", header, LENGTH_AT, len(image))
    stock = bytes(header) + xor(image, mask) + b"\x5A\xA5"
    off = HEADER + (5000 // MASK_LEN + 1) * MASK_LEN
    base = 0x0300C000
    t = Target("test", base, base + 0x1F4000, base + 0x81000,
               [{"version": "T1", "size": len(stock), "mask_offset": off, "mask_sha256": sha256(mask)}])

    prof, m = derive_mask(t, stock)
    check(m == mask and prof["version"] == "T1", "derive the transform")
    check(unwrap(stock, m) == image, "unwrap")
    p2, raw = round_trip(t, stock)
    check(raw == image, "round trip")

    bad = [dict(t.stock[0])]
    bad[0]["mask_sha256"] = "0" * 64
    refused(lambda: derive_mask(Target("t", base, t.write_end, t.proven_end, bad), stock), "wrong transform hash")
    refused(lambda: derive_mask(t, stock + b"\0"), "unknown size")
    odd = [dict(t.stock[0], mask_offset=off + 1)]
    refused(lambda: derive_mask(Target("t", base, t.write_end, t.proven_end, odd), stock), "mask offset not at index 0")
    early = [dict(t.stock[0], mask_offset=HEADER, mask_sha256=sha256(stock[HEADER:HEADER + MASK_LEN]))]
    refused(lambda: derive_mask(Target("t", base, t.write_end, t.proven_end, early), stock),
            "derivation over a nonzero image")
    ctl = bytearray(stock)
    ctl[0x6D] = 1
    refused(lambda: split(bytes(ctl)), "control bytes nonzero")
    ln = bytearray(stock)
    struct.pack_into("<I", ln, LENGTH_AT, len(image) + 1)
    refused(lambda: unwrap(bytes(ln), mask), "header length differs")

    mine = bytes(rng.randrange(256) for _ in range(1001))
    f = wrap(mine, mask, bytes(header))
    check(len(f) == HEADER + 1012 + TRAILER and (len(f) - 0x82) % BLOCK == 0, "padded to whole blocks")
    out = unwrap(f, mask)
    check(out[:1001] == mine and out[1001:] == bytes([PAD]) * 11, "own image round trip, 0xFF padding")
    check(struct.unpack_from("<I", f, LENGTH_AT)[0] == 1012 and f[-2:] == b"\0\0", "length field and trailer")
    check(f[:LENGTH_AT] == bytes(header[:LENGTH_AT]), "the rest of the header kept")

    # the guard: A65-sized numbers (stock erase ends 0x0308D000; loader stops at 0x03200000)
    real = Target("r", base, 0x03200000, 0x0308D000, [])
    check(erase_end(real, 0x8068C) == 0x0308D000, "the stock image's erase extent")
    check(max_image(real, real.write_end) == 46545 * BLOCK, "46,545 blocks fit below the loader's limit")
    check(check_size(real, 46545 * BLOCK, beyond_stock=True) == 0x03200000, "the largest image")
    refused(lambda: check_size(real, 46545 * BLOCK + 1, beyond_stock=True), "one byte past the loader's limit")
    n = max_image(real, real.proven_end)
    check(erase_end(real, n) <= real.proven_end < erase_end(real, n + 1), "max_image at the proven end")
    check(check_size(real, n) <= real.proven_end, "an image inside the proven area")
    refused(lambda: check_size(real, n + 1), "an image past the proven area")
    check(check_size(real, n + 1, beyond_stock=True) > real.proven_end, "--beyond-stock")
    check(erase_end(real, 4096 * 11) == base + 12 * SECTOR, "a sector-aligned image erases one more sector")
    refused(lambda: check_size(real, 0), "an empty image")

    print("usb_bulk_loader self-test %s (%d failure%s)" % ("PASSED" if not fails else "FAILED", len(fails),
                                                          "" if len(fails) == 1 else "s"))
    return 0 if not fails else 1


def read(path):
    with open(path, "rb") as fh:
        return fh.read()


def write(path, data):
    with open(path, "wb") as fh:
        fh.write(data)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--self-test", action="store_true", help="test with synthetic files")
    ap.add_argument("--board", help="the board (default: the only one that takes this file)")
    sub = ap.add_subparsers(dest="cmd")
    c = sub.add_parser("check", help="derive and check the transform from a stock file, and round-trip it")
    c.add_argument("stock")
    u = sub.add_parser("unwrap", help="the raw image inside a stock file")
    u.add_argument("stock")
    u.add_argument("out")
    w = sub.add_parser("wrap", help="a raw image as an update file")
    w.add_argument("--stock", required=True, help="your stock update file (the transform and header come from it)")
    w.add_argument("--beyond-stock", action="store_true",
                   help="allow an image whose erase passes the end of what the stock update erases")
    w.add_argument("image")
    w.add_argument("out")
    a = ap.parse_args(argv)
    if a.self_test:
        return self_test()
    if not a.cmd:
        ap.print_help()
        return 2
    try:
        t = pick_target(a.board)
        stock = read(a.stock)
        if a.cmd == "check":
            prof, raw = round_trip(t, stock)
            print("%s: stock %s, %d bytes; transform SHA-256 matches; image %d bytes, 0x%08X to 0x%08X; erase to "
                  "0x%08X; unwrap and wrap give the same file" % (t.id, prof["version"], len(stock), len(raw),
                                                                  t.app_base, t.app_base + len(raw),
                                                                  erase_end(t, len(raw))))
        elif a.cmd == "unwrap":
            _, mask = derive_mask(t, stock)
            write(a.out, unwrap(stock, mask))
            print("wrote %s" % a.out)
        else:
            raw = read(a.image)
            if looks_wrapped(t, raw):
                raise UpdateFileError("%s has a stock file's size: pass a raw image" % a.image)
            prof, mask = derive_mask(t, stock)
            end = check_size(t, len(raw), a.beyond_stock)
            header, _, _ = split(stock)
            f = wrap(raw, mask, header)
            write(a.out, f)
            print("wrote %s: %d bytes, %d blocks from 0x%08X; the loader erases to 0x%08X" % (
                a.out, len(f), blocks(len(raw)), t.app_base, end))
    except (UpdateFileError, OSError) as e:
        print("usb_bulk_loader: %s" % e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
