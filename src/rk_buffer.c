#include "rk_internal.h"
#include <stdlib.h>
#include <string.h>

MppFrameFormat rk_fmt_to_mpp(RK_PixelFormat fmt) {
    switch (fmt) {
        case RK_FMT_YUV420P: return MPP_FMT_YUV420P;
        case RK_FMT_NV12:    return MPP_FMT_YUV420SP;
        case RK_FMT_NV21:    return MPP_FMT_YUV420SP_VU;
        case RK_FMT_YUV422P: return MPP_FMT_YUV422P;
        case RK_FMT_NV16:    return MPP_FMT_YUV422SP;
        case RK_FMT_RGB888:  return MPP_FMT_RGB888;
        case RK_FMT_BGR888:  return MPP_FMT_BGR888;
        default:             return MPP_FMT_BUTT;
    }
}

int rk_fmt_to_rga(RK_PixelFormat fmt) {
    /* RGA format mapping would go here */
    return 0; 
}

static MppBufferGroup global_group = NULL;

int rk_buffer_alloc(RK_Buffer *buf, uint32_t w, uint32_t h, RK_PixelFormat fmt) {
    if (!buf) return RK_HW_ERR_PARAM;

    if (!global_group) {
        mpp_buffer_group_get(&global_group, MPP_BUFFER_TYPE_DRM, MPP_BUFFER_INTERNAL, "rk_hw_base", "global");
    }
    
    buf->width = w;
    buf->height = h;
    buf->fmt = fmt;
    
    buf->hor_stride = (w + 63) & (~63);
    buf->ver_stride = (h + 63) & (~63);
    
    size_t size = buf->hor_stride * buf->ver_stride * 3 / 2;
    if (fmt == RK_FMT_RGB888 || fmt == RK_FMT_BGR888) {
        size = buf->hor_stride * buf->ver_stride * 3;
    }
    
    MppBuffer mpp_buf = NULL;
    MPP_RET m_ret = mpp_buffer_get(global_group, &mpp_buf, size);
    if (m_ret != MPP_OK) {
        printf("rk_hw_base: rk_buffer_alloc failed to get mpp buffer size %zu: %d\n", size, m_ret);
        return RK_HW_ERR_MALLOC;
    }

    buf->data = mpp_buffer_get_ptr(mpp_buf);
    buf->fd = mpp_buffer_get_fd(mpp_buf);
    buf->size = size;
    buf->internal = mpp_buf;
    
    return RK_HW_SUCCESS;
}

void rk_buffer_free(RK_Buffer *buf) {
    if (buf && buf->internal) {
        mpp_buffer_put((MppBuffer)buf->internal);
        buf->internal = NULL;
        buf->data = NULL;
        buf->fd = -1;
    }
}

void rk_packet_free(RK_Packet *pkt) {
    if (pkt && pkt->data) {
        free(pkt->data);
        pkt->data = NULL;
        pkt->size = 0;
    }
}
