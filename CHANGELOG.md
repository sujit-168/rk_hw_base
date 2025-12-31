# Changelog - RK-HW-BASE

All notable changes to the Rockchip Hardware Base Middleware.

## [v1.0.0] - 2026-01-01

### Added
- **Unified C API**: High-level interface for Decoder, Encoder, and RGA Processor.
- **Buffer Management**: Support for MppBuffer based hardware memory allocation and DMABUF handling.
- **MPP Multi-format support**: Initial support for H.264 (AVC) and H.265 (HEVC) coding.
- **RGA Integration**: Support for scaling and format conversion (Color Space Conversion).

### Fixed
- **Bitrate Warnings**: Fixed "invalid bit per second" warnings in MPP by properly initializing `bps_max` and `bps_min`.
- **Buffer Leakage**: Fixed potential memory leaks by ensuring `mpp_buffer_group_get` is called once per context and properly cleaned up.
- **External Buffer Support**: Improved `rk_buffer_alloc` to correctly support external buffers for hardware encoders.
- **Compilation**: Fixed various implicit declaration and type mismatch issues.
