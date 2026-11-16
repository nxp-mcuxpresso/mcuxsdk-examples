# camera_gaze_estimation_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create an iris landmark detection and gaze estimation use-case using a camera as the source.
<!-- end:summary -->

The machine learning framework used is TensorFlow Lite Micro. The application uses a single model:

1. **Iris Landmark model** - Decodes 5 iris cardinal points (center, left, top, right, bottom) and 4 eye-contour cardinal points (inner corner, outer corner, top, bottom) from an eye region located inside a fixed detection zone. From these points the application derives the iris center / approximate radius and a normalized gaze direction vector (used to draw the gaze arrow).

By default this example uses the on-board OmniVision OV7670 camera (connected via the FlexIO parallel interface) as the video source. Define `USE_USB_CAMERA` at build time to use a USB UVC camera instead, or `USE_STATIC_VIDEO` to feed a video file from the SD card.

In addition to the on-screen bounding box, iris center landmark, eye cardinal landmarks and gaze arrow, the live pupil/iris coordinates, gaze label (e.g. "Up left", "Center") and inference timing are displayed on an on-screen text panel next to the camera view, as well as printed on the UART console.

### Key Features

- **Use-case**: Iris landmark detection and gaze estimation from camera
- **Models**: Iris Landmark model (single model)
- **Inference Engine**: TensorFlow Lite Micro (NPU/Neutron or CPU model variants)
- **Highlight**: Gaze direction vector derived from decoded iris and eye landmarks, drawn as an on-screen arrow

### Model Details

#### Iris Landmark Model
- **Input**: 64x64 RGB image (cropped eye region)
- **Outputs**:
  - output[0]: 71 eye-contour landmarks (x, y, z); 4 cardinal points decoded by this example (inner corner, outer corner, top, bottom)
  - output[1]: 5 iris landmarks (x, y, z): center, left, top, right, bottom
- **Purpose**: Locate the iris cardinal points and selected eye-contour points inside the eye region. These are used to:
  - derive the iris center and approximate radius (MediaPipe circle approximation: radius = (horizontal_diameter + vertical_diameter) / 4)
  - compute a normalized gaze direction vector from the iris (pupil) position relative to the eye corners/eyelids

---

## Project Files

| File | Description |
|------|-------------|
| `camera_gaze_estimation_view.c` | Example main function and pipeline setup |
| `app.cmake` | Application-specific CMake settings (model source list) |
| `CMakeLists.txt` | CMake build configuration |
| `example.yml` | Example metadata descriptor |
| `readme.md` | This documentation file |

### Project Structure in MCU SDK

Only primary files are listed here:

```bash
Path_to_MCUSDK/mcuxsdk/examples/
├── eiq_examples/
│   └── mpp/
│       └── camera_gaze_estimation_view/
│           ├── app.cmake
│           ├── camera_gaze_estimation_view.c
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_gaze_estimation_view/
                        ├── mpp_config.h       # HAL + application configuration + model selection
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The Iris Landmark model data header is generated from the `.tflite` file under `middleware/eiq/mpp/models/iris_landmark/` and selected via the `APP_TFLITE_IRIS_LANDMARK_*` defines in the per-board `mpp_config.h`.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Cameras and Displays

The camera, display, and image source are selected in the per-board `mpp_config.h`.

| Board | Source (default) | Source (optional) | Display |
|-------|------------------|-------------------|---------|
| MIMXRT700-EVK | OV7670 via FlexIO (`HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670`) | USB UVC (`USE_USB_CAMERA`) or static video from SD card (`USE_STATIC_VIDEO`) | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`) |

**Switching the source**: by default the on-board FlexIO OV7670 camera is used. Define `USE_USB_CAMERA` at build time to use the USB UVC camera (MJPEG), or `USE_STATIC_VIDEO` to feed an MJPEG video file from the SD card instead of a live camera. These defines switch the enabled camera HAL device and the JPEG decoder accordingly.

---

## Configuration Defines

