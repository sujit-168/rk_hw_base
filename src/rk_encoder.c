#include "rk_internal.h"
#include <stdlib.h>
#include <string.h>

RK_EncCtx rk_encoder_create(RK_CodingType type, const RK_EncConfig *cfg) {
    if (!cfg) return NULL;

    RK_EncInternal *ctx = (RK_EncInternal *)calloc(1, sizeof(RK_EncInternal));
    if (!ctx) return NULL;

    MppCodingType mpp_type = MPP_VIDEO_CodingUnused;
    switch (type) {
        case RK_CODING_AVC:  mpp_type = MPP_VIDEO_CodingAVC; break;
        case RK_CODING_HEVC: mpp_type = MPP_VIDEO_CodingHEVC; break;
        case RK_CODING_MJPEG:mpp_type = MPP_VIDEO_CodingMJPEG; break;
        default: break;
    }

    if (mpp_create(&ctx->mctx, &ctx->mapi) != MPP_OK) {
        free(ctx);
        return NULL;
    }

    if (mpp_init(ctx->mctx, MPP_CTX_ENC, mpp_type) != MPP_OK) {
        mpp_destroy(ctx->mctx);
        free(ctx);
        return NULL;
    }

    /* Initialize Buffer Group for imports/allocations */
    if (mpp_buffer_group_get(&ctx->buf_group, MPP_BUFFER_TYPE_DRM, MPP_BUFFER_EXTERNAL, "rk_hw_base", "encoder") != MPP_OK) {
        mpp_destroy(ctx->mctx);
        free(ctx);
        return NULL;
    }

    /* Configure Encoder */
    mpp_enc_cfg_init(&ctx->mcfg);
    mpp_enc_cfg_set_s32(ctx->mcfg, "prep:width", cfg->width);
    mpp_enc_cfg_set_s32(ctx->mcfg, "prep:height", cfg->height);
    mpp_enc_cfg_set_s32(ctx->mcfg, "prep:hor_stride", (cfg->width + 63) & (~63));
    mpp_enc_cfg_set_s32(ctx->mcfg, "prep:ver_stride", (cfg->height + 63) & (~63));
    mpp_enc_cfg_set_s32(ctx->mcfg, "prep:format", MPP_FMT_YUV420SP); /* Default to NV12 */

    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:mode", cfg->rc_mode);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:bps_target", cfg->bit_rate);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:bps_max", cfg->bit_rate * 17 / 16);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:bps_min", cfg->bit_rate * 1 / 16);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:gop", cfg->gop_size);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:fps_in_num", cfg->fps_num > 0 ? cfg->fps_num : 30);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:fps_in_denom", cfg->fps_den > 0 ? cfg->fps_den : 1);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:fps_in_denorm", cfg->fps_den > 0 ? cfg->fps_den : 1);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:fps_out_num", cfg->fps_num > 0 ? cfg->fps_num : 30);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:fps_out_denom", cfg->fps_den > 0 ? cfg->fps_den : 1);
    mpp_enc_cfg_set_s32(ctx->mcfg, "rc:fps_out_denorm", cfg->fps_den > 0 ? cfg->fps_den : 1);

    ctx->mapi->control(ctx->mctx, MPP_ENC_SET_CFG, ctx->mcfg);

    return (RK_EncCtx)ctx;
}

int rk_encoder_send_frame(RK_EncCtx ctx, const RK_Frame *frame) {
    RK_EncInternal *e = (RK_EncInternal *)ctx;
    if (!e || !frame) return RK_HW_ERR_PARAM;

    MppFrame mpp_frame = NULL;
    mpp_frame_init(&mpp_frame);
    mpp_frame_set_width(mpp_frame, frame->buffer.width);
    mpp_frame_set_height(mpp_frame, frame->buffer.height);
    mpp_frame_set_hor_stride(mpp_frame, frame->buffer.hor_stride);
    mpp_frame_set_ver_stride(mpp_frame, frame->buffer.ver_stride);
    mpp_frame_set_pts(mpp_frame, frame->pts);
    mpp_frame_set_fmt(mpp_frame, rk_fmt_to_mpp(frame->buffer.fmt));

    MppBuffer mpp_buf = NULL;
    
    if (frame->buffer.internal) {
        /* Buffer already has an MPP handle, use it */
        mpp_buf = (MppBuffer)frame->buffer.internal;
        mpp_buffer_inc_ref(mpp_buf);
    } else {
        /* Import external memory */
        MppBufferInfo info;
        memset(&info, 0, sizeof(info));
        info.fd = frame->buffer.fd;
        info.ptr = frame->buffer.data;
        info.size = frame->buffer.size;
        info.type = (frame->buffer.fd > 0) ? MPP_BUFFER_TYPE_DRM : MPP_BUFFER_TYPE_NORMAL;
        
        MPP_RET m_ret = mpp_buffer_import_with_tag(e->buf_group, &info, &mpp_buf, "rk_hw_base", "send_frame");
        if (m_ret != MPP_OK) {
            printf("rk_hw_base: mpp_buffer_import failed: %d (fd: %d, ptr: %p, size: %zu)\n", 
                   m_ret, info.fd, info.ptr, info.size);
            mpp_frame_deinit(&mpp_frame);
            return RK_HW_ERR_BUFFER;
        }
    }
    
    mpp_frame_set_buffer(mpp_frame, mpp_buf);

    int ret = e->mapi->encode_put_frame(e->mctx, mpp_frame);
    
    mpp_frame_deinit(&mpp_frame);
    mpp_buffer_put(mpp_buf);

    return (ret == MPP_OK) ? RK_HW_SUCCESS : RK_HW_ERR_VPU;
}

