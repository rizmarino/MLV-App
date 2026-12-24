/* crx_shim.h - the few LibRaw definitions that LibRaw's CRX decoder (crx.cpp, LibRaw 0.22.1, unmodified apart
 * from its include line) needs, so it builds inside MLV App without the rest of LibRaw.
 *
 * crx.cpp: Copyright (C) 2018-2019 Alexey Danilchenko, (C) 2019 Alex Tutubalin, LibRaw LLC; used under the
 * GNU LGPL 2.1 (one of LibRaw's two licences), which allows use in this GPL-3 program.
 * This file: part of MLV App's EOS R lossless (CRX) MLV support, GPL-3. */
#ifndef CRX_SHIM_H
#define CRX_SHIM_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <vector>

#if defined(_OPENMP)
#define LIBRAW_USE_OPENMP          /* decode the 4 colour planes in parallel */
#endif

typedef long long INT64;
typedef unsigned long long UINT64;
typedef unsigned char uchar;
typedef unsigned short ushort;

#define LibRawBigEndian 0
#define LIBRAW_CRXTRACKS_MAXCOUNT 16

enum LibRaw_exceptions
{
    LIBRAW_EXCEPTION_NONE = 0,
    LIBRAW_EXCEPTION_ALLOC = 1,
    LIBRAW_EXCEPTION_DECODE_RAW = 2,
    LIBRAW_EXCEPTION_DECODE_JPEG = 3,
    LIBRAW_EXCEPTION_IO_EOF = 4,
    LIBRAW_EXCEPTION_IO_CORRUPT = 5,
    LIBRAW_EXCEPTION_CANCELLED_BY_CALLBACK = 6,
    LIBRAW_EXCEPTION_BAD_CROP = 7,
    LIBRAW_EXCEPTION_IO_BADFILE = 8,
    LIBRAW_EXCEPTION_DECODE_JPEG2000 = 9,
    LIBRAW_EXCEPTION_TOOBIG = 10,
    LIBRAW_EXCEPTION_MEMPOOL = 11,
    LIBRAW_EXCEPTION_UNSUPPORTED_FORMAT = 12
};

/* crx_data_header_t as in libraw_internal.h (only the leading CMP1 fields are used by crx.cpp) */
typedef struct
{
    int32_t version, f_width, f_height, tileWidth, tileHeight, nBits, nPlanes, cfaLayout, encType, imageLevels,
        hasTileCols, hasTileRows, mdatHdrSize, medianBits;
    uint32_t MediaSize;
    INT64 MediaOffset;
    uint32_t MediaType;
    void *stsc_data;
    uint32_t stsc_count, sample_count, sample_size;
    int32_t *sample_sizes;
    uint32_t chunk_count;
    INT64 *chunk_offsets;
} crx_data_header_t;

/* the datastream interface crx.cpp reads compressed data through; here always a memory buffer */
class LibRaw_abstract_datastream
{
public:
    LibRaw_abstract_datastream(const void *data, size_t size) : buf((const uchar *)data), len(size), pos(0) {}
    int read(void *ptr, size_t size, size_t nmemb)
    {
        size_t want = size * nmemb, have = pos < len ? len - pos : 0, n = want < have ? want : have;
        memcpy(ptr, buf + pos, n);
        pos += n;
        return (int)(n / size);
    }
    int seek(INT64 o, int whence)
    {
        INT64 p = whence == SEEK_SET ? o : whence == SEEK_CUR ? (INT64)pos + o : (INT64)len + o;
        if (p < 0) return -1;
        pos = (size_t)p;
        return 0;
    }
    void lock() {}
    void unlock() {}

private:
    const uchar *buf;
    size_t len, pos;
};

/* the slice of class LibRaw that crx.cpp's member functions touch */
class LibRaw
{
public:
    struct
    {
        struct { LibRaw_abstract_datastream *input; } internal_data;
        struct
        {
            int crx_track_selected;
            INT64 data_offset;
            INT64 data_size;
            crx_data_header_t crx_header[LIBRAW_CRXTRACKS_MAXCOUNT];
        } unpacker_data;
    } libraw_internal_data;
    struct
    {
        struct { ushort *raw_image; } rawdata;
        struct { unsigned maximum; } color;
    } imgdata;

    LibRaw() { memset(&libraw_internal_data, 0, sizeof libraw_internal_data); memset(&imgdata, 0, sizeof imgdata); }
    virtual ~LibRaw() {}

    static unsigned sgetn(int n, uchar *s)
    {
        unsigned result = 0;
        while (n-- > 0) result = (result << 8) | (*s++);
        return result;
    }
    void derror() { throw LIBRAW_EXCEPTION_DECODE_RAW; }

    int crxParseImageHeader(uchar *cmp1TagData, int nTrack, INT64 size);
    void crxLoadRaw();
    virtual void crxLoadDecodeLoop(void *, int);
    int crxDecodePlane(void *, uint32_t planeNumber);
    virtual void crxLoadFinalizeLoopE3(void *, int);
    void crxConvertPlaneLineDf(void *, int);
};

#endif
