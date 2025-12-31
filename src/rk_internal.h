#ifndef RK_INTERNAL_H
#define RK_INTERNAL_H

#include "rk_hw_base.h"
#include <rockchip/rk_mpi.h>
#include <rockchip/mpp_meta.h>
#include <rga/rga.h>
#include <rga/RgaApi.h>

typedef struct {
    MppApi *mapi;
    MppCtx mctx;
    MppEncCfg mcfg;
    RK_EncConfig user_cfg;
    MppBufferGroup buf_group;
} RK_EncInternal;

typedef struct {
    MppApi *mapi;
    MppCtx mctx;
    MppBufferGroup buf_group;
} RK_DecInternal;

/* Helper to convert RK_PixelFormat to MppFrameFormat */
MppFrameFormat rk_fmt_to_mpp(RK_PixelFormat fmt);

/* Helper to convert RK_PixelFormat to Rga format */
int rk_fmt_to_rga(RK_PixelFormat fmt);

#endif /* RK_INTERNAL_H */
