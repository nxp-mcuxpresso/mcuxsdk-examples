# camera_view

## Overview

<!-- start:summary -->
This basic example demonstrates how to use the Media Processing Pipeline (MPP) library to create a simple camera preview pipeline. It also shows how to stop and re-start the pipeline after 3 seconds.
<!-- end:summary -->

### Key Features

- **Use-case**: Camera preview (no ML inference)
- **Source**: Camera (board dependent: FlexIO/MIPI or USB camera)
- **Sink**: Display (board dependent)
- **Highlight**: Demonstrates stopping and restarting a running pipeline

---

## Project Files

| File | Description |
|------|-------------|
| `camera_view.c` | Example main function and pipeline setup |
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
│       └── camera_view/
│           ├── app.cmake
│           ├── camera_view.c
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_view/
                        ├── mpp_config.h       # HAL + application configuration
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The per-board `mpp_config.h` file holds all the camera/display selection and application defines described below.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Cameras and Displays

The camera and display devices are selected in the per-board `mpp_config.h` (and, for the USB camera, by defining `USE_USB_CAMERA` in `reconfig.cmake`).

| Board | Camera (default) | Camera (optional) | Display |
|-------|------------------|-------------------|---------|
| MIMXRT700-EVK | OV7670 via FlexIO (`HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670`) | USB UVC (`USE_USB_CAMERA` -> `HAL_ENABLE_CAMERA_DEV_USB`) | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |
| FRDM-IMXRT700 | OV7670 via FlexIO (`HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670`) | USB UVC (`USE_USB_CAMERA` -> `HAL_ENABLE_CAMERA_DEV_USB`) | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |
| MIMXRT1170-EVKB | MIPI OV5640 (`HAL_ENABLE_CAMERA_DEV_MipiOv5640`) | - | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |
| FRDM-IMXRT1152 | USB UVC (`HAL_ENABLE_CAMERA_DEV_USB`) | - | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |
| FRDM-MCXN947 | OV7670 via EZH (`HAL_ENABLE_CAMERA_DEV_EzhOv7670`) | - | McuLcd ST7796S (`HAL_ENABLE_DISPLAY_DEV_McuLcdST7796S`) |
| MIMXRT2660-EVK | OV5640 via MIPI CSI-2 + ISI (`HAL_ENABLE_CAMERA_DEV_IsiOv5640`) | - | RK055 via DCIF (`HAL_ENABLE_DISPLAY_DEV_DcifRk055`) |

**Switching to the USB camera** (MIMXRT700-EVK / FRDM-IMXRT700): add `-DUSE_USB_CAMERA` to the macros in `reconfig.cmake`. When `USE_USB_CAMERA` is defined, the FlexIO OV7670 HAL device is disabled, the USB UVC device is enabled, and the camera format switches to MJPEG (`MATCH_FORMAT_MJPEG`); the JPEG decoder is then inserted in the pipeline.

---

## Configuration Defines

