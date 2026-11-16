# static_image_nanodet_persondetect_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create two parallel object detection pipelines using a static image file as the source.
<!-- end:summary -->

The machine learning framework used is TensorFlow Lite Micro. Two models are used in parallel:
- **Nanodet M**: A quantized object detection model that detects multiple objects across 80 classes
- **PersonDetect**: A person detection model specialized for detecting people

### Key Features

- **Use-case**: Parallel object detection (Nanodet M) and person detection (PersonDetect) from a static image
- **Models**: Quantized Nanodet M and PersonDetect
- **Source**: Static image 320x320 BGRA (skigirl_COCO_320_320_bgra)
- **Output**: Object bounding boxes (Nanodet, 80 classes) and person bounding boxes (PersonDetect)
- **Inference Engine**: TensorFlow Lite Micro

### Model Information

- Nanodet model info is included via `APP_TFLITE_NANODET_INFO`.
- PersonDetect model info is included via `APP_TFLITE_PERSONDETECT_INFO`.
- Each model has its own tensor arena size and offset configuration.
- Models use different input sizes and preprocessing parameters.

---

## Project Files

| File | Description |
|------|-------------|
| `static_image_nanodet_persondetect_view.c` | Example main function and pipeline setup |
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
│       └── static_image_nanodet_persondetect_view/
│           ├── app.cmake
│           ├── static_image_nanodet_persondetect_view.c
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── static_image_nanodet_persondetect_view/
                        ├── mpp_config.h       # HAL + application configuration + model selection
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The Nanodet and PersonDetect model data headers are generated from the `.tflite` files under `middleware/eiq/mpp/models/` and selected via the `APP_TFLITE_NANODET_*` / `APP_TFLITE_PERSONDETECT_*` defines in the per-board `mpp_config.h`.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Source and Displays

This example has no camera; the source is a static image compiled into the firmware (selected by `APP_SRC_IMAGE_NAME`).

| Board | Source | Display |
|-------|--------|---------|
| MIMXRT700-EVK | Static image (`APP_SRC_IMAGE_NAME`, 320x320 BGRA, skigirl_COCO_320_320_bgra) | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |
| FRDM-IMXRT700 | Static image (`APP_SRC_IMAGE_NAME`) | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |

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
| `HAL_TFLM_TENSOR_ARENA_SIZE_KB` | Size (KB) of the TFLite Micro tensor arena (sized for both models). |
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
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) model variants. |
| `APP_TFLITE_NANODET_DATA` / `APP_TFLITE_NANODET_INFO` | Headers holding the Nanodet model byte array and metadata. |
| `APP_TFLITE_PERSONDETECT_DATA` / `APP_TFLITE_PERSONDETECT_INFO` | Headers holding the PersonDetect model byte array and metadata. |
| `APP_DISPLAY_*` | Display device name, resolution, and pixel format. |
| `APP_DISPLAY_LANDSCAPE_ROTATE` | Display rotation (e.g. `ROTATE_90`) needed when the panel is portrait. |
| `APP_GFX_BACKEND_NAME` | Name of the graphics backend used by the application. |

---

## Use-case Description