These defines are set in the per-board `mpp_config.h`.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_CAMERA` | Enables the camera HAL. |
| `HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670` | Enables the FlexIO OV7670 camera device (1 = on). |
| `HAL_ENABLE_CAMERA_DEV_USB` | Enables the USB UVC camera device (1 = on). |
| `HAL_ENABLE_STORAGE` / `HAL_ENABLE_FILE_SOURCE` | Enables the storage and file-source HAL (used by `USE_STATIC_VIDEO`). |
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
| `HAL_ENABLE_JPEG_HW` / `HAL_ENABLE_JPEG_CPU` | Selects the hardware or software JPEG decoder (USB/MJPEG or static video). |
| `HAL_ENABLE_GFX_DEV_GPU` / `_Pxp` / `_Cpu` | Selects the graphics backend (GPU/VGLite, PXP, CPU). |
| `HAL_ENABLE_INFERENCE_TFLITE` | 1 to enable the TensorFlow Lite Micro inference engine. |
| `HAL_TFLM_TENSOR_ARENA_SIZE_KB` | Size (KB) of the TFLite Micro tensor arena (790 KB NPU / 890 KB CPU). |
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
| `USE_USB_CAMERA` | Build-time switch to use the USB UVC camera. |
| `USE_STATIC_VIDEO` | Build-time switch to feed an MJPEG video file from the SD card instead of a live camera. |
| `MATCH_FORMAT` | USB camera stream format: `MATCH_FORMAT_ANY` (0), `MATCH_FORMAT_MJPEG` (1), `MATCH_FORMAT_UNCOMPRESSED` (2). |
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) Iris Landmark model variant; otherwise the CPU variant is used. |
| `APP_TFLITE_IRIS_LANDMARK_DATA` / `_INFO` | Headers for the Iris Landmark model data and metadata. |
| `APP_CAMERA_*` / `APP_VIDEO_*` / `APP_DISPLAY_*` | Camera/video source and display device name, resolution, and pixel format. |
| `SCALED_VIEW` | Scales the camera view to fit the display while keeping aspect ratio. |
| `APP_DISPLAY_LANDSCAPE_ROTATE_NUM` / `APP_SRC_DISPLAY_FLIP` | Display rotation (degrees) and image flip for the panel orientation. |
| `APP_GFX_BACKEND_NAME` / `APP_DECODE_BACKEND_NAME` | Graphics backend and JPEG-decode backend names. |
| `APP_RC_CYCLE_INC` / `APP_RC_CYCLE_MIN` | Pipeline run-to-completion cycle timing. |
| `APP_MAX_BOXES` | Maximum number of detection boxes stored in RAM. |
| `APP_FONT_HEADER` | Font header used by the on-screen text/labels. |

---

## Use-case Description

### High-level description
```
                +-------------+     +-----------+     +-------------+
                |             |     |   JPEG    |     |             |
Pipeline 0      |    camera   | --> |  decoder  | --> |  2D convert |----+
                |             |     | (optional)|     | (crop+scale |    |
                +-------------+     +-----------+     |  to model)  |    |
                                                      +-------------+    |
                                                                         |
                                                                         v
                                                      +--------------+   +---> +-------------+
                                                      | Iris Landmark|         |             |
Pipeline 1 (background,                               |    Model     |-------> |  NULL sink  |
preemptable)                                          |  (TFLite BG) |         |             |
                                                      +--------------+         +-------------+
                                                             |
                                                             | ML Inference output callback
                                                             v
                                                   +-----------------+
                                                   |  Main app:      |
                                                   | iris/eye landmark|
                                                   | post processing +
                                                   | gaze vector calc|
                                                   +-----------------+
                                                             |
                                                             | Update labeled rectangles,
                                                             | landmarks and gaze arrow
                                                             v
                +-------------+     +-------------+     +------------------+     +-------------+
Pipeline 0      |  2D convert |--> |   labeled   | --> |    2D convert    | --> |    Display  |
(continued)     |(color+flip) |     |  rectangle  |     | (rotation+scale) |     |             |
                +-------------+     +-------------+     +------------------+     +-------------+
