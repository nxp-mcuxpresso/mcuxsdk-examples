# camera_persondetect_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create a person detection use-case using a camera (or a static image) as the source.
<!-- end:summary -->

The machine learning framework used is TensorFlow Lite Micro. The person detection model used is a quantized persondetect model that detects multiple persons in an input image.

### Key Features

- **Use-case**: Person detection from camera
- **Model**: Quantized persondetect (160x128)
- **Model Input**: 160x128 RGB888 image
- **Output**: Multiple person bounding boxes
- **Inference Engine**: TensorFlow Lite Micro (CPU, or NPU via Neutron on supported boards)

### Model Origin

- **Base model file**: `models/persondetect/persondetect_160_128.tflite`

---

## Project Files

| File | Description |
|------|-------------|
| `camera_persondetect_view.c` | Example main function and pipeline setup |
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
│       └── camera_persondetect_view/
│           ├── app.cmake
│           ├── camera_persondetect_view.c
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_persondetect_view/
                        ├── mpp_config.h       # HAL + application configuration
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The model data headers are generated from the `.tflite` files under `middleware/eiq/mpp/models/persondetect/` and selected via the `APP_TFLITE_PERSONDETECT_DATA` / `APP_TFLITE_PERSONDETECT_INFO` defines in the per-board `mpp_config.h`.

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
| FRDM-MCXN947 | OV7670 via EZH (`HAL_ENABLE_CAMERA_DEV_EzhOv7670`) | - | McuLcd ST7796S (`HAL_ENABLE_DISPLAY_DEV_McuLcdST7796S`) |
| MIMXRT2660-EVK | OV5640 via MIPI CSI-2 + ISI (`HAL_ENABLE_CAMERA_DEV_IsiOv5640`) | - | RK055 via DCIF (`HAL_ENABLE_DISPLAY_DEV_DcifRk055`) |

**Switching to the USB camera** (MIMXRT700-EVK / FRDM-IMXRT700): add `-DUSE_USB_CAMERA` to the macros in `reconfig.cmake`. When defined, the FlexIO OV7670 HAL device is disabled, the USB UVC device is enabled, and the camera format switches to MJPEG (`MATCH_FORMAT_MJPEG`); the JPEG decoder is then inserted in the pipeline.

---

## Configuration Defines

These defines are set in the per-board `mpp_config.h`.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_CAMERA` | Enables the camera HAL. |
| `HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670` / `_EzhOv7670` | Enables the FlexIO/EZH OV7670 camera device (1 = on). |
| `HAL_ENABLE_CAMERA_DEV_USB` | Enables the USB UVC camera device (1 = on). |
| `HAL_ENABLE_CAMERA_DEV_MipiOv5640` | Enables the MIPI OV5640 camera device (1 = on). |
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_*` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
| `HAL_ENABLE_JPEG_HW` / `HAL_ENABLE_JPEG_CPU` | Selects the hardware or software JPEG decoder (USB/MJPEG cameras). |
| `HAL_ENABLE_GFX_DEV_GPU` / `_Pxp` / `_Cpu` | Selects the graphics backend (GPU/VGLite, PXP, CPU). |
| `HAL_ENABLE_INFERENCE_TFLITE` | 1 to enable the TensorFlow Lite Micro inference engine. |
| `HAL_TFLM_TENSOR_ARENA_SIZE_KB` | Size (KB) of the TFLite Micro tensor arena. |
| `HAL_TFLITE_BUFFER_ALIGN` | TFLite input/output buffer alignment (64 B when using the GPU backend). |
| `HAL_TENSOR_ARENA_NCACHE` | Places the tensor arena in non-cacheable memory (improves NPU operators). |
| `HAL_VGLITE_HEAP_SZ`, `HAL_VGLITE_BUFFER_ALIGN`, `HAL_GPU_CHIPID` | VGLite GPU heap size, alignment, chip ID. |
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
| `USE_USB_CAMERA` | Build-time switch (in `reconfig.cmake`) to use the USB UVC camera. |
| `MATCH_FORMAT` | USB camera stream format: `MATCH_FORMAT_ANY` (0), `MATCH_FORMAT_MJPEG` (1), `MATCH_FORMAT_UNCOMPRESSED` (2). |
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) model variant. |
| `APP_USE_NEUTRON16_MODEL` | Selects the MCXN94x NPU (npu16) model variant. |
| (neither NEUTRON define) | Uses the plain CPU `.tflite` model variant. |
| `APP_TFLITE_PERSONDETECT_DATA` / `APP_TFLITE_PERSONDETECT_INFO` | Headers holding the persondetect model byte array and metadata. |
| `APP_CAMERA_*` / `APP_DISPLAY_*` | Camera and display device name, resolution, and pixel format. |
| `SCALED_VIEW` | Scales the camera view to fit the display while keeping aspect ratio. |
| `APP_DISPLAY_LANDSCAPE_ROTATE` / `APP_SRC_DISPLAY_FLIP` | Display rotation and image flip for the panel orientation. |
| `APP_GFX_BACKEND_NAME` / `APP_DECODE_BACKEND_NAME` | Graphics and JPEG-decode backend names. |
| `APP_RC_CYCLE_INC` / `APP_RC_CYCLE_MIN` | Pipeline run-to-completion cycle timing. |