These defines are set in the per-board `mpp_config.h`. The table below shows the behavior each define controls.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_CAMERA` | Enables the camera HAL. |
| `HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670` / `_EzhOv7670` | Enables the FlexIO/EZH OV7670 camera device (1 = on). |
| `HAL_ENABLE_CAMERA_DEV_USB` | Enables the USB UVC camera device (1 = on). |
| `HAL_ENABLE_CAMERA_DEV_MipiOv5640` | Enables the MIPI OV5640 camera device (1 = on). |
| `HAL_ENABLE_DISPLAY` | Enables the display HAL. |
| `HAL_ENABLE_DISPLAY_DEV_*` | Selects the display device driver (RK055, LcdifRpi7Inch, McuLcdST7796S, ...). |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
| `HAL_ENABLE_JPEG_HW` / `HAL_ENABLE_JPEG_CPU` | Selects the hardware or software JPEG decoder (used with USB/MJPEG cameras). |
| `HAL_ENABLE_GFX_DEV_GPU` / `_Pxp` / `_Cpu` | Selects the graphics backend (GPU/VGLite, PXP, or CPU). |
| `HAL_ENABLE_INFERENCE_TFLITE` | 0 for this example (no ML inference). |
| `HAL_VGLITE_HEAP_SZ`, `HAL_VGLITE_BUFFER_ALIGN`, `HAL_GPU_CHIPID` | VGLite GPU heap size, alignment, and chip ID (GPU boards). |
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
| `USE_USB_CAMERA` | Build-time switch (in `reconfig.cmake`) to use the USB UVC camera instead of the on-board camera. |
| `MATCH_FORMAT` | USB camera stream format: `MATCH_FORMAT_ANY` (0), `MATCH_FORMAT_MJPEG` (1), `MATCH_FORMAT_UNCOMPRESSED` (2). |
| `APP_CAMERA_NAME` / `APP_CAMERA_WIDTH` / `APP_CAMERA_HEIGHT` / `APP_CAMERA_FORMAT` / `APP_CAMERA_FPS` | Camera device name, resolution, pixel format, and frame rate. |
| `APP_DISPLAY_NAME` / `APP_DISPLAY_WIDTH` / `APP_DISPLAY_HEIGHT` / `APP_DISPLAY_FORMAT` | Display device name, resolution, and pixel format. |
| `SCALED_VIEW` (+ `SCALED_VIEW_WIDTH` / `SCALED_VIEW_HEIGHT`) | Scales the camera view to fit the display while keeping aspect ratio. |
| `APP_DISPLAY_LANDSCAPE_ROTATE` | Display rotation (e.g. `ROTATE_90`) needed when the panel is portrait. |
| `APP_SRC_DISPLAY_FLIP` | Image flip applied for the display orientation (`FLIP_NONE`, `FLIP_HORIZONTAL`). |
| `APP_GFX_BACKEND_NAME` / `APP_COLOR_BACKEND_NAME` / `APP_DECODE_BACKEND_NAME` | Names of the graphics, color-convert, and JPEG-decode backends used by the application. |
| `APP_RC_CYCLE_INC` / `APP_RC_CYCLE_MIN` | Pipeline run-to-completion cycle timing (controls effective frame rate). |
| `APP_SKIP_CONVERT_FOR_DISPLAY` | Skips the display convert element to save a buffer (FRDM-MCXN947). |
| `APP_DISPLAY_REMOTE_FB` | Set when the display has a remote frame buffer that allows partial refresh. |
| `APP_STRIPE_MODE` | Enables stripe mode for camera and display transfers (FRDM-MCXN947). |

---

## Pipeline Description

The pipeline created by the application is:
```
+-------------+     +-----------+       +-------------+      +-------------+
|             |     |   JPEG    |       |             |      |             |
|    camera   | --> |  decoder  |  -->  |  2D convert | -->  |    Display  |
|             |     | (usb cam) |       |             |      |             |
+-------------+     +-----------+       +-------------+      +-------------+
```

- **Camera element** is configured for a specific pixel format and resolution (board dependent).
- **Display element** is configured for a specific pixel format and resolution (board dependent).
- **JPEG decoder element** decodes the camera input stream from JPEG format to raw image data (YUV format). This element is present in the pipeline only when the camera output is in JPEG format (e.g. USB camera).
- **2D convert element** is configured to perform:
  - color space conversion from the camera pixel format to the display pixel format
  - rotation depending on the camera vs display orientation
  - scaling to match the display resolution

---

## Running the Demo

EXPECTED OUTPUTS:
- The images captured by the camera should be displayed on the screen.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)
- [EVKB-MIMXRT1170](../../../_boards/evkbmimxrt1170/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT1152](../../../_boards/frdmimxrt1152/eiq_examples/mpp/board_readme.md)
- [FRDM-MCXN947](../../../_boards/frdmmcxn947/eiq_examples/mpp/board_readme.md)
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
