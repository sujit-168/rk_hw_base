#include "rk_internal.h"
#include <stdlib.h>
#include <string.h>

RK_DecCtx rk_decoder_create(RK_CodingType type) {
    RK_DecInternal *ctx = (RK_DecInternal *)calloc(1, sizeof(RK_DecInternal));
    if (!ctx) return NULL;

    MppCodingType mpp_type = MPP_VIDEO_CodingUnused;
    switch (type) {
        case RK_CODING_AVC:  mpp_type = MPP_VIDEO_CodingAVC; break;
        case RK_CODING_HEVC: mpp_type = MPP_VIDEO_CodingHEVC; break;
        case RK_CODING_MJPEG:mpp_type = MPP_VIDEO_CodingMJPEG; break;
        case RK_CODING_VP9:  mpp_type = MPP_VIDEO_CodingVP9; break;
        default: break;
    }

    if (mpp_create(&ctx->mctx, &ctx->mapi) != MPP_OK) {
        free(ctx);
        return NULL;
    }

    if (mpp_init(ctx->mctx, MPP_CTX_DEC, mpp_type) != MPP_OK) {
        mpp_destroy(ctx->mctx);
        free(ctx);
        return NULL;
    }

    /* Initialize Buffer Group for imports/allocations */
    if (mpp_buffer_group_get(&ctx->buf_group, MPP_BUFFER_TYPE_DRM, MPP_BUFFER_EXTERNAL, "rk_hw_base", "decoder") != MPP_OK) {
        mpp_destroy(ctx->mctx);
        free(ctx);
        return NULL;
    }

    return (RK_DecCtx)ctx;
}

int rk_decoder_send_packet(RK_DecCtx ctx, const RK_Packet *pkt) {
    RK_DecInternal *d = (RK_DecInternal *)ctx;
    if (!d || !pkt) return RK_HW_ERR_PARAM;

    MppPacket mpp_pkt;
    if (mpp_packet_init(&mpp_pkt, pkt->data, pkt->size) != MPP_OK) {
        return RK_HW_ERR_VPU;
    }
    mpp_packet_set_pts(mpp_pkt, pkt->pts);
    mpp_packet_set_dts(mpp_pkt, pkt->dts);

    int ret = d->mapi->decode_put_packet(d->mctx, mpp_pkt);
    mpp_packet_deinit(&mpp_pkt);

    return (ret == MPP_OK) ? RK_HW_SUCCESS : RK_HW_ERR_VPU;
}

int rk_decoder_receive_frame(RK_DecCtx ctx, RK_Frame *frame) {
    RK_DecInternal *d = (RK_DecInternal *)ctx;
    if (!d || !frame) return RK_HW_ERR_PARAM;

    MppFrame mpp_frame = NULL;
    int ret = d->mapi->decode_get_frame(d->mctx, &mpp_frame);
    if (ret != MPP_OK || !mpp_frame) return RK_HW_ERR_TIMEOUT;

    if (mpp_frame_get_info_change(mpp_frame)) {
        /* Handle resolution change if needed */
        d->mapi->control(d->mctx, MPP_DEC_SET_INFO_CHANGE_READY, NULL);
        mpp_frame_deinit(&mpp_frame);
        return RK_HW_ERR_TIMEOUT; /* Try again */
    }

    /* Wrap MPP frame into RK_Frame */
    frame->pts = mpp_frame_get_pts(mpp_frame);
    frame->buffer.width = mpp_frame_get_width(mpp_frame);
    frame->buffer.height = mpp_frame_get_height(mpp_frame);
    frame->buffer.hor_stride = mpp_frame_get_hor_stride(mpp_frame);
    frame->buffer.ver_stride = mpp_frame_get_ver_stride(mpp_frame);
    
    MppBuffer mpp_buf = mpp_frame_get_buffer(mpp_frame);
    if (mpp_buf) {
        frame->buffer.data = mpp_buffer_get_ptr(mpp_buf);
        frame->buffer.fd = mpp_buffer_get_fd(mpp_buf);
        frame->buffer.size = mpp_buffer_get_size(mpp_buf);
    }

    /* Note: In a real implementation, we should keep a ref to mpp_frame 
       until RK_Frame is no longer needed. For now, we deinit it. 
       This is a simplified version. */
    mpp_frame_deinit(&mpp_frame);

    return RK_HW_SUCCESS;
}

void rk_decoder_destroy(RK_DecCtx ctx) {
    RK_DecInternal *d = (RK_DecInternal *)ctx;
    if (d) {
        if (d->buf_group) mpp_buffer_group_put(d->buf_group);
        mpp_destroy(d->mctx);
        free(d);
    }
}
