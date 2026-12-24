#!/usr/bin/env python3
"""wavcheck.py FILE.wav [LOG] [from to]: what a run's sound (--dump-audio) looks like, for those who can't hear it.

Without a range: level and peak (dB below full scale) of each second, left and right, how bright it is (the
frequency half of its energy lies below), and clipped samples. With the run's log (OUTBREAK_TRACE_SOUND=1):
how long after each request the sound rises, where nothing else covers it. Needs numpy.
"""
import re
import sys
import wave

import numpy as np


def db(x):
    return 20 * np.log10(max(float(x), 1e-6))


def main():
    w = wave.open(sys.argv[1])
    rate = w.getframerate()
    a = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, 2) / 32768.0
    log = sys.argv[2] if len(sys.argv) > 2 else None
    lo, hi = (float(sys.argv[3]), float(sys.argv[4])) if len(sys.argv) > 4 else (0.0, len(a) / rate)
    print("%.2f s, peak %.1f dB, %d samples at full scale" % (len(a) / rate, db(np.abs(a).max()), int((np.abs(a) >= 0.9999).sum())))
    row = []
    for s in range(int(lo), int(np.ceil(hi))):
        p = a[s * rate:(s + 1) * rate]
        if len(p) < 100:
            break
        r = np.sqrt((p ** 2).mean(axis=0))
        f = np.abs(np.fft.rfft(p.sum(axis=1))) ** 2
        half = int(np.searchsorted(np.cumsum(f), f.sum() / 2) * rate / len(p)) if f.sum() > 0 else 0
        row.append("%4d: %5.0f %5.0f /%5.0f %5d Hz" % (s, db(r[0]), db(r[1]), db(np.abs(p).max()), half))
    for i in range(0, len(row), 4):
        print("   ".join(row[i:i + 4]))
    if not log:
        return
    m = a.mean(axis=1)
    print("requests (time, how much louder the 80 ms after it are than the 80 ms before, delay to the rise):")
    for line in open(log, errors="replace"):
        t = re.search(r"sound: (stream|play) (.*?) \(v-blank \d+, ([\d.]+) s\)", line)
        if not t or not lo <= float(t[3]) < hi:
            continue
        i = int(float(t[3]) * rate)
        before, after = m[max(0, i - 3840):i], m[i:i + 3840]
        if len(after) < 3840 or not len(before):
            continue
        floor = max(np.abs(before).max(), 2e-4)
        over = np.nonzero(np.abs(after) > floor * 1.5)[0]
        gain = db(np.sqrt((after ** 2).mean())) - db(np.sqrt((before ** 2).mean()))
        print("  %8.3f %+5.0f dB %s  %s %s" % (float(t[3]), gain, "%3.0f ms" % (over[0] * 1000 / rate) if len(over) else " (covered)", t[1], t[2]))


main()
