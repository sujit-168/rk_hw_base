# RK-HW-BASE: Rockchip Hardware Acceleration Middleware

A simplified, high-level C middleware layer for Rockchip RK35xx series that abstracts `libmpp` and `librga` into a unified API.

## Overview

`rk_hw_base` provides a developer-friendly interface for:
- **Video Decoding**: Support for H.264, H.265 via Rockchip VPU.
- **Video Encoding**: Support for H.264, H.265 via Rockchip VPU.
- **Image Processing**: Scaling and Color Space Conversion via Rockchip RGA.
- **Buffer Management**: DMABUF based zero-copy data path.

## Prerequisites & Dependencies

To build and run this library, you need the following Rockchip libraries installed on your system:

- **librockchip_mpp**: Media Process Platform for VůU.
- **librga**: Rockchip Graphics 2D Accelerator.
- **Linux Kernel**: With DMABUF and compatible DRM support (Standard on Rockchip RK35xx SDKs).

## Building the Library

```bash
cd rk_hw_base
make
```
The shared library will be generated in the `lib/` directory.

## Usage Example

```c
#include "rk_hw_base.h"

// Create encoder
RK_EncCfg cfg = {1920, 1080, 1000000, 30, 1, 30, 1};
RK_EncCtx ctx = rk_encoder_create(RK_CODING_AVC, &cfg);

// Send frame
RK_Frame frame;
rk_buffer_alloc(&frame.buffer, 1920, 1080, RK_FMT_NV12);
rk_encoder_send_frame(ctx, &frame);

// Receive packet
RK_Packet pkt;
rk_encoder_receive_packet(ctx, &pkt);

// Cleanup
rk_encoder_destroy(ctx);
```

## Acknowledgments

Special thanks to the following projects for their inspiration and foundational work:

- **[Rockchip MPP](https://github.com/rockchip-linux/mpp)**: The core media processing platform.
- **[Rockchip RGA](https://github.com/airockchip/librga)**: The 2D graphics acceleration engine.
- **[ffmpeg-rockchip](https://github.com/nyanmisaka/ffmpeg-rockchip)**: For providing high-performance implementation patterns for Rockchip hardware in FFmpeg.
- **[nvmpi](https://github.com/KeySlab/nvmpi)**: For the high-level API design inspiration that makes hardware acceleration accessible.

## License

This project is licensed under the LGPL (v2.1 or later), consistent with the Rockchip MPP licensing.
