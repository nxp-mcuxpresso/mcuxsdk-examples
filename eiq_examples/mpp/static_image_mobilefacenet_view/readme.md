# static_image_mobilefacenet_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create a face recognition use-case using a static image file as the source.
<!-- end:summary -->

The machine learning framework used is TensorFlow Lite Micro. The face recognition model used is a quantized MobileFaceNet model that outputs a face embedding from an input image; the embedding is compared against a persons database to identify the face.

### Key Features

- **Use-case**: Face recognition from a static image
- **Model**: Quantized MobileFaceNet
- **Model Input**: 96x96 RGB888 image
- **Source**: Static image header (96x96 BGRA)
- **Output**: Face embedding, matched against a persons database
- **Inference Engine**: TensorFlow Lite Micro (CPU, or NPU via Neutron on supported boards)

### Model Origin

- **Base model file**: `models/mobilefacenet/mobilefacenet_96_96.tflite`

---

## Project Files

| File | Description |
|------|-------------|
| `static_image_mobilefacenet_view.c` | Example main function and pipeline setup |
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
│       └── static_image_mobilefacenet_view/
│           ├── app.cmake
│           ├── static_image_mobilefacenet_view.c
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── static_image_mobilefacenet_view/
                        ├── mpp_config.h       # HAL + application configuration
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The model data headers are generated from the `.tflite` files under `middleware/eiq/mpp/models/mobilefacenet/` and selected via the `APP_TFLITE_MOBILEFACENET_DATA` / `APP_TFLITE_MOBILEFACENET_INFO` defines in the per-board `mpp_config.h`. The persons database is provided through the `APP_DATABASE_NAME` / `APP_DATABASE_INFOS` headers.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Source and Displays

This example has no camera; the source is a static image compiled into the firmware (selected by `APP_STATIC_IMAGE_NAME`).

| Board | Source | Display |
|-------|--------|---------|
| MIMXRT700-EVK | Static image (`APP_STATIC_IMAGE_NAME`, 96x96 BGRA) | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |
| FRDM-IMXRT700 | Static image (`APP_STATIC_IMAGE_NAME`, 96x96 BGRA) | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |

To use a different static image, change the `APP_STATIC_IMAGE_NAME` define in the per-board `mpp_config.h` to another image header from the `images/` folder.

---

## Configuration Defines

These defines are set in the per-board `mpp_config.h`.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_*` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
| `HAL_ENABLE_GFX_DEV_GPU` / `_Pxp` / `_Cpu` | Selects the graphics backend (GPU/VGLite, PXP, CPU). |
| `HAL_ENABLE_INFERENCE_TFLITE` | 1 to enable the TensorFlow Lite Micro inference engine. |
| `HAL_TFLM_TENSOR_ARENA_SIZE_KB` | Size (KB) of the TFLite Micro tensor arena. |
| `HAL_TFLITE_BUFFER_ALIGN` | TFLite input/output buffer alignment (64 B when using the GPU backend). |
| `HAL_TENSOR_ARENA_NCACHE` | Places the tensor arena in non-cacheable memory (improves NPU operators). |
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
| `APP_STATIC_IMAGE_NAME` | Static image header used as the pipeline source. |
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) model variant. |
| (no NEUTRON define) | Uses the plain CPU `.tflite` model variant. |
| `APP_TFLITE_MOBILEFACENET_DATA` / `APP_TFLITE_MOBILEFACENET_INFO` | Headers holding the MobileFaceNet model byte array and metadata. |
| `APP_DATABASE_NAME` / `APP_DATABASE_INFOS` | Headers holding the persons embeddings database. |
| `APP_DISPLAY_*` | Display device name, resolution, and pixel format. |
| `APP_GFX_BACKEND_NAME` | Graphics backend name. |
| `APP_DISPLAY_LANDSCAPE_ROTATE` | Display rotation needed when the panel is portrait. |
| `APP_RC_CYCLE_INC` / `APP_RC_CYCLE_MIN` | Pipeline run-to-completion cycle timing. |

---

## Use-case Description

### High-level description
```
                                                                   +--------------------------------------------------------+
                                                                   |                                                        |
                                                                   |                                                        |
                                                                  \ /                                                       |
                  +-------------+      +-------------+      +-------------+      +-------------+      +-------------+       |
                  |    static   |      |             |      |             |      |             |      |             |       |
Pipeline 0        |     image   | -->  |  2D convert | -->  |   labeled   | -->  |  2D convert | -->  |    Display  |       |
                  |             |  |   |(color+scale)|      |  rectangle  |      | (rotation)  |      |             |       |
                  +-------------+  |   +-------------+      +-------------+      +-------------+      +-------------+       |
                                   |                                                                                        |
                                   |     +-------------+      +--------------+      +-------------+                         |
                                   |     |             |      |              |      |             |                         |
