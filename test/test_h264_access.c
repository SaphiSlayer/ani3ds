#include <assert.h>
#include "../vp/h264_access.h"

int main(void)
{
    const uint8_t annexb[] = {
        0, 0, 0, 1, 0x09, 0x10,
        0, 0, 0, 1, 0x67, 0x42,
        0, 0, 1, 0x68, 0xab,
        0, 0, 1, 0x65, 0xef,
    };
    unsigned full = h264_access_flags(annexb, sizeof annexb, 0);
    assert(full == (H264_PARAMETERS | H264_IDR));
    assert(h264_can_restart(full, 0));

    unsigned idr_only = h264_access_flags(annexb + 17, sizeof annexb - 17, 0);
    assert(idr_only == H264_IDR);
    assert(!h264_can_restart(idr_only, 0));
    assert(h264_can_restart(idr_only, 1));

    const uint8_t late_headers[] = {0, 0, 1, 0x65, 0xaa,
                                   0, 0, 1, 0x67, 0xbb, 0, 0, 1, 0x68, 0xcc};
    assert(!h264_can_restart(h264_access_flags(late_headers, sizeof late_headers, 0), 0));

    const uint8_t avcc_idr[] = {0, 2, 0x65, 0xff};
    const uint8_t avcc_non_idr[] = {0, 2, 0x61, 0xff};
    assert(h264_can_restart(h264_access_flags(avcc_idr, sizeof avcc_idr, 2), 1));
    assert(!h264_can_restart(h264_access_flags(avcc_non_idr, sizeof avcc_non_idr, 2), 1));
    assert(!h264_access_flags(avcc_idr, sizeof avcc_idr - 1, 2));
    return 0;
}