```

### Detailed description

Application creates two pipelines:

- **Pipeline 0**: Camera preview pipeline that displays the camera feed with the detection zone, the iris center landmark, the eye cardinal landmarks, and the gaze arrow overlaid. This pipeline executes its elements sequentially and CANNOT be preempted by another pipeline.
- **Pipeline 1**: Split from pipeline 0, performs the crop/scale to the model input size and runs the Iris Landmark inference in a background task. This branch CAN be preempted (ML inference element running in a background task), because inference may take longer than the camera capture period.

### Pipeline elements description

* **Camera element** is configured for a specific pixel format and resolution (board dependent).
* **Display element** is configured for a specific pixel format and resolution (board dependent).
* **JPEG decoder element** decodes the camera input stream from JPEG format to raw image data (YUV format). This element is present in the pipeline only when the camera output is in JPEG format (e.g. USB camera or static video).
* **2D convert element on pipeline 1** (Iris Landmark model input) is configured to perform:
  - color space conversion from camera pixel format to RGB888
  - cropping to maintain image aspect ratio (detection zone centered on the camera frame)
  - scaling to match the model input dimensions (64x64 for the Iris Landmark model)
  - image flip if required by the display orientation
* **First 2D convert element on pipeline 0** (display branch) is configured to perform:
  - color space conversion from camera pixel format to the display pixel format
  - image flip if required by the display orientation
* **Second 2D convert element on pipeline 0** is configured to perform:
  - rotation depending on the display orientation compared to camera orientation
  - scaling to match the display resolution
* **The labeled rectangle element** draws:
  - A green detection zone window showing the eye region monitored for iris detection
  - A red iris center landmark point (built from the decoded iris center)
  - Green eye cardinal landmark points (inner corner, outer corner, top, bottom)
  - A gaze direction arrow (shaft + arrowhead) pointing from the pupil center towards the estimated gaze direction
* **The Iris Landmark inference element** runs inference on the pre-processed eye region image and outputs:
  - 5 iris cardinal landmarks (center, left, top, right, bottom)
  - 71 eye-contour landmarks, of which 4 cardinal points (inner corner, outer corner, top, bottom) are decoded by this example

  all in 64x64 tensor-space pixels.
* **The NULL sink element** closes pipeline 1 (in MPP concept, only sink elements can close a pipeline).
* At every inference, the ML inference element invokes a callback containing the inference output. This output is post-processed by the callback client component (in this case, the main task of the application), which decodes the iris and eye landmarks, computes the iris center/radius and the gaze direction vector, and updates the labeled rectangle element with the live landmarks and gaze arrow.

### Visualization
- **Detection Zone**: Green rectangle, sized to the model aspect ratio and centered on the camera view
- **Iris Center Landmark**: Red point at the decoded iris center
- **Eye Cardinal Landmarks**: Green points at the inner/outer corners and top/bottom eyelids
- **Gaze Arrow**: Shaft + arrowhead drawn from the pupil center towards the estimated gaze direction

---

## Running the Demo

EXPECTED OUTPUTS:
- A green detection zone rectangle displayed on the screen
- A red iris center landmark point and green eye cardinal landmarks when an iris/eye is detected
- A gaze direction arrow pointing from the pupil center towards the estimated gaze direction
- Iris/eye landmark coordinates, gaze direction and inference timing information displayed on the console
- Logs below should be displayed on the debug console

Logs for camera_gaze_estimation_view example using a TensorFlow Lite Micro model should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_3.6.0]
[00:00:00.125] [LOG] Inference Engine: TensorFlow-Lite Micro
[00:00:00.127] [LOG] Video Source: Camera (EzhV_Ov7670), 320x240
[00:00:01.200] [LOG] iris landmark inference time 8 (ms)
[00:00:01.200] [LOG] iris landmark : center x=32, y=30, radius=6 px
[00:00:01.200] [LOG]        iris landmark 0: x=32, y=30
[00:00:01.200] [LOG]        iris landmark 1: x=26, y=30
[00:00:01.200] [LOG]        iris landmark 2: x=32, y=24
[00:00:01.200] [LOG]        iris landmark 3: x=38, y=30
[00:00:01.200] [LOG]        iris landmark 4: x=32, y=36
[00:00:01.200] [LOG] ---------------------------------------
[00:00:01.200] [LOG]        eye landmark 0: x=20, y=30
[00:00:01.200] [LOG]        eye landmark 1: x=44, y=30
[00:00:01.200] [LOG]        eye landmark 2: x=32, y=20
[00:00:01.200] [LOG]        eye landmark 3: x=32, y=40
[00:00:01.200] [LOG] ---------------------------------------
[00:00:01.200] [LOG] gaze vector: direction_x=0.12, direction_y=-0.08, magnitude=0.14
```

---

## Important Notes

TensorFlow Lite Micro is an optional engine for the ML Inference component of MPP. This project embeds NXP's custom TensorFlow Lite Micro code by default. TensorFlow Lite allows short-listing the "Operations" used by a specific model in order to reduce the binary image footprint. This is done by implementing the function:

```cpp
tflite::MicroOpResolver &MODEL_GetOpsResolver()
```

This example implements its own function `MODEL_GetOpsResolver` dedicated to the Iris Landmark model. Users may provide their own implementation of `MODEL_GetOpsResolver` when using a different model.

---

## Replace the model file

The Iris Landmark model can be replaced by converting your `.tflite` model to a C header array and updating the corresponding `APP_TFLITE_IRIS_LANDMARK_DATA` / `APP_TFLITE_IRIS_LANDMARK_INFO` defines in the per-board `mpp_config.h`.

For NPU boards, MPP uses the eIQ **Neutron compiler** (`neutron-compiler`) to convert a `.tflite` model into an NPU-optimized model and its corresponding `.h` header. MPP wraps this flow in the helper script `tools/convert_models.py`.

### Step 1: Set the compiler environment variables

```bash
# Neutron compiler for i.MX RT700 (npu64)
export CONVERTER_RT700_PATH="/path/to/neutron-compiler-rt700"
```

### Step 2: Convert the model

The exact command run by `tools/convert_models.py` for this example's model is (i.MX RT700 / npu64):

```bash
neutron-compiler --input iris_landmark.tflite \
                 --output iris_landmark_npu64.tflite --target imxrt700
```

Or run the helper script, which converts all MPP models and regenerates their headers:

```bash
python3 tools/convert_models.py
```

When `APP_USE_NEUTRON64_MODEL` is defined the `_npu64` header is used; otherwise the plain CPU header is selected.

### Step 3: Point the example to the new model

Update the matching `APP_TFLITE_IRIS_LANDMARK_DATA` / `APP_TFLITE_IRIS_LANDMARK_INFO` defines in the per-board `mpp_config.h` to reference the regenerated header. If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