Pipeline 1                         +---> |  2D convert | -->  | ML Inference | -->  |  NULL sink  |                         |
                                         |             |      |              |      |             |                         |
                                         +-------------+      +--------------+      +-------------+                         |
                                                                       |                                                    |
                                                                       |                                                    |
    +-----------------+                                                |                                                    |
    |  Main app:      |                                                |                                                    |
    | ML output       |   <----- ML Inference output callback ---------+                                                    |
    | post processing |                                                                                                     |
    |                 |   ------   labeled rectangle update   ---------------------------------------------------------------+
    +-----------------+
```

### Detailed description

Application creates two pipelines:

- One pipeline that runs the static image preview.
- Another pipeline that runs the ML inference on the static image.
- Pipeline 1 is split from pipeline 0.
- Pipeline 0 executes the processing of each element sequentially and CANNOT be preempted by another pipeline.
- Pipeline 1 executes the processing of each element sequentially but CAN be preempted.

### Pipeline elements description

* Static image 96x96 BGRA format.
* Display element is configured for a specific pixel format and resolution (board dependent).
* First 2D convert element on pipeline 0 is configured to perform:
  - color space conversion from BGRA to the display pixel format
  - scaling to the display resolution
* Second 2D convert element on pipeline 0 performs the rotation depending on the display orientation (rotation is performed after the labeled rectangle to get labels in the right orientation).
* 2D convert element on pipeline 1 is configured to perform:
  - color space conversion from BGRA to RGB888
  - cropping to maintain image aspect ratio
  - scaling to 96x96 as mandated by the face recognition model
* The labeled rectangle element draws a detection zone from which the static image is sent to the ML inference element. It also displays the recognized person name (or "Person not recognized").
* The ML inference element runs an inference on the image pre-processed by the 2D convert element.
* The NULL sink element closes pipeline 1 (in MPP concept, only sink elements can close a pipeline).
* At every inference, the ML inference element invokes a callback containing the inference outputs. These outputs are post-processed by the callback client component (in this case, the main task of the application), which computes the face embedding similarity against the persons database.

---

## Running the Demo

EXPECTED OUTPUTS:
- A detection-zone rectangle should be displayed on the screen where the input face should be centered.
- Logs below should be displayed on the debug console.

Logs for static_image_mobilefacenet_view example using a TensorFlow Lite Micro model should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_3.6.0]
[00:00:00.125] [LOG] Inference Engine: TensorFlow-Lite Micro
[00:00:01.000] [LOG] Element stats --------------------------
[00:00:01.000] [LOG] mobilefacenet : exec_time 828 (ms)
[00:00:01.000] [LOG] inference time 825 (ms)
[00:00:01.000] [LOG] Recognized face: thispersondoesnotexist_4 with similarity percentage: 79%
```

---

## Important Notes

TensorFlow Lite Micro is an optional engine for the ML Inference component of MPP. This project embeds NXP's custom TensorFlow Lite Micro code by default. TensorFlow Lite allows short-listing the "Operations" used by a specific model in order to reduce the binary image footprint. This is done by implementing the function:

```cpp
tflite::MicroOpResolver &MODEL_GetOpsResolver()
```

This example implements its own function `MODEL_GetOpsResolver` dedicated to MobileFaceNet. Users may provide their own implementation of `MODEL_GetOpsResolver` when using a different model.

---

## Replace the model file

If you need to replace the model with your own, you convert your `.tflite` model to a C header array and update the `APP_TFLITE_MOBILEFACENET_DATA` / `APP_TFLITE_MOBILEFACENET_INFO` defines in the per-board `mpp_config.h` to point to it.

For NPU boards, MPP uses the eIQ **Neutron compiler** (`neutron-compiler`) to convert a `.tflite` model into an NPU-optimized model and its corresponding `.h` header. MPP wraps this flow in the helper script `tools/convert_models.py`.

### Step 1: Set the compiler environment variables

```bash
# Neutron compiler for i.MX RT700 (npu64)
export CONVERTER_RT700_PATH="/path/to/neutron-compiler-rt700"
```

### Step 2: Convert the model

The exact command run by `tools/convert_models.py` for the MobileFaceNet model is:

```bash
# i.MX RT700 (npu64) target
neutron-compiler --input mobilefacenet_96_96.tflite \
                 --output mobilefacenet_96_96_npu64.tflite --target imxrt700
```

Or run the helper script, which converts all MPP models and regenerates their headers:

```bash
python3 tools/convert_models.py
```

The generated header is `mobilefacenet_96_96_npu64_tflite.h`. For a CPU-only build, keep the plain `.tflite` model and generate its header with `xxd -i model.tflite > model.h`.

### Step 3: Point the example to the new model

Update the model defines in the per-board `mpp_config.h` to reference the regenerated header. If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)
