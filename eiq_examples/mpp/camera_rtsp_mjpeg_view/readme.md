# camera_rtsp_mjpeg_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to receive an MJPEG video stream over RTSP/RTP (WiFi), decode it, and display it on screen.
<!-- end:summary -->

The board connects to the configured WiFi access point, opens an RTSP session to a PC server, and continuously receives MJPEG frames, decoding and displaying each one. This example has no machine learning inference; it exercises the RTSP/RTP source, the JPEG decoder, and the display.

### Key Features

- **Use-case**: RTSP/RTP MJPEG video streaming client over WiFi
- **Source**: RTSP/RTP MJPEG stream from a PC server
- **Decoder**: Hardware JPEG decoder (or software fallback)
- **Output**: Decoded video displayed on the panel
- **Inference Engine**: none

---

## Project Files

| File | Description |
|------|-------------|
| `camera_rtsp_mjpeg_view.c` | Example main function and pipeline setup |
| `CMakeLists.txt` | CMake build configuration |
| `app.cmake` | Application-specific CMake settings |
| `example.yml` | Example metadata descriptor |
| `readme.md` | This documentation file |

### Project Structure in MCU SDK

Only primary files are listed here:

```bash
Path_to_MCUSDK/mcuxsdk/examples/
├── eiq_examples/
│   └── mpp/
│       └── camera_rtsp_mjpeg_view/
│           ├── app.cmake
│           ├── camera_rtsp_mjpeg_view.c
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_rtsp_mjpeg_view/
                        ├── mpp_config.h       # HAL + application configuration
                        ├── test_config.h      # RTSP server address, port and stream path
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The RTSP server address, port, and stream path are configured in the per-board `test_config.h`. See [RTSP/RTP Client](../../../../middleware/eiq/mpp/docs/rtsp_rtp_client.md) for the client details.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Source and Displays

The source is an RTSP/RTP MJPEG network stream; the display device is selected in the per-board `mpp_config.h`.

| Board | Source | Display |
|-------|--------|---------|
| FRDM-IMXRT700 | RTSP/RTP MJPEG stream over WiFi (`HAL_ENABLE_RTSP_SRC`) | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |

---

## Configuration Defines

These defines are set in the per-board `mpp_config.h` (and `test_config.h` for the RTSP server settings).

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_RTSP_SRC` | 1 to enable the RTSP/RTP source HAL. |
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_*` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
| `HAL_ENABLE_GFX_DEV_GPU` / `_Pxp` / `_Cpu` | Selects the graphics backend (GPU/VGLite, PXP, CPU). |
| `HAL_ENABLE_JPEG_HW` / `HAL_ENABLE_JPEG_CPU` | Selects the hardware or software JPEG decoder. |
| `HAL_ENABLE_INFERENCE_TFLITE` | 0 (this example does not use inference). |
| `HAL_VGLITE_HEAP_SZ`, `HAL_VGLITE_BUFFER_ALIGN`, `HAL_GPU_CHIPID` | VGLite GPU heap size, alignment, chip ID. |
| `HAL_DISPLAY_MAX_BPP` | Maximum bytes per pixel of the display. |
| `HAL_LOG_LEVEL` | HAL log verbosity: 0 ERR, 1 INFO, 2 DEBUG. |
| `HAL_MUTEX_TIMEOUT_MS` | HAL mutex lock timeout in milliseconds. |

> **Note on `HAL_LOG_LEVEL`**: this define selects the log verbosity
> (0 ERR, 1 INFO, 2 DEBUG, 3 FULL). It can be set from the command line
> (`build_mpp.py -d <level>`), from `mpp_config.h`, from `reconfig.cmake`,
> or from `prj.conf` (Kconfig: `CONFIG_FORCE_HAL_LOG_LEVEL=y` plus one of
> `CONFIG_HAL_LOG_ERR/INFO/DEBUG/FULL=y`). When more than one source is used,
> Kconfig wins, then the command line, then `mpp_config.h`. See
> [MPP logging](../../../../middleware/eiq/mpp/docs/logging.md) for the full
> description of the logging mechanism and its configuration defines.
### Application configuration (optional)

| Define | Behavior when set |
|--------|-------------------|
| `APP_DISPLAY_*` | Display device name, resolution, and pixel format. |
| `IMG_CONVERT_DEV_NAME` | Graphics backend used for image conversion (default `gfx_CPU`). |
| `IMG_DECODE_DEV_NAME` | JPEG decoder backend used for image decoding (default `jpeg_CPU`). |
| `APP_DISPLAY_LANDSCAPE_ROTATE` | Display rotation for the panel orientation. |
| `APP_RC_CYCLE_INC` / `APP_RC_CYCLE_MIN` | Pipeline run-to-completion cycle timing. |
| `configGW_ADDR0..3`, `RTSP_SERVER_PORT`, `RTSP_STREAM_PATH` | RTSP server address, port, and stream path (in `test_config.h`). |

---

## Use-case Description

### High-level description
```
   +-------------+      +-------------+      +-------------+      +-------------+
   |    RTSP     |      |    JPEG     |      |             |      |             |
   |   source    | -->  |   decoder   | -->  |  2D convert | -->  |    Display  |
   |  (MJPEG)    |      |             |      |(color+scale)|      |             |
   +-------------+      +-------------+      +-------------+      +-------------+
```

### Detailed description

Application creates a single pipeline:

- The RTSP source element connects to the PC RTSP server over WiFi and receives MJPEG frames.
- The JPEG decoder element decodes each MJPEG frame to raw image data.
- The 2D convert element performs color conversion and scaling to the display format and resolution.
- The display element shows the decoded video.

### Pipeline elements description

* RTSP source element receives the MJPEG stream from the configured RTSP server.
* JPEG decoder element decodes the MJPEG frames to raw image data (hardware decoder by default).
* 2D convert element performs color space conversion to the display pixel format and scaling to the display resolution.
* Display element is configured for a specific pixel format and resolution (board dependent).

---

## Running the Demo

RTSP/RTP server setup on PC (MediaMTX + GStreamer):

Step 1 - Start the RTSP server:
```bash
./mediamtx
```

Step 2 - Capture from a USB webcam (`/dev/video0`) and publish as MJPEG over RTSP:
```bash
gst-launch-1.0 v4l2src device=/dev/video0 \
  ! video/x-raw,width=1280,height=720,format=YUY2 \
  ! videorate \
  ! video/x-raw,framerate=20/1 \
  ! jpegenc \
  ! rtspclientsink location=rtsp://<server_ip>:<port>/<path> protocols=udp
```
where the server IP, port, and stream path are the values defined in the per-board `test_config.h`.

EXPECTED OUTPUTS:
- The received video stream should be displayed on the screen.
- Logs below should be displayed on the debug console.

Logs for camera_rtsp_mjpeg_view example should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_3.6.0]
[00:00:02.500] [INF] Connecting to WiFi AP ...
[00:00:05.800] [INF] RTSP session opened
[00:00:06.000] [INF] Receiving MJPEG stream
```

---

## Important Notes

This example requires a working WiFi connection and a reachable RTSP server that publishes an MJPEG stream. The RTSP server address, port, and stream path must match the values in the per-board `test_config.h`. See [RTSP/RTP Client](../../../../middleware/eiq/mpp/docs/rtsp_rtp_client.md) for more details.

---

## Supported Boards

- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
