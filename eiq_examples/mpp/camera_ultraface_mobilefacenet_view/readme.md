# camera_ultraface_mobilefacenet_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create a combined face detection and face recognition use-case using a camera as the source.
<!-- end:summary -->

The machine learning framework used is TensorFlow Lite Micro. A quantized Ultraface slim model first detects faces in the camera image; each detected face is then passed to a quantized MobileFaceNet model that produces a face embedding, which is matched against a persons database to identify the face. An interactive shell is provided to manage the persons database.

### Key Features

- **Use-case**: Face detection followed by face recognition from camera
- **Models**: Quantized Ultraface slim / ultraslim (detection) + quantized MobileFaceNet (recognition)
- **Model Input**: 128x128 RGB888 (Ultraface), 96x96 RGB888 (MobileFaceNet)
- **Output**: Face bounding boxes, each matched against a persons database
- **Inference Engine**: TensorFlow Lite Micro (CPU, or NPU via Neutron on supported boards)
- **Shell**: Interactive serial shell to enroll and manage faces in the database

### Model Origin

- **Base model files**: `models/ultraface_slim_quant_int8/ultraface_slim_ultraslim.tflite`, `models/mobilefacenet/mobilefacenet_96_96.tflite`

---

## Project Files

| File | Description |
|------|-------------|
| `camera_ultraface_mobilefacenet_view.c` | Example main function and pipeline setup |
| `event_listener.c` | MPP event callback and inference post-processing |
| `app_constants.h` | Application constant definitions |
| `app_types.h` | Application type definitions |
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
│       └── camera_ultraface_mobilefacenet_view/
│           ├── app.cmake
│           ├── camera_ultraface_mobilefacenet_view.c
│           ├── event_listener.c
│           ├── app_constants.h
│           ├── app_types.h
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_ultraface_mobilefacenet_view/
                        ├── mpp_config.h       # HAL + application configuration
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The model data headers are generated from the `.tflite` files under `middleware/eiq/mpp/models/` and selected via the `APP_TFLITE_ULTRAFACE_DATA` / `APP_TFLITE_ULTRAFACE_INFO` and `APP_TFLITE_MOBILEFACENET_DATA` / `APP_TFLITE_MOBILEFACENET_INFO` defines in the per-board `mpp_config.h`. The persons database is provided through the `APP_DATABASE_NAME` / `APP_DATABASE_INFOS` headers.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Cameras and Displays

The camera and display devices are selected in the per-board `mpp_config.h`.

| Board | Camera | Display |
|-------|--------|---------|
| MIMXRT700-EVK | OV7670 via FlexIO (`HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670`) | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |
| FRDM-IMXRT700 | OV7670 via FlexIO (`HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670`) | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |
| EVKB-MIMXRT1170 | MIPI OV5640 (`HAL_ENABLE_CAMERA_DEV_MipiOv5640`) | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |

---

## Configuration Defines

These defines are set in the per-board `mpp_config.h`.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_CAMERA` | Enables the camera HAL. |
| `HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670` | Enables the FlexIO OV7670 camera device (1 = on). |
| `HAL_ENABLE_CAMERA_DEV_MipiOv5640` | Enables the MIPI OV5640 camera device (1 = on). |
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_*` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
| `HAL_ENABLE_GFX_DEV_GPU` / `_Pxp` / `_Cpu` | Selects the graphics backend (GPU/VGLite, PXP, CPU). |
| `HAL_ENABLE_INFERENCE_TFLITE` | 1 to enable the TensorFlow Lite Micro inference engine. |
| `HAL_TFLM_TENSOR_ARENA_SIZE_KB` | Size (KB) of the TFLite Micro tensor arena (sized for the larger of the two models). |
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
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) model variants. |
| (no NEUTRON define) | Uses the plain CPU `.tflite` model variants. |
| `APP_ULTRAFACE_ULTRASLIM` | Selects the Ultraface ultraslim model variant. |
| `APP_TFLITE_ULTRAFACE_DATA` / `APP_TFLITE_ULTRAFACE_INFO` | Headers holding the Ultraface model byte array and metadata. |
| `APP_TFLITE_MOBILEFACENET_DATA` / `APP_TFLITE_MOBILEFACENET_INFO` | Headers holding the MobileFaceNet model byte array and metadata. |
| `APP_DATABASE_NAME` / `APP_DATABASE_INFOS` | Headers holding the persons embeddings database. |
| `APP_DYNAMIC_RECO_ZONE` | Enables a dynamic recognition box that follows the detected face. |
| `APP_SKIP_CONVERT_FOR_DISPLAY` | Skips the display color-convert step when the camera format matches the display. |
| `APP_CAMERA_*` / `APP_DISPLAY_*` | Camera and display device name, resolution, and pixel format. |
| `APP_GFX_BACKEND_NAME` / `APP_GFX_BACKEND_INFER_NAME` | Graphics backend names for the preview and inference paths. |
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
                  |             |      |             |      |             |      |             |      |             |       |
Pipeline 0        |    camera   | -->  |  2D convert | -->  |   labeled   | -->  |  2D convert | -->  |    Display  |       |
                  |             |  |   |(color+flip) |      |  rectangle  |      | (rotation)  |      |             |       |
                  +-------------+  |   +-------------+      +-------------+      +-------------+      +-------------+       |
                                   |                                                                                        |
                                   |     +-------------+      +--------------+      +-------------+                         |
                                   |     |             |      |  ML Inference|      |             |                         |
