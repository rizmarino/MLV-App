/* crx_mlv.h - decode Canon CRX (CR3 lossless) frames as written by the EOS R Magic Lantern fork
 * (https://github.com/rizmarino/magiclantern-eosr) into MLV files: MLVI videoClass flag 0x1000, every VIDF payload
 * one 'CRXV' record = Canon's CMP1 image header + the compressed tile/plane data. Decoding is LibRaw's own CRX code. */
#ifndef CRX_MLV_H
#define CRX_MLV_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Decode one VIDF payload (data = first byte after the VIDF header and frameSpace) into width x height 16-bit
 * samples (CFA order as stored, values up to 2^bitdepth - 1). Returns 0 on success, nonzero on error. */
int crx_decode_frame(const uint8_t *data, size_t size, uint16_t *out, int width, int height, int bitdepth);

/* nonzero if the payload starts with a CRXV record */
int crx_is_frame(const uint8_t *data, size_t size);

#ifdef __cplusplus
}
#endif

#endif
