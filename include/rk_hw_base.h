#ifndef RK_HW_BASE_H
#define RK_HW_BASE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Error Codes */
#define RK_HW_SUCCESS          0
#define RK_HW_ERR_MALLOC      -1
#define RK_HW_ERR_INIT        -2
#define RK_HW_ERR_PARAM       -3
#define RK_HW_ERR_VPU         -4
#define RK_HW_ERR_RGA         -5
#define RK_HW_ERR_TIMEOUT     -6
#define RK_HW_ERR_BUFFER      -7

/* Coding Types */
typedef enum {
    RK_CODING_AVC = 0, /* H.264 */
    RK_CODING_HEVC,    /* H.265 */
    RK_CODING_MJPEG,   /* MJPEG */
    RK_CODING_VP9,     /* VP9 */
    RK_CODING_TYPE_BUTT
} RK_CodingType;

/* Frame Formats (Input/Output) */
typedef enum {
    RK_FMT_YUV420P = 0,
    RK_FMT_NV12,
    RK_FMT_NV21,
    RK_FMT_YUV422P,
    RK_FMT_NV16,
    RK_FMT_RGB888,
    RK_FMT_BGR888,
    RK_FMT_RGBA8888,
    RK_FMT_BUTT
} RK_PixelFormat;

/* Buffer Data Structure */
typedef struct {
    uint8_t *data;      /* Virtual address (if mapped) */
    int fd;             /* DMABUF/DRM fd */
    size_t size;        /* Buffer size */
    uint32_t width;     /* Aligned width */
    uint32_t height;    /* Aligned height */
    uint32_t hor_stride;/* Horizontal stride */
    uint32_t ver_stride;/* Vertical stride */
    RK_PixelFormat fmt; /* Frame format */
    void *internal;     /* Internal handle (e.g. MppBuffer) */
} RK_Buffer;

/* Packet Flags */
#define RK_PKT_FLAG_KEY     0x0001

/* Packet Structure (Compressed Data) */
typedef struct {
    uint8_t *data;
    size_t size;
    int64_t pts;
    int64_t dts;
    uint32_t flags;
} RK_Packet;

/* Frame Structure (Raw Data) */
typedef struct {
    RK_Buffer buffer;
    int64_t pts;
    uint32_t flags;
} RK_Frame;

/* Encoder Config */
typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t fps_num;
    uint32_t fps_den;
    uint32_t bit_rate;
    uint32_t gop_size;
    int rc_mode; /* 0: VBR, 1: CBR, 2: CQP */
    int qp_init;
} RK_EncConfig;

/* Opaque Contexts */
typedef void* RK_DecCtx;
typedef void* RK_EncCtx;

/* --- Decoder API --- */
RK_DecCtx rk_decoder_create(RK_CodingType type);
int rk_decoder_send_packet(RK_DecCtx ctx, const RK_Packet *pkt);
int rk_decoder_receive_frame(RK_DecCtx ctx, RK_Frame *frame);
void rk_decoder_destroy(RK_DecCtx ctx);

/* --- Encoder API --- */
RK_EncCtx rk_encoder_create(RK_CodingType type, const RK_EncConfig *cfg);
int rk_encoder_send_frame(RK_EncCtx ctx, const RK_Frame *frame);
int rk_encoder_receive_packet(RK_EncCtx ctx, RK_Packet *pkt);
/* Get Encoder Header (SPS/PPS for H.264/HEVC) */
int rk_encoder_get_header(RK_EncCtx ctx, uint8_t **data, size_t *size);

void rk_encoder_destroy(RK_EncCtx ctx);

/* --- Image Processing (RGA) API --- */
int rk_image_process(const RK_Frame *src, RK_Frame *dst);

/* --- Buffer Management --- */
int rk_buffer_alloc(RK_Buffer *buf, uint32_t w, uint32_t h, RK_PixelFormat fmt);
void rk_buffer_free(RK_Buffer *buf);
void rk_packet_free(RK_Packet *pkt);

#ifdef __cplusplus
}
#endif

#endif /* RK_HW_BASE_H */
