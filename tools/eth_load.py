#!/usr/bin/env python3
"""
eth_load.py - File loader into the board's DDR3 over Ethernet (PC side).
Board side: eth_load.c. The protocol is described at the top of eth_load.c.

Examples:
  python3 eth_load.py --file ../data/stories15M.bin --iface enp0s31f6
  python3 eth_load.py --random-mb 8 --mbps 40 --iface enp0s31f6

Prerequisite (once):
  sudo ip neigh replace 192.168.2.27 lladdr 00:0a:35:02:22:5e dev <iface>
"""
import argparse
import math
import random
import socket
import struct
import time
import zlib

PAYLOAD = 1448
DATA_HDR = struct.Struct("<IIIIIH")        # magic session seq nframes size pad = 22 B
QUERY = struct.Struct("<IIII")             # magic session nframes size
NACK_HDR = struct.Struct("<IIIHHHH")       # magic session total idx flags count pad = 20 B
DONE = struct.Struct("<IIIIIIII")          # magic session size crc crc_ms uniq dup queries

MAGIC_DATA = 0x31444C4C
MAGIC_QUERY = 0x31514C4C
MAGIC_NACK = 0x314E4C4C
MAGIC_DONE = 0x31464C4C

# Full frame on the wire: 14+20+8+1470+4 FCS + 8 preamble + 12 IFG = 1536 B
WIRE_BYTES_FULL = 14 + 20 + 8 + DATA_HDR.size + PAYLOAD + 4 + 8 + 12


def read_stat(iface, name):
    try:
        with open(f"/sys/class/net/{iface}/statistics/{name}") as fh:
            return int(fh.read())
    except (OSError, TypeError):
        return None


