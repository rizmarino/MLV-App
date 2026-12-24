# Canon CRX lossless MLV frames (EOS R)

The EOS R Magic Lantern fork (https://github.com/rizmarino/magiclantern-eosr) records lossless raw video through
Canon's own CR3 lossless encoder (CRX). Such clips have `MLV_VIDEO_CLASS_FLAG_CRX` (0x1000) in the MLVI video class,
and every VIDF payload is one `CRXV` record: Canon's CMP1 image header plus the compressed tile/plane data
(layout in `crx_mlv.cpp`). This covers the fork's RAW video (Compression: Lossless), HFR raw and 4K tall/wide clips.

- `crx.cpp`: LibRaw 0.22.1's CRX decoder, `src/decoders/crx.cpp`, **unmodified** except its include line
  (now `crx_shim.h`). To update: copy the new LibRaw file over it and change that one line again.
  Copyright (C) 2018-2019 Alexey Danilchenko, (C) 2019 Alex Tutubalin, LibRaw LLC. LibRaw is dual-licensed
  LGPL 2.1 / CDDL 1.0; it is used here under the LGPL 2.1, which permits use in this GPL-3 program.
- `crx_shim.h`: the handful of LibRaw types and the slice of `class LibRaw` that `crx.cpp` uses (memory-buffer
  datastream instead of a file), so the rest of LibRaw isn't needed. With OpenMP the 4 colour planes of a frame
  decode in parallel.
- `crx_mlv.cpp` / `crx_mlv.h`: `crx_decode_frame()`, CRXV record -> 16-bit samples. Called from
  `getMlvRawFrameUint16()` (playback, processing, every export) and from the DNG writer.

Verified: every frame of four camera clips (2304x1106 and 2304x1290 HFR, one of them in 2 parts; 3840x2160 12-bit
with audio; 3840x2560 10-bit) read through `getMlvRawFrameUint16()` equals the same clip converted to uncompressed
MLV by the fork's converter, and DNGs exported from both have identical pixels.