### High-level description
```
                                                                   +---------------------------------------------------------+
                                                                   |                                                         |
                                                                   |                                                         |
                                                                  \ /                                                        |
                  +-------------+      +-------------+      +-------------+      +-------------+       +-------------+       |
                  |    static   |      |             |      |             |      |             |       |             |       |
Pipeline 0        |     image   | -->  |  2D convert | -->  |   labeled   | -->  | 2D convert  |  -->  |    Display  |       |
                  |  320x320    |  |   |(color+scale)|      |  rectangle  |      | (rotation)  |       |             |       |
                  |    BGRA     |  |   +-------------+      +-------------+      +-------------+       +-------------+       |
                  +-------------+  |                                                                                         |
                                   |                                                                                         |
                                   |     +-------------+      +--------------+      +-------------+                          |
                                   |     |             |      |              |      |             |                          |
Pipeline 1                         +---> |  2D convert | -->  | ML Inference | -->  |  NULL sink  |                          |
(Nanodet)                          |     |(crop+scale+ |      |   Nanodet    |      |             |                          |
                                   |     | color conv) |      |              |      +-------------+                          |
                                   |     +-------------+      +--------------+                                               |
                                   |                                   |                                                     |
                                   |                                   |                                                     |
                                   |     +-------------+      +--------------+      +-------------+                          |
                                   |     |             |      |              |      |             |                          |
Pipeline 2                         +---> |  2D convert | -->  | ML Inference | -->  |  NULL sink  |                          |
(PersonDetect)                           |(crop+scale+ |      | PersonDetect |      |             |                          |
                                         | color conv) |      |              |      +-------------+                          |
                                         +-------------+      +--------------+                                               |
                                                                       |                                                     |
                                                                       |                                                     |
    +-----------------+                                                |                                                     |
    |  Main app:      |                                                |                                                     |
    | ML output       |   <----- ML Inference output callbacks --------+                                                     |
    | post processing |                                                                                                      |
    |                 |   ------ Adding detected labeled rectangles ---------------------------------------------------------+
    +-----------------+
```

### Detailed description

Application creates three pipelines:

- Pipeline 0: Runs the static image preview and display.
- Pipeline 1: Runs the Nanodet ML inference on the static image.
- Pipeline 2: Runs the PersonDetect ML inference on the static image.
- Pipelines 1 and 2 are split from pipeline 0.
- Pipeline 0 and 2 execute the processing of each element sequentially and CANNOT be preempted by another pipeline.
- Pipeline 1 executes the processing of each element sequentially but CAN be preempted.

### Pipeline elements description

**Source:**
* Static image 320x320 BGRA format (skigirl_COCO_320_320_bgra).

**Pipeline 0 (Display branch):**
* Display element is configured for a specific pixel format and resolution (board dependent).
* 2D convert element is configured to perform:
  - color space conversion from BGRA to the display pixel format
  - scaling from 320x320 to the display resolution
* Labeled rectangle element draws:
  - a detection zone rectangle showing the crop window sent to ML inference
  - bounding boxes and labels for objects detected by Nanodet (in blue)
  - bounding boxes and labels for persons detected by PersonDetect (in red)
* Optional 2D convert element for rotation (if display orientation requires it).

**Pipeline 1 (Nanodet branch):**
* 2D convert element is configured to perform:
  - cropping to maintain image aspect ratio within the detection zone
  - scaling to the Nanodet model input size
  - color space conversion from BGRA to RGB888
* ML inference element runs Nanodet model inference.
* NULL sink element closes the pipeline.

**Pipeline 2 (PersonDetect branch):**
* 2D convert element is configured to perform:
  - cropping to maintain image aspect ratio within the detection zone
  - scaling to the PersonDetect model input size
  - color space conversion from BGRA to RGB888
* ML inference element runs PersonDetect model inference.
* NULL sink element closes the pipeline.

**Inference callbacks:**
* At every inference, each ML inference element invokes a callback containing the inference outputs.
* The callback (mpp_event_listener) processes outputs from both models:
  - Nanodet outputs are post-processed using `NANODET_ProcessOutput` to determine detected objects and bounding boxes
  - PersonDetect outputs are post-processed using `Persondetect_Output_postprocessing`
* Non-Maximum Suppression (NMS) is performed to pick the best box for each detected object.
* Detected boxes are converted to labeled rectangles and updated on the display.
* The main task periodically prints detection statistics to the console.

---

## Running the Demo

EXPECTED OUTPUTS:
- A detection zone rectangle (green) displayed on the screen showing the inference region.
- For each object detected by Nanodet, a labeled rectangle (blue) with the object class name.
- For each person detected by PersonDetect, a labeled rectangle (red) with the "person" label.
- Logs below should be displayed on the debug console every second.