class Loader:
    def __init__(self, args, data):
        self.a = args
        self.data = data
        self.size = len(data)
        self.nframes = math.ceil(self.size / PAYLOAD)
        self.session = random.getrandbits(32)
        self.dest = (args.ip, args.port)
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.sock.bind(("", 0))
        mv = memoryview(data)
        self.pkts = [
            DATA_HDR.pack(MAGIC_DATA, self.session, s, self.nframes, self.size, 0)
            + mv[s * PAYLOAD:(s + 1) * PAYLOAD]
            for s in range(self.nframes)
        ]
        self.gap_ns = (int(WIRE_BYTES_FULL * 8 / (args.mbps * 1e6) * 1e9)
                       if args.mbps > 0 else 0)
        self.sent = 0

    def send_frames(self, seqs):
        pc = time.perf_counter_ns
        last = pc() - self.gap_ns
        for s in seqs:
            if self.gap_ns:
                nxt = last + self.gap_ns
                while pc() < nxt:
                    pass
            while True:
                try:
                    self.sock.sendto(self.pkts[s], self.dest)
                    break
                except OSError:
                    time.sleep(0.0001)
            last = pc()
            self.sent += 1

    def drain(self):
        """Discard late replies left over from previous queries."""
        self.sock.setblocking(False)
        try:
            while True:
                self.sock.recv(2048)
        except (BlockingIOError, OSError):
            pass
        self.sock.setblocking(True)

    def query(self):
        """Send QUERY; returns (total_missing, list) or None (no reply)."""
        q = QUERY.pack(MAGIC_QUERY, self.session, self.nframes, self.size)
        # A query sent right behind the last data frames may arrive while both
        # RX buffers on the board are full and get dropped; wait briefly so the
        # board can catch up.
        time.sleep(self.a.query_delay)
        for attempt in range(self.a.retries):
            self.drain()
            self.sock.sendto(q, self.dest)
            got = {}
            total = None
            last_idx = None
            deadline = time.monotonic() + self.a.reply_timeout
            while time.monotonic() < deadline:
                self.sock.settimeout(max(0.001, deadline - time.monotonic()))
                try:
                    d = self.sock.recv(2048)
                except socket.timeout:
                    break
                if len(d) < NACK_HDR.size:
                    continue
                m, sess, tot, idx, flags, cnt, _ = NACK_HDR.unpack_from(d)
                if m != MAGIC_NACK or sess != self.session:
                    continue
                total = tot
                got[idx] = struct.unpack_from(f"<{cnt}I", d, NACK_HDR.size)
                if flags & 1:
                    last_idx = idx
                if last_idx is not None and all(i in got for i in range(last_idx + 1)):
                    lst = [s for i in range(last_idx + 1) for s in got[i]]
                    return total, lst
            if got:
                # Some NACK packets were lost; the missing frames listed in the
                # ones that arrived are still valid. The rest will be listed
                # again in the next query.
                lst = [s for i in sorted(got) for s in got[i]]
                if total == 0 or lst:
                    return total, lst
            print(f"  no reply to query (attempt {attempt + 1}/{self.a.retries})")
        return None

    def wait_done(self):
        """After 0 missing is reported, wait for DONE from the board (the board
        is computing the CRC). DONE may get lost: QUERY is repeated every
        done_poll seconds; the board computes the CRC once and answers later
        queries with the stored result."""
        q = QUERY.pack(MAGIC_QUERY, self.session, self.nframes, self.size)
        deadline = time.monotonic() + self.a.crc_timeout
        next_poll = time.monotonic() + self.a.done_poll
        while time.monotonic() < deadline:
            now = time.monotonic()
            if now >= next_poll:
                self.sock.sendto(q, self.dest)
                next_poll = now + self.a.done_poll
            self.sock.settimeout(max(0.001, min(deadline, next_poll) - now))
            try:
                d = self.sock.recv(2048)
            except socket.timeout:
                continue
            if len(d) >= DONE.size:
                f = DONE.unpack_from(d)
                if f[0] == MAGIC_DONE and f[1] == self.session:
                    return f
        return None

    def run(self):
        crc = zlib.crc32(self.data) & 0xFFFFFFFF
        print(f"size={self.size} nframes={self.nframes} payload={PAYLOAD} "
              f"crc32=0x{crc:08x} session=0x{self.session:08x}")
        print(f"target={self.dest} rate={self.a.mbps} Mbit/s")
        tx0 = read_stat(self.a.iface, "tx_packets")

        t0 = time.monotonic()
        self.send_frames(range(self.nframes))
        t_pass1 = time.monotonic() - t0
        print(f"pass 1: {self.nframes} frames, {t_pass1:.2f} s")

        rounds = 0
        while True:
            r = self.query()
            if r is None:
                raise SystemExit("ERROR: board does not respond to queries")
            total, lst = r
            if total == 0:
                break
            rounds += 1
            if rounds > self.a.max_rounds:
                raise SystemExit(f"ERROR: not completed within {self.a.max_rounds} rounds "
                                 f"(missing={total})")
            print(f"round {rounds}: missing={total}, resent={len(lst)}")
            self.send_frames(lst)
        t_xfer = time.monotonic() - t0
        print(f"transfer complete: {t_xfer:.2f} s, {rounds} rounds, "
              f"resent={self.sent - self.nframes} frames "
              f"({100.0 * (self.sent - self.nframes) / self.nframes:.2f}%)")

        print("board is computing CRC32...")
        t1 = time.monotonic()
        f = self.wait_done()
        if f is None:
            raise SystemExit("ERROR: DONE not received")
        _, _, bsize, bcrc, crc_ms, uniq, dup, queries = f
        print(f"DONE: size={bsize} crc32=0x{bcrc:08x} crc_ms={crc_ms} uniq={uniq} "
              f"dup={dup} queries={queries} (waited {time.monotonic() - t1:.1f} s)")
        tx1 = read_stat(self.a.iface, "tx_packets")
        if tx0 is not None and tx1 is not None:
            print(f"interface {self.a.iface}: tx_packets +{tx1 - tx0}")
        ok = (bcrc == crc and bsize == self.size and uniq == self.nframes)
        print("RESULT: " + ("SUCCESS - CRC32 matched" if ok else
                            f"FAILURE - expected crc32=0x{crc:08x}"))
        return 0 if ok else 1


def main():
    ap = argparse.ArgumentParser()
    src = ap.add_mutually_exclusive_group(required=True)
    src.add_argument("--file")
    src.add_argument("--random-mb", type=float)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--ip", default="192.168.2.27")
    ap.add_argument("--port", type=int, default=50000)
    ap.add_argument("--iface")
    ap.add_argument("--mbps", type=float, default=40.0,
                    help="wire rate limit (Mbit/s); 0 = unlimited")
    ap.add_argument("--reply-timeout", type=float, default=1.0)
    ap.add_argument("--retries", type=int, default=10)
    ap.add_argument("--query-delay", type=float, default=0.05,
                    help="delay between end of pass and query (s)")
    ap.add_argument("--max-rounds", type=int, default=200)
    ap.add_argument("--crc-timeout", type=float, default=180.0)
    ap.add_argument("--done-poll", type=float, default=5.0,
                    help="QUERY repeat interval while waiting for DONE (s)")
    args = ap.parse_args()

    if args.file:
        with open(args.file, "rb") as fh:
            data = fh.read()
    else:
        data = random.Random(args.seed).randbytes(int(args.random_mb * 1024 * 1024))
    if not data:
        raise SystemExit("empty data")
    raise SystemExit(Loader(args, data).run())


if __name__ == "__main__":
    main()
