/* crx_mlv.cpp - CRXV record (EOS R Magic Lantern lossless MLV frame) -> 16-bit raw samples, via LibRaw's CRX
 * decoder in crx.cpp.
 *
 * CRXV record layout (all little-endian, written by the camera):
 *   +0   "CRXV"
 *   +8   u32 entry count (tile/plane data blocks, <= 40)
 *   +12  u32 CMP1 header size
 *   +32  u32 entry sizes[count] (0 = unused slot)
 *   +192 CMP1 header (Canon's CR3 'CMP1' box contents), padded to 64 bytes
 *   then the entries back to back, each padded to 64 bytes; concatenated they are the CR3 sample (mdat data).
 * GPL-3, part of MLV App. */
#include "crx_mlv.h"
#include "crx_shim.h"

static inline uint32_t rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static inline uint64_t al64(uint64_t x) { return (x + 63) & ~(uint64_t)63; }

namespace {
class CrxFrame : public LibRaw
{
public:
    int decode(uint8_t *cmp1, size_t cmp1n, const uint8_t *sample, size_t samplen, uint16_t *out, int w, int h)
    {
        if (crxParseImageHeader(cmp1, 0, (INT64)cmp1n)) return -1;
        crx_data_header_t &hd = libraw_internal_data.unpacker_data.crx_header[0];
        if (hd.f_width != w || hd.f_height != h || hd.nPlanes != 4) return -2;
        LibRaw_abstract_datastream ds(sample, samplen);
        libraw_internal_data.unpacker_data.crx_track_selected = 0;
        libraw_internal_data.internal_data.input = &ds;
        libraw_internal_data.unpacker_data.data_offset = 0;
        libraw_internal_data.unpacker_data.data_size = (INT64)samplen;
        imgdata.rawdata.raw_image = out;
        int rc = 0;
        try { crxLoadRaw(); }
        catch (...) { rc = -3; }
        imgdata.rawdata.raw_image = 0;
        libraw_internal_data.internal_data.input = 0;
        return rc;
    }
};
}

extern "C" int crx_is_frame(const uint8_t *data, size_t size)
{
    return data && size >= 192 && memcmp(data, "CRXV", 4) == 0;
}

extern "C" int crx_decode_frame(const uint8_t *data, size_t size, uint16_t *out, int width, int height, int bitdepth)
{
    if (!crx_is_frame(data, size) || !out || width <= 0 || height <= 0) return 1;
    uint32_t count = rd32(data + 8), hsize = rd32(data + 12);
    if (count > 40 || hsize < 32 || 192 + (uint64_t)hsize > size) return 2;

    std::vector<uint8_t> cmp1(data + 192, data + 192 + hsize);
    std::vector<uint8_t> sample;
    uint64_t e = 192 + al64(hsize);
    for (uint32_t i = 0; i < count; i++)
    {
        uint32_t s = rd32(data + 32 + 4 * i);
        if (!s) continue;
        if (e + s > size) return 3;
        sample.insert(sample.end(), data + e, data + e + s);
        e += al64(s);
    }

    CrxFrame dec;
    if (dec.decode(cmp1.data(), cmp1.size(), sample.data(), sample.size(), out, width, height)) return 4;

    /* the decoder doesn't clip: a damaged frame could exceed the clip's bit depth */
    if (bitdepth > 0 && bitdepth < 16)
    {
        const uint16_t mx = (uint16_t)((1u << bitdepth) - 1);
        size_t n = (size_t)width * height;
        for (size_t i = 0; i < n; i++) if (out[i] > mx) out[i] = mx;
    }
    return 0;
}