int rk_encoder_receive_packet(RK_EncCtx ctx, RK_Packet *pkt) {
    RK_EncInternal *e = (RK_EncInternal *)ctx;
    if (!e || !pkt) return RK_HW_ERR_PARAM;

    MppPacket mpp_pkt = NULL;
    int ret = e->mapi->encode_get_packet(e->mctx, &mpp_pkt);
    if (ret != MPP_OK || !mpp_pkt) return RK_HW_ERR_TIMEOUT;

    /* Copy data from MppPacket to our pkt wrapper. 
       Wait, our pkt->data is just a pointer, but MppPacket will be deinited.
       So we MUST copy it in the wrapper. 
       Actually, our FFmpeg wrapper already calls memcpy.
       But we need to make sure the data pointer remains valid until then.
       If we deinit here, the pointer is gone!
    */

    pkt->data = mpp_packet_get_data(mpp_pkt);
    pkt->size = mpp_packet_get_length(mpp_pkt);
    pkt->pts = mpp_packet_get_pts(mpp_pkt);
    pkt->dts = mpp_packet_get_dts(mpp_pkt);
    
    MppMeta meta = mpp_packet_get_meta(mpp_pkt);
    if (meta) {
        int32_t is_intra = 0;
        mpp_meta_get_s32(meta, KEY_OUTPUT_INTRA, &is_intra);
        if (is_intra) {
            pkt->flags |= RK_PKT_FLAG_KEY;
        }
    }
    
    /* We store the mpp_pkt pointer to free it later? 
       No, our API doesn't have a pkt_free.
       Let's change our RK_Packet to manage its own memory or 
       copy it into a fresh buffer.
       Or, for now, we'll delay deinit until the NEXT call? No.
       Let's just copy it to a freshly allocated buffer that the user must free.
    */
    uint8_t *new_data = (uint8_t *)malloc(pkt->size);
    if (new_data) {
        memcpy(new_data, pkt->data, pkt->size);
        pkt->data = new_data;
    } else {
        mpp_packet_deinit(&mpp_pkt);
        return RK_HW_ERR_MALLOC;
    }

    mpp_packet_deinit(&mpp_pkt);
    return RK_HW_SUCCESS;
}

int rk_encoder_get_header(RK_EncCtx ctx, uint8_t **data, size_t *size) {
    RK_EncInternal *e = (RK_EncInternal *)ctx;
    if (!e || !data || !size) return RK_HW_ERR_PARAM;

    MppPacket mpp_pkt = NULL;
    static uint8_t hdr_buf[1024]; /* Static buffer for the internal packet copy */
    
    mpp_packet_init(&mpp_pkt, hdr_buf, sizeof(hdr_buf));
    mpp_packet_set_length(mpp_pkt, 0);

    int ret = e->mapi->control(e->mctx, MPP_ENC_GET_HDR_SYNC, mpp_pkt);
    if (ret != MPP_OK) {
        mpp_packet_deinit(&mpp_pkt);
        return RK_HW_ERR_VPU;
    }

    size_t len = mpp_packet_get_length(mpp_pkt);
    uint8_t *copy = (uint8_t *)malloc(len);
    if (copy) {
        memcpy(copy, mpp_packet_get_data(mpp_pkt), len);
        *data = copy;
        *size = len;
    } else {
        mpp_packet_deinit(&mpp_pkt);
        return RK_HW_ERR_MALLOC;
    }

    mpp_packet_deinit(&mpp_pkt);
    return RK_HW_SUCCESS;
}

void rk_encoder_destroy(RK_EncCtx ctx) {
    RK_EncInternal *e = (RK_EncInternal *)ctx;
    if (e) {
        if (e->buf_group) mpp_buffer_group_put(e->buf_group);
        mpp_enc_cfg_deinit(e->mcfg);
        mpp_destroy(e->mctx);
        free(e);
    }
}
