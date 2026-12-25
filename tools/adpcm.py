#!/usr/bin/env python3
"""Closed-loop SPU2 ADPCM encoder: turns assets/sfx/*.wav into the committed .adp files.

ps2sdk's adpenc encodes open-loop: it never models what the SPU2 decoder will output,
so its filter state drifts from the hardware's and quiet passages (reverb tails) get
noise at the level of the signal — audible as crackle. ps2adpcm is the same algorithm.
This encoder instead tries every predictor and shift per block while simulating the
exact decoder recursion, feeding the decoded samples back as state, and keeps the
combination with the least decoded error (what psxavenc and the better VAG tools do).

The .adp files are committed and the Makefile only runs bin2c on them, so nothing
about the toolchain changes. Regenerate after re-running sfx.py:

usage: adpcm.py [IN.wav OUT.adp]  (no arguments: regenerate every assets/sfx/*.adp)
The SPU2 pitch (rate * 4096 / 48000) is taken from the WAV's own header.
"""
import sys
import wave
from pathlib import Path

import numpy as np

COEF = ((0, 0), (60, 0), (115, -52), (98, -55), (122, -60))
BLK = 28  # samples per ADPCM block


def block_nibbles(xb, p, shift, h1, h2):
    """Encode one block with predictor p/shift, feeding back the decoded samples."""
    a, b = COEF[p]
    nib, dec = [], []
    for s in xb:
        vp = (h1 * a + h2 * b) >> 6
        n = (((s - vp) << shift) * 2 + 4096) // 8192  # round half-up, as the search does
        n = max(-8, min(7, n))
        v = max(-32768, min(32767, ((n << 12) >> shift) + vp))
        nib.append(n)
        dec.append(v)
        h2, h1 = h1, v
    return nib, dec, h1, h2


def encode(x, pitch):
    x = x.astype(np.int64)
    nblocks = (len(x) + BLK - 1) // BLK
    out = bytearray()
    h1 = h2 = 0
    P, S = len(COEF), 13  # predictors, shifts 0..12
    pred_of = np.repeat(np.arange(P), S)
    shift_of = np.tile(np.arange(S), P)
    ca = np.array([COEF[p][0] for p in pred_of], dtype=np.int64)
    cb = np.array([COEF[p][1] for p in pred_of], dtype=np.int64)
    sh = shift_of.astype(np.int64)
    for bi in range(nblocks):
        xb = x[bi * BLK:(bi + 1) * BLK]
        nb = len(xb)
        # simulate the hardware decoder for every (predictor, shift) variant, sample by sample
        v_h1 = np.full(P * S, h1, dtype=np.int64)
        v_h2 = np.full(P * S, h2, dtype=np.int64)
        dec = np.empty((P * S, BLK), dtype=np.int64)
        for i in range(nb):
            vp = (v_h1 * ca + v_h2 * cb) >> 6
            n = ((xb[i] - vp) << sh) * 2 + (1 << 12)  # round to nearest at the 12-bit scale
            n = np.clip(n // (2 << 12), -8, 7)
            v = np.clip(((n << 12) >> sh) + vp, -32768, 32767)
            dec[:, i] = v
            v_h2 = v_h1
            v_h1 = v
        score = ((dec[:, :nb] - xb) ** 2).sum(axis=1)
        k = int(score.argmin())
        p, shift = int(pred_of[k]), int(shift_of[k])
        nib, dec1, h1, h2 = block_nibbles(xb.tolist(), p, shift, h1, h2)
        assert dec1 == dec[k, :nb].tolist(), "simulation mismatch"
        flags = 0x00
        if bi == nblocks - 2:
            flags = 0x01  # sample end, second-to-last block (as adpenc writes it)
        elif bi == nblocks - 1:
            flags = 0x07  # end marker block
        block = bytearray([p << 4 | shift, flags])
        for i in range(0, BLK, 2):  # pad the final short block like the hardware reads it
            lo = nib[i] if i < nb else 0
            hi = nib[i + 1] if i + 1 < nb else 0
            block.append((lo & 0xF) | (hi & 0xF) << 4)
        out += block
    # 16-byte header audsrv reads: magic, version/channels/loop, pitch, sample count
    hdr = bytearray(16)
    hdr[0:4] = b"APCM"
    hdr[4], hdr[5], hdr[6] = 1, 1, 0  # version, channels, loop
    hdr[8:12] = pitch.to_bytes(4, "little")
    hdr[12:16] = len(x).to_bytes(4, "little")
    return bytes(hdr) + bytes(out)


def convert(wav, adp):
    with wave.open(str(wav)) as w:
        assert w.getsampwidth() == 2 and w.getnchannels() == 1, "16-bit mono expected"
        rate = w.getframerate()
        x = np.frombuffer(w.readframes(w.getnframes()), "<i2")
    pitch = rate * 4096 // 48000
    data = encode(x, pitch)
    adp.write_bytes(data)
    print(f"{adp}: {rate} Hz, pitch {pitch}, {len(x)} samples -> {len(data)} bytes")


def main():
    if len(sys.argv) == 3:
        convert(Path(sys.argv[1]), Path(sys.argv[2]))
    elif len(sys.argv) == 1:
        for wav in sorted(Path(__file__).resolve().parent.parent.glob("assets/sfx/*.wav")):
            convert(wav, wav.with_suffix(".adp"))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