---

## Use-case Description

### High-level description
```
                                                                           +--------------------------------------------------------------+
                                                                           |                                                              |
                                                                           |                                                              |
                                                                          \ /                                                             |
             +-------------+     +-----------+     +-------------+      +-------------+      +------------------+       +-------------+   |
             |             |     |   JPEG    |     |             |      |             |      |                  |       |             |   |
Pipeline 0   |    camera   | --> |  decoder  | --> |  2D convert | -->  |   labeled   | -->  |    2D convert    |  -->  |    Display  |   |
             |             |     | (usb cam) |  |  |(color+flip) |      |  rectangle  |      | (rotation+scale) |       |             |   |
             +-------------+     +-----------+  |  +-------------+      +-------------+      +------------------+       +-------------+   |
                                                |                                                                                         |
                                                |    +-------------+      +--------------+      +-------------+                           |
                                                |    |             |      |              |      |             |                           |
Pipeline 1                                      +--> |  2D convert | -->  | ML Inference | -->  |  NULL sink  |                           |
                                                     |             |      |              |      |             |                           |
                                                     +-------------+      +--------------+      +-------------+                           |
                                                                                   |                                                      |
                                                                                   |                                                      |
    +-----------------+                                                            |                                                      |
    |  Main app:      |                                                            |                                                      |
    | ML output       |   <----- ML Inference output callback ---------------------+                                                      |
    | post processing |                                                                                                                   |
    |                 |   ------ Adding detected labeled rectangles ----------------------------------------------------------------------+
    +-----------------+
```

### Detailed description

Application creates two pipelines:

- One pipeline that runs the camera or static image preview.
- Another pipeline that runs the ML inference on the image coming from the camera or the static image.
- Pipeline 1 is split from pipeline 0.
- Pipeline 0 executes the processing of each element sequentially and CANNOT be preempted by another pipeline.
- Pipeline 1 is composed of two parts: one that CANNOT be preempted (2D convert element) and one that CAN be preempted (ML inference).

### Pipeline elements description

* Camera element is configured for a specific pixel format and resolution (board dependent).
* Display element is configured for a specific pixel format and resolution (board dependent).
* JPEG decoder element decodes the camera input stream from JPEG format to raw image data (YUV format). This element is present in the pipeline only when the camera output is in JPEG format (e.g. USB camera).
* First 2D convert element on pipeline 0 is configured to perform:
  - color space conversion from camera pixel format to the display pixel format
  - image flip if required by the display orientation
* Second 2D convert element on pipeline 0 is configured to perform:
  - rotation depending on the display orientation compared to camera orientation
  - scaling to match the display resolution
* 2D convert element on pipeline 1 is configured to perform:
  - color space conversion from camera pixel format to RGB888
  - cropping to maintain image aspect ratio
  - scaling to 160x128 as mandated by the person detection model
  - image flip if required by the display orientation