Pipeline 1                         +---> |  2D convert | -->  | (ultraface + | -->  |  NULL sink  |                         |
                                         |             |      | mobilefacenet)      |             |                         |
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

- One pipeline that runs the camera preview.
- Another pipeline that runs the ML inference on the image coming from the camera.
- Pipeline 1 is split from pipeline 0.
- Pipeline 0 executes the processing of each element sequentially and CANNOT be preempted by another pipeline.
- Pipeline 1 executes the processing of each element sequentially but CAN be preempted.

The inference path runs two models in sequence: the Ultraface model detects faces and, for each detected face, the MobileFaceNet model computes an embedding that the application matches against the persons database. An interactive serial shell lets the user enroll new faces and manage the database at runtime.

### Pipeline elements description

* Camera element is configured for a specific pixel format and resolution (board dependent).
* Display element is configured for a specific pixel format and resolution (board dependent).
* First 2D convert element on pipeline 0 is configured to perform color space conversion from the camera pixel format to the display pixel format and an image flip if required by the display orientation.
* Second 2D convert element on pipeline 0 performs the rotation depending on the display orientation (rotation is performed after the labeled rectangle to get labels in the right orientation).
* 2D convert element on pipeline 1 is configured to perform color conversion to RGB888, cropping to maintain aspect ratio, and scaling to the model input size.
* The labeled rectangle element draws the detected face boxes and the recognized person names.
* The ML inference element runs the face detection and face recognition inferences.
* The NULL sink element closes pipeline 1 (in MPP concept, only sink elements can close a pipeline).
* At every inference, the ML inference element invokes a callback (in `event_listener.c`) containing the inference outputs, which are post-processed by the application and matched against the persons database.

---

## Running the Demo

EXPECTED OUTPUTS:
- For each detected face, a labeled rectangle and the recognized person name (or "Face not recognized") should be displayed on the screen.
- A shell prompt is available on the debug console to manage the persons database.
- Logs below should be displayed on the debug console.

Logs for camera_ultraface_mobilefacenet_view example using a TensorFlow Lite Micro model should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_3.6.0]
[00:00:00.125] [LOG] Inference Engine: TensorFlow-Lite Micro
[00:00:01.200] [LOG] ultraface : box 0 label face score 99(%)
[00:00:01.200] [LOG] Recognized face: thispersondoesnotexist_2 with similarity percentage: 61%
```

---

## Shell Console Interface

An interactive serial shell is provided to manage the persons database. The following command is
available (description taken from the command's built-in help text; type `help` on the console to
print it):

| Command | Usage | Description |
|---------|-------|-------------|
| `Add` | `Add <name>` | Add the currently detected face to the persons database under `<name>`. |

---

## Important Notes

TensorFlow Lite Micro is an optional engine for the ML Inference component of MPP. This project embeds NXP's custom TensorFlow Lite Micro code by default. TensorFlow Lite allows short-listing the "Operations" used by a specific model in order to reduce the binary image footprint. This is done by implementing the function:

```cpp
tflite::MicroOpResolver &MODEL_GetOpsResolver()
```

This example implements its own function `MODEL_GetOpsResolver` covering the Ultraface and MobileFaceNet models. Users may provide their own implementation of `MODEL_GetOpsResolver` when using a different model.

---

## Replace the model file

If you need to replace a model with your own, you convert your `.tflite` model to a C header array and update the corresponding `APP_TFLITE_ULTRAFACE_DATA` / `APP_TFLITE_ULTRAFACE_INFO` or `APP_TFLITE_MOBILEFACENET_DATA` / `APP_TFLITE_MOBILEFACENET_INFO` defines in the per-board `mpp_config.h` to point to it.

For NPU boards, MPP uses the eIQ **Neutron compiler** (`neutron-compiler`) to convert a `.tflite` model into an NPU-optimized model and its corresponding `.h` header. MPP wraps this flow in the helper script `tools/convert_models.py`.

### Step 1: Set the compiler environment variables

```bash
# Neutron compiler for i.MX RT700 (npu64)
export CONVERTER_RT700_PATH="/path/to/neutron-compiler-rt700"
```

### Step 2: Convert the model

The exact commands run by `tools/convert_models.py` for these models are:

```bash
# i.MX RT700 (npu64) target
neutron-compiler --input ultraface_slim_ultraslim.tflite \
                 --output ultraface_slim_ultraslim_npu64.tflite --target imxrt700
neutron-compiler --input mobilefacenet_96_96.tflite \
                 --output mobilefacenet_96_96_npu64.tflite --target imxrt700
```

Or run the helper script, which converts all MPP models and regenerates their headers:

```bash
python3 tools/convert_models.py
```

The generated headers are `ultraface_slim_ultraslim_npu64_tflite.h` and `mobilefacenet_96_96_npu64_tflite.h`. For a CPU-only build, keep the plain `.tflite` models and generate their headers with `xxd -i model.tflite > model.h`.

### Step 3: Point the example to the new model

Update the model defines in the per-board `mpp_config.h` to reference the regenerated header. If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)
- [EVKB-MIMXRT1170](../../../_boards/evkbmimxrt1170/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
