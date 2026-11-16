# static_image_persondetect_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create a person detection use-case using a static image as the source.
<!-- end:summary -->

The machine learning framework used is TensorFlow Lite Micro. The person detection model used is a quantized persondetect model that detects multiple persons in an input image.

### Key Features

- **Use-case**: Person detection from a static image
- **Model**: Quantized persondetect (160x128)
- **Model Input**: 160x128 RGB888 image
- **Source**: Static image header
- **Output**: Multiple person bounding boxes
- **Inference Engine**: TensorFlow Lite Micro (NPU via Neutron on i.MX RT700)

### Model Origin

- **Base model file**: `models/persondetect/persondetect_160_128.tflite`

---

## Project Files

| File | Description |
|------|-------------|
| `static_image_persondetect_view.c` | Example main function and pipeline setup |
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
│       └── static_image_persondetect_view/
│           ├── app.cmake
│           ├── static_image_persondetect_view.c
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── static_image_persondetect_view/
                        ├── mpp_config.h       # HAL + application configuration + model selection
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The model data headers are generated from the `.tflite` files under `middleware/eiq/mpp/models/persondetect/` and selected via the `APP_TFLITE_PERSONDETECT_DATA` / `APP_TFLITE_PERSONDETECT_INFO` defines in the per-board `mpp_config.h`.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Source and Displays

This example has no camera; the source is a static image compiled into the firmware (selected by `APP_SRC_IMAGE_NAME`).

| Board | Source | Display |
|-------|--------|---------|
| MIMXRT700-EVK | Static image (`APP_SRC_IMAGE_NAME`) | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |
| FRDM-IMXRT700 | Static image (`APP_SRC_IMAGE_NAME`) | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |
| MIMXRT2660-EVK | Static image (`APP_SRC_IMAGE_NAME`) | RK055 via DCIF (`HAL_ENABLE_DISPLAY_DEV_DcifRk055`) |

To use a different static image, change the `APP_SRC_IMAGE_NAME` define in the per-board `mpp_config.h` to another image header from the `images/` folder.

---

## Configuration Defines

These defines are set in the per-board `mpp_config.h`.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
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
| `APP_SRC_IMAGE_NAME` | Static image header used as the pipeline source. |
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) model variant. |
| `APP_USE_NEUTRON16_MODEL` | Selects the MCXN94x NPU (npu16) model variant. |
| (neither NEUTRON define) | Uses the plain CPU `.tflite` model variant. |
| `APP_TFLITE_PERSONDETECT_DATA` / `APP_TFLITE_PERSONDETECT_INFO` | Headers holding the persondetect model byte array and metadata. |
| `APP_DISPLAY_*` | Display device name, resolution, and pixel format. |
| `APP_DISPLAY_LANDSCAPE_ROTATE` | Display rotation (e.g. `ROTATE_90`) needed when the panel is portrait. |
| `APP_GFX_BACKEND_NAME` | Name of the graphics backend used by the application. |

---

## Use-case Description

### High-level description
```
                                                                   +--------------------------------------------------------+
                                                                   |                                                        |
                                                                   |                                                        |
                                                                  \ /                                                       |
                  +-------------+      +-------------+      +-------------+      +-------------+      +-------------+       |
                  |             |      |             |      |             |      |             |      |             |       |
Pipeline 0        |static image | -->  |  2D convert | -->  |   labeled   | -->  |  2D convert | -->  |    Display  |       |
                  |             |  |   |(color+flip) |      |  rectangle  |      | (rotation)  |      |             |       |
                  +-------------+  |   +-------------+      +-------------+      +-------------+      +-------------+       |
                                   |                                                                                        |
                                   |     +-------------+      +--------------+      +-------------+                         |
                                   |     |             |      |              |      |             |                         |
Pipeline 1                         +---> |  2D convert | -->  | ML Inference | -->  |  NULL sink  |                         |
                                         |             |      |              |      |             |                         |
                                         +-------------+      +--------------+      +-------------+                         |
                                                                       |                                                    |
                                                                       |                                                    |
        +-----------------+                                            |                                                    |
        |  Main app:      |                                            |                                                    |
        | ML output       |   <----- ML Inference output callback -----+                                                    |
        | post processing |                                                                                                 |
        |                 |   ------   labeled rectangle update   ----------------------------------------------------------+
        +-----------------+
```

### Detailed description

Application creates two pipelines:

- One pipeline that runs the static image preview.
- Another pipeline that runs the ML inference on the image coming from the static image.
- Pipeline 1 is split from pipeline 0.
- Pipeline 0 executes the processing of each element sequentially and CANNOT be preempted by another pipeline.
- Pipeline 1 executes the processing of each element sequentially but CAN be preempted.

### Pipeline elements description

* Static image element is configured for a specific pixel format and resolution (board dependent).
* Display element is configured for a specific pixel format and resolution (board dependent).
* 2D convert element on pipeline 0 is configured to perform:
  - color space conversion from the static image pixel format to the display pixel format
  - rotation depending on the display orientation compared to landscape mode (NB: rotation should be performed after the labeled rectangle to get labels in the right orientation)
* 2D convert element on pipeline 1 is configured to perform:
  - color space conversion from the static image pixel format to RGB888
  - cropping to maintain image aspect ratio
  - scaling to 160x128 as mandated by the person detection model
* The labeled rectangle element draws a crop window from which the static image is sent to the ML inference element.
* The ML inference element runs an inference on the image pre-processed by the 2D convert element.
* The NULL sink element closes pipeline 1 (in MPP concept, only sink elements can close a pipeline).
* At every inference, the ML inference element invokes a callback containing the inference outputs. These outputs are post-processed by the callback client component (in this case, the main task of the application).

---

## Running the Demo

EXPECTED OUTPUTS:
- For each detected person, a rectangle should be displayed on the screen.
- Logs below should be displayed on the debug console.

Logs for static_image_persondetect_view example using a TensorFlow Lite Micro model should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_3.1.0]
[00:00:00.125] [LOG] Inference Engine: TensorFlow-Lite Micro
[00:00:01.000] [LOG] inference time 66 ms
[00:00:01.000] [LOG] persondetect : box 0 label person score 89(%)
[00:00:01.066] [LOG] inference time 65 ms
[00:00:01.066] [LOG] persondetect : box 0 label person score 89(%)
[00:00:01.131] [LOG] inference time 65 ms
[00:00:01.131] [LOG] persondetect : box 0 label person score 89(%)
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
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