* The labeled rectangle element draws a crop window from which the camera image is sent to the ML inference element.
* The ML inference element runs an inference on the image pre-processed by the 2D convert element.
* The NULL sink element closes pipeline 1 (in MPP concept, only sink elements can close a pipeline).
* At every inference, the ML inference element invokes a callback containing the inference outputs. These outputs are post-processed by the callback client component (in this case, the main task of the application).

---

## Running the Demo

EXPECTED OUTPUTS:
- For each detected person, a rectangle should be displayed on the screen.
- Logs below should be displayed on the debug console.

Logs for camera_persondetect_view example using a TensorFlow Lite Micro model should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_3.6.0]
[00:00:00.125] [LOG] Inference Engine: TensorFlow-Lite Micro
[00:00:01.000] [LOG] Element stats --------------------------
[00:00:01.000] [LOG] Persondetect : exec_time 405 ms
[00:00:01.000] [LOG] Number of detections : 1
[00:00:01.000] [LOG] box 0 --> score 37 %
[00:00:01.000] [LOG]  Left=64, Top=49, Right=115, Bottom=128
[00:00:01.000] [LOG] -------------------------------------------
[00:00:01.410] [LOG] Element stats --------------------------
[00:00:01.410] [LOG] Persondetect : exec_time 405 ms
[00:00:01.410] [LOG] No person detected
[00:00:01.820] [LOG] Element stats --------------------------
[00:00:01.820] [LOG] Persondetect : exec_time 405 ms
[00:00:01.820] [LOG] Number of detections : 1
[00:00:01.820] [LOG] box 0 --> score 43 %
[00:00:01.820] [LOG]  Left=63, Top=55, Right=113, Bottom=128
[00:00:01.820] [LOG] -------------------------------------------
```

---

## Important Notes

TensorFlow Lite Micro is an optional engine for the ML Inference component of MPP. This project embeds NXP's custom TensorFlow Lite Micro code by default. TensorFlow Lite allows short-listing the "Operations" used by a specific model in order to reduce the binary image footprint. This is done by implementing the function:

```cpp
tflite::MicroOpResolver &MODEL_GetOpsResolver()
```

This example implements its own function `MODEL_GetOpsResolver` dedicated to persondetect. Users may provide their own implementation of `MODEL_GetOpsResolver` when using a different model.

---

## Replace the model file

If you need to replace the model with your own, you convert your `.tflite` model to a C header array and update the `APP_TFLITE_PERSONDETECT_DATA` / `APP_TFLITE_PERSONDETECT_INFO` defines in the per-board `mpp_config.h` to point to it.

For NPU boards, MPP uses the eIQ **Neutron compiler** (`neutron-compiler`) to convert a `.tflite` model into an NPU-optimized model and its corresponding `.h` header. MPP wraps this flow in the helper script `tools/convert_models.py`.

### Step 1: Set the compiler environment variables

```bash
# Neutron compiler for i.MX RT700 (npu64)
export CONVERTER_RT700_PATH="/path/to/neutron-compiler-rt700"
# Neutron compiler for MCXN94x (npu16)
export CONVERTER_MCXN_PATH="/path/to/neutron-compiler-mcxn"
```

### Step 2: Convert the model

The exact command run by `tools/convert_models.py` for the persondetect model is:

```bash
# i.MX RT700 (npu64) target
neutron-compiler --input persondetect_160_128.tflite \
                 --output persondetect_160_128_npu64.tflite --target imxrt700

# MCXN94x (npu16) target
neutron-compiler --input persondetect_160_128.tflite \
                 --output persondetect_160_128_npu16.tflite --target mcxn94x
```

Or run the helper script, which converts all MPP models and regenerates their headers:

```bash
python3 tools/convert_models.py
```

The generated headers are `persondetect_160_128_npu64_tflite.h` and `persondetect_160_128_npu16_tflite.h`. For a CPU-only build, keep the plain `.tflite` model and generate its header with `xxd -i model.tflite > model.h`.

### Step 3: Point the example to the new model

Update the model defines in the per-board `mpp_config.h` to reference the regenerated header. If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)
- [EVKB-MIMXRT1170](../../../_boards/evkbmimxrt1170/eiq_examples/mpp/board_readme.md)
- [FRDM-MCXN947](../../../_boards/frdmmcxn947/eiq_examples/mpp/board_readme.md)
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