Logs for static_image_nanodet_persondetect_view example should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_4.1.b346f234-dirty]
[00:00:00.125] [LOG] Inference Engine: TensorFlow-Lite Micro
[00:00:01.000] [LOG] ===========================================================
[00:00:01.000] [LOG] nanodet : inference time 60 ms (frame num 5)
[00:00:01.000] [LOG] nanodet : box 0 label person score 77(%)
[00:00:01.000] [LOG] presondet : inference time 6 ms (frame_num 5)
[00:00:01.000] [LOG] persondet : box 0 label person score 84(%)
[00:00:01.000] [LOG] ===========================================================
[00:00:02.000] [LOG] ===========================================================
[00:00:02.000] [LOG] nanodet : inference time 60 ms (frame num 9)
[00:00:02.000] [LOG] nanodet : box 0 label person score 77(%)
[00:00:02.000] [LOG] presondet : inference time 6 ms (frame_num 9)
[00:00:02.000] [LOG] persondet : box 0 label person score 84(%)
[00:00:02.000] [LOG] ===========================================================
```

---

## Important Notes

**TensorFlow Lite Micro:**
TensorFlow Lite Micro is an optional engine for the ML Inference component of MPP. This project embeds NXP's custom TensorFlow Lite Micro code by default. TensorFlow Lite allows short-listing the "Operations" used by a specific model in order to reduce the binary image footprint. This is done by implementing the function:

```cpp
tflite::MicroOpResolver &MODEL_GetOpsResolver()
```

This example implements its own function `MODEL_GetOpsResolver` dedicated to both the Nanodet and PersonDetect models. Users may provide their own implementation of `MODEL_GetOpsResolver` when using different models.

**Performance:**
Both models run on separate pipelines. The Nanodet model runs on a preemptable pipeline (MPP_EXEC_PREEMPT), while the PersonDetect model runs on a non-preemptable pipeline (MPP_EXEC_RC). They are executed sequentially, not in parallel, but the persondetect might be interrupted by nanodet.

---

## Replace the model file

Either model can be replaced by converting your `.tflite` model to a C header array and updating the corresponding `APP_TFLITE_NANODET_*` / `APP_TFLITE_PERSONDETECT_*` defines in the per-board `mpp_config.h`.

For NPU boards, MPP uses the eIQ **Neutron compiler** (`neutron-compiler`) to convert a `.tflite` model into an NPU-optimized model and its corresponding `.h` header. MPP wraps this flow in the helper script `tools/convert_models.py`.

### Step 1: Set the compiler environment variables

```bash
# Neutron compiler for i.MX RT700 (npu64)
export CONVERTER_RT700_PATH="/path/to/neutron-compiler-rt700"
```

### Step 2: Convert the models

The exact commands run by `tools/convert_models.py` for this example's models are (i.MX RT700 / npu64):

```bash
neutron-compiler --input nanodet_m_0.5x_nhwc_nopermute.tflite \
                 --output nanodet_m_0.5x_nhwc_nopermute_npu64.tflite --target imxrt700
neutron-compiler --input persondetect_160_128.tflite \
                 --output persondetect_160_128_npu64.tflite --target imxrt700
```

Or run the helper script, which converts all MPP models and regenerates their headers:

```bash
python3 tools/convert_models.py
```

The generated headers are `nanodet_m_0.5x_nhwc_nopermute_npu64_tflite.h` and `persondetect_160_128_npu64_tflite.h`. For a CPU-only build, keep the plain `.tflite` model and generate its header with `xxd -i model.tflite > model.h`.

### Step 3: Point the example to the new models

Update the matching `APP_TFLITE_NANODET_*` / `APP_TFLITE_PERSONDETECT_*` defines in the per-board `mpp_config.h` to reference the regenerated headers. If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
