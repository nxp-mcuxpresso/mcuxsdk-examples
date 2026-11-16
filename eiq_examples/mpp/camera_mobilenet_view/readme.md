# camera_mobilenet_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create an image classification use-case using a camera as the source. The model used is MobileNetV1.
<!-- end:summary -->

The machine learning framework used is TensorFlow Lite Micro. The image classification model used is a quantized MobileNetV1 convolutional neural network model that classifies the input image into one of 1000 output classes.

### Key Features

- **Use-case**: Image classification from camera
- **Model**: Quantized Mobilenet V1 0.25 128 convolutional neural network
- **Model Input**: 128x128 RGB888 image
- **Output**: Classification into one of 1000 classes
- **Inference Engine**: TensorFlow Lite Micro (CPU, or NPU via Neutron on supported boards)

### Model Origin

- **Source**: [LiteRT (TensorFlow Lite) trained models](https://ai.google.dev/edge/litert/models/trained)
- **Base model file**: `models/mobilenet_v1_0.25_128_quant_int8/mobilenet_v1_0.25_128_quant_int8.tflite`

---

## Project Files

| File | Description |
|------|-------------|
| `camera_mobilenet_view.c` | Example main function and pipeline setup |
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
│       └── camera_mobilenet_view/
│           ├── app.cmake
│           ├── camera_mobilenet_view.c
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_mobilenet_view/
                        ├── mpp_config.h       # HAL + application configuration
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The model data headers are generated from the `.tflite` files under `middleware/eiq/mpp/models/mobilenet_v1_0.25_128_quant_int8/` and selected via the `APP_TFLITE_MOBILENET_DATA` / `APP_TFLITE_MOBILENET_INFO` defines in the per-board `mpp_config.h`.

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

**Switching to the USB camera** (MIMXRT700-EVK / FRDM-IMXRT700): add `-DUSE_USB_CAMERA` to the macros in `reconfig.cmake`. When `USE_USB_CAMERA` is defined, the FlexIO OV7670 HAL device is disabled, the USB UVC device is enabled, and the camera format switches to MJPEG (`MATCH_FORMAT_MJPEG`); the JPEG decoder is then inserted in the pipeline.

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
| `APP_TFLITE_MOBILENET_DATA` | Header file holding the model byte array (selected per NPU/CPU variant). |
| `APP_TFLITE_MOBILENET_INFO` | Header file holding the model metadata. |
| `APP_CAMERA_*` / `APP_DISPLAY_*` | Camera and display device name, resolution, and pixel format. |
| `SCALED_VIEW` | Scales the camera view to fit the display while keeping aspect ratio. |
| `APP_DISPLAY_LANDSCAPE_ROTATE` / `APP_SRC_DISPLAY_FLIP` | Display rotation and image flip for the panel orientation. |
| `APP_GFX_BACKEND_NAME` / `APP_DECODE_BACKEND_NAME` | Graphics and JPEG-decode backend names. |
| `APP_RC_CYCLE_INC` / `APP_RC_CYCLE_MIN` | Pipeline run-to-completion cycle timing. |

---

## Use-case Description

HOW TO USE THE APPLICATION:
To classify an image, place an image in front of the camera so that it fits in the blue rectangle in the middle of the display. Some images will work better than others.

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

- One pipeline that runs the camera preview.
- Another pipeline that runs the ML inference on the image coming from the camera.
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
  - scaling to 128x128 as mandated by the image classification model
  - image flip if required by the display orientation
* The labeled rectangle element draws a crop window from which the camera image is sent to the ML inference element. The labeled rectangle element also displays the label of the object detected.
* The ML inference element runs an inference on the image pre-processed by the 2D convert element.
* The NULL sink element closes pipeline 1 (in MPP concept, only sink elements can close a pipeline).
* At every inference, the ML inference element invokes a callback containing the inference outputs. These outputs are post-processed by the callback client component (in this case, the main task of the application).

---

## Running the Demo

EXPECTED OUTPUTS:
- Detected label should be displayed on the screen.
- Pipeline tasks statistics are displayed on the console.
- Logs below should be displayed on the debug console.

Logs for camera_mobilenet_view example using a TensorFlow Lite Micro model should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_1.0.0]
[00:00:00.125] [LOG] Inference Engine: TensorFlow-Lite Micro
[00:00:01.000] [LOG] API stats ------------------------------
[00:00:01.000] [LOG] rc_cycle = 43 ms rc_cycle_max 99 ms
[00:00:01.000] [LOG] pr_slot  = 56 ms pr_rounds 1 app_slot 4 ms
[00:00:01.000] [LOG] MPP stats ------------------------------
[00:00:01.000] [LOG] mpp 80082C40 exec_time 43 ms
[00:00:01.000] [LOG] mpp 80082F20 exec_time 52 ms
[00:00:01.000] [LOG] Element stats --------------------------
[00:00:01.000] [LOG] mobilenet : exec_time 48 ms
[00:00:01.000] [LOG] mobilenet : No label detected (0%)
[00:00:02.000] [LOG] API stats ------------------------------
[00:00:02.000] [LOG] rc_cycle = 43 ms rc_cycle_max 99 ms
[00:00:02.000] [LOG] pr_slot  = 56 ms pr_rounds 1 app_slot 4 ms
[00:00:02.000] [LOG] MPP stats ------------------------------
[00:00:02.000] [LOG] mpp 80082C40 exec_time 43 ms
[00:00:02.000] [LOG] mpp 80082F20 exec_time 52 ms
[00:00:02.000] [LOG] Element stats --------------------------
[00:00:02.000] [LOG] mobilenet : exec_time 49 ms
[00:00:02.000] [LOG] mobilenet : mosquito net (32%)
```

---

## Important Notes

TensorFlow Lite Micro is an optional engine for the ML Inference component of MPP. This project embeds NXP's custom TensorFlow Lite Micro code by default. TensorFlow Lite allows short-listing the "Operations" used by a specific model in order to reduce the binary image footprint. This is done by implementing the function:

```cpp
tflite::MicroOpResolver &MODEL_GetOpsResolver()
```

If this example uses TensorFlow Lite Micro, it implements its own function `MODEL_GetOpsResolver` dedicated to Mobilenet. Users may provide their own implementation of `MODEL_GetOpsResolver` when using a different model.

---

## Replace the model file

If you need to replace the model with your own, you convert your `.tflite` model to a C header array and update the `APP_TFLITE_MOBILENET_DATA` / `APP_TFLITE_MOBILENET_INFO` defines in the per-board `mpp_config.h` to point to it.

For NPU boards, MPP uses the eIQ **Neutron compiler** (`neutron-compiler`) to convert a `.tflite` model into an NPU-optimized model and its corresponding `.h` header. MPP wraps this flow in the helper script `tools/convert_models.py`.

### Step 1: Set the compiler environment variables

```bash
# Neutron compiler for i.MX RT700 (npu64)
export CONVERTER_RT700_PATH="/path/to/neutron-compiler-rt700"
# Neutron compiler for MCXN94x (npu16)
export CONVERTER_MCXN_PATH="/path/to/neutron-compiler-mcxn"
```

### Step 2: Convert the model

The exact command run by `tools/convert_models.py` for the Mobilenet model is:

```bash
# i.MX RT700 (npu64) target
neutron-compiler --input mobilenet_v1_0.25_128_quant_int8.tflite \
                 --output mobilenet_v1_0.25_128_quant_int8_npu64.tflite --target imxrt700

# MCXN94x (npu16) target
neutron-compiler --input mobilenet_v1_0.25_128_quant_int8.tflite \
                 --output mobilenet_v1_0.25_128_quant_int8_npu16.tflite --target mcxn94x
```

Or simply run the helper script, which converts all MPP models for both targets and regenerates their headers:

```bash
python3 tools/convert_models.py
```

For this model the generated headers use the `mobilenetv1_model_data` variable-name prefix (e.g. `mobilenetv1_model_data_npu64_tflite.h`). For a CPU-only build, keep the plain `.tflite` model and generate its header with `xxd -i model.tflite > model.h`.

### Step 3: Point the example to the new model

Update the model defines in the per-board `mpp_config.h`:

```c
#define APP_TFLITE_MOBILENET_DATA "mobilenetv1_model_data_npu64_tflite.h"
#define APP_TFLITE_MOBILENET_INFO "mobilenetv1_model_data_npu64_tflite_info.h"
```

If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)
- [EVKB-MIMXRT1170](../../../_boards/evkbmimxrt1170/eiq_examples/mpp/board_readme.md)
- [FRDM-MCXN947](../../../_boards/frdmmcxn947/eiq_examples/mpp/board_readme.md)
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
