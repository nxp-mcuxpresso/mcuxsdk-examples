# camera_face_recognition_view

> ## ⚠️ AI Components Disclaimer
>
> The AI components are provided solely for demonstration, evaluation, and benchmarking purposes and are not designed, licensed, or authorized for production use, deployment, or reliance in any operational setting or safety-related environment. Any use beyond NXP's expressly defined intended purpose is undertaken entirely at the Licensee's own risk and responsibility, including all applicable regulatory, compliance, and liability obligations. Nothing herein shall be construed as a representation or warranty that the AI components are production-ready or suitable for use in real-world or regulated environments. The AI components may not be used to train, fine tune, adapt, or create derivative AI models, nor to extract or reuse model artefacts, except as expressly permitted for the stated demonstration purposes.

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create a real-time face detection and recognition use-case on the i.MX RT700. It captures from a single camera, runs a preview-plus-recognition pipeline, and switches between three TensorFlow Lite Micro models (SCRFD face detection, anti-spoofing liveness check, and MobileFaceNet recognition) using split and background branches.
<!-- end:summary -->

The application runs entirely on a single core (cm33_core0). The camera source can be a USB UVC camera (JPEG), the on-board FlexIO OV7670 camera, or a static image, selected at build time through `CAMERA_PROFILE` (`build_mpp.py -M CAMERA_PROFILE=...` or `west build -DCAMERA_PROFILE=...`, or the fallback profile set in `reconfig.cmake` - `OV` by default - when not given, e.g. from VS Code; see "Switching the camera source"). This version of the face recognition solution does not support the kex package; to build the application, use the MCUXpresso SDK from the NXP Bitbucket repository.

### Key Features

- **Use-case**: Real-time face detection and recognition with an optional liveness (anti-spoofing) check
- **Source**: Single USB UVC camera (JPEG), FlexIO OV7670 camera, or static image
- **Models**: SCRFD_KPS (face detection with keypoints), Antispoofing (liveness), MobileFaceNet (recognition)
- **Inference Engine**: TensorFlow Lite Micro (NPU/Neutron or CPU model variants)
- **Pipeline control**: `mpp_split()` and `mpp_background()` create separate preemptable inference branches selected at runtime by a state machine

---

## Project Files

| File | Description |
|------|-------------|
| `camera_face_recognition_view.c` | Example main function and pipeline setup |
| `main.c` | Application entry point |
| `event_listener.c` | ML inference output callback and state machine handling |
| `mpp_app_task_notify.c` / `mpp_app_task_notify.h` | Task notification helpers |
| `app_constants.h` | Application constants |
| `app_msg.h` | Application message definitions |
| `app_types.h` | Application type definitions |
| `CMakeLists.txt` | CMake build configuration |
| `example.yml` | Example metadata descriptor |
| `readme.md` | This documentation file |

### Project Structure in MCU SDK

Only primary files are listed here:

```bash
Path_to_MCUSDK/mcuxsdk/examples/
├── eiq_examples/
│   └── mpp/
│       └── camera_face_recognition_view/
│           ├── camera_face_recognition_view.c
│           ├── main.c
│           ├── event_listener.c
│           ├── mpp_app_task_notify.c / .h
│           ├── app_constants.h / app_msg.h / app_types.h
│           ├── CMakeLists.txt
│           ├── example.yml
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_face_recognition_view/
                        ├── mpp_config.h          # HAL + application + model selection
                        ├── prj.conf
                        └── reconfig.cmake
```

The three model data headers (SCRFD_KPS, Antispoofing, MobileFaceNet) are generated from the `.tflite` files under `middleware/eiq/mpp/models/` and selected via the `APP_TFLITE_*` defines in the per-board `mpp_config.h`.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Cameras and Displays

| Board | Camera | Display |
|-------|--------|---------|
| MIMXRT700-EVK | USB UVC camera (`HAL_ENABLE_CAMERA_DEV_USB`), FlexIO OV7670 (`HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670`), or static image | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`), alternative Fbdev (`HAL_ENABLE_DISPLAY_DEV_Fbdev`) |
| FRDM-IMXRT700 | USB UVC camera, FlexIO OV7670, or static image | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |

### Switching the camera source

On both i.MX RT700 boards (MIMXRT700-EVK and FRDM-IMXRT700) the camera source is selected **only** through the `CAMERA_PROFILE` CMake variable, handled by the per-board `reconfig.cmake` (`boards/<board>/examples/camera_face_recognition_view/reconfig.cmake`). Select it from the command line, without editing any file, either with `build_mpp.py` (`-M CAMERA_PROFILE=<profile>`) or directly with `west build` (`-DCAMERA_PROFILE=<profile>`):

```bash
# build_mpp.py: -M NAME=VALUE is passed to west as -DNAME=VALUE
python3 build_mpp.py -b mimxrt700evk -e camera_face_recognition_view -M CAMERA_PROFILE=USB

# plain west (without build_mpp.py), from the SDK root: pass -DCAMERA_PROFILE=<profile>
west build -b mimxrt700evk ./examples/eiq_examples/mpp/camera_face_recognition_view -p always --config flash_release --toolchain armgcc -Dcore_id=cm33_core0 -DCAMERA_PROFILE=STATIC_IMAGE
```

#### Building from VS Code (MCUXpresso for VS Code extension)

When building from VS Code there is no command line to pass `CAMERA_PROFILE`, so select the profile directly in the per-board `reconfig.cmake` used by the project (`boards/<board>/examples/camera_face_recognition_view/reconfig.cmake` in the SDK repository, or the copy inside the imported project if it was imported as a freestanding project). Change the value of the fallback line:

```cmake
# Profile used when CAMERA_PROFILE is not given (e.g. VS Code builds).
# Change "OV" to "USB" or "STATIC_IMAGE" here to select another camera source.
if ("${CAMERA_PROFILE}" STREQUAL "")
    set(CAMERA_PROFILE "OV")    # <- e.g. "USB"
endif ()
```

Then do a pristine (clean) build of the project so that CMake is reconfigured. Do not edit the profile branches themselves.

When `CAMERA_PROFILE` is not given (or is empty), the value of this fallback line is used (`OV`, the on-board camera, unless changed). Each profile is a branch of a plain `if () / elseif ()` string comparison in `reconfig.cmake`:

```cmake
if ("${CAMERA_PROFILE}" STREQUAL "OV")
    ...
elseif ("${CAMERA_PROFILE}" STREQUAL "USB")
    ...
```

| `CAMERA_PROFILE` | Camera source | Injected define |
|------------------|---------------|-----------------|
| `OV` (default) | FlexIO OV7670 on-board camera | none |
| `USB` | USB UVC camera | `-DUSE_USB_CAMERA` |
| `STATIC_IMAGE` | Static image | `-DUSE_STATIC_IMAGE` |

The profile injects the camera-source define and selects the matching RTOS heap and non-cacheable memory sizes (`RTOS_HEAP_SIZE` / `__ncache_size__`) automatically; no other edits are required. An unknown profile name stops the CMake configuration with an error.

> **Note**: `CAMERA_PROFILE` is a CMake cache variable, so it persists in an existing build directory; pass it again or do a pristine build (`-p always`) to change it.

> **Warning**: switching the camera by any other means (defining `USE_USB_CAMERA` / `USE_STATIC_IMAGE` in `mpp_config.h`, in the sources, from the IDE, or as compiler flags such as `build_mpp.py -f`) is not supported and may not work: the memory settings would not match the camera source and the defines could conflict with the ones injected by `reconfig.cmake`.


---

## Configuration Defines

These defines are set in the per-board `mpp_config.h`.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_CAMERA` | Enables the camera HAL. |
| `HAL_ENABLE_CAMERA_DEV_USB` / `_EzhV_Ov7670` | Selects the USB UVC or FlexIO OV7670 camera device. |
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055` / `_Fbdev` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, crop, rotate). |
| `HAL_ENABLE_JPEG_HW` / `HAL_ENABLE_JPEG_CPU` | Selects the hardware or software JPEG decoder for the camera stream. |
| `HAL_ENABLE_GFX_DEV_GPU` / `_Pxp` / `_Cpu` | Selects the graphics backend (GPU/VGLite, PXP, CPU). |
| `HAL_ENABLE_INFERENCE_TFLITE` | 1 to enable the TensorFlow Lite Micro inference engine. |
| `HAL_TFLM_TENSOR_ARENA_SIZE_KB` | Size (KB) of the TFLite Micro tensor arena (sized for the largest model). |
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
| `USE_USB_CAMERA` / `USE_STATIC_IMAGE` | Selects the camera source (USB UVC, static image, or FlexIO OV7670 by default). Injected automatically by `CAMERA_PROFILE`; do not set manually. |
| `USE_ANTISPOOFING` | 1 to enable the anti-spoofing (liveness) stage; 0 (default) runs detection + recognition only. |
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) model variants (SCRFD 256x256, MobileFaceNet, Antispoofing); otherwise the CPU variants (SCRFD 128x128, ...) are used. |
| `APP_TFLITE_SCRFD_KPS_DATA` / `_INFO` | Headers for the SCRFD_KPS face-detection model data and metadata. |
| `APP_TFLITE_MOBILEFACENET_DATA` / `_INFO` | Headers for the MobileFaceNet recognition model data and metadata. |
| `APP_TFLITE_ANTISPOOFING_DATA` / `_INFO` | Headers for the Antispoofing model data and metadata. |
| `APP_DATABASE_NAME` / `APP_DATABASE_INFOS` | Headers holding the persisted face database and its metadata. |
| `APP_CAMERA_*` / `APP_DISPLAY_*` | Camera and display name, resolution, and pixel format. |
| `APP_GFX_BACKEND_NAME` / `APP_GFX_BACKEND_INFER_NAME` / `IMG_DECODE_DEV_NAME` | Graphics backends for display and inference, and the JPEG-decode backend. |
| `APP_DISPLAY_LANDSCAPE_ROTATE_NUM` | Display rotation in degrees applied by the compose element (e.g. 270). |
| `APP_SKIP_CONVERT_FOR_DISPLAY` | Skips the display convert element to save a buffer when rotation is handled elsewhere. |
| `APP_PIPELINE_TASK_MAX_PRIO` / `APP_RC_TASK_MAX_PRIO` / `APP_PR_TASK_MAX_PRIO` | FreeRTOS priorities for the pipeline control, RC, and PR tasks. |
| `APP_RC_CYCLE_INC` / `APP_RC_CYCLE_MIN` | Pipeline run-to-completion cycle timing. |
| `APP_MAX_BOXES` | Maximum number of detection boxes stored in RAM. |
| `APP_FONT_HEADER` | Font header used by the on-screen text area. |

---

## Use-case Description

### High-level description

```
   +-------------+     +-----------+                      +-------------+      +-------------+      +------------------+      +-------------+
   |             |     |   JPEG    |                      |             |      |             |      |                  |      |             |
   | Camera      | --> |  decoder  | --+-- preview ---->  |  2D convert | -->  |   labeled   | -->  |   IMG compose    | -->  |   Display   |
   | (single     |     |   (HW)    |   |  (RC branch)     |(color+flip) |      |  rectangle  |      | (logo+text+inf)  |      |             |
   |  stream)    |     +-----------+   |                  +-------------+      +-------------+      +------------------+      +-------------+
   +-------------+                     |
                                       |                  +-------------+      +-------------+      +-------------+
                                       |   split (1)      |  common 2D  |      |  2D convert |      | SCRFD       |     +-------------+
                                       +--- inference --> |  convert    | --+-> | (scrfd)     | -->  | inference   | --> |  NULL sink  |
                                           pre-process    |(color+crop) |   |  +-------------+      +-------------+     +-------------+
                                                          +-------------+   |
                                                                            |  +-------------+      +-------------+     +-------------+
                                                             split (2) /    +->| 2D convert  | -->  | Antispoofing| --> |  NULL sink  |
                                                             background       | (antispoof) |      | inference   |     +-------------+
                                                                            | +-------------+      +-------------+
                                                                            |
                                                                            | +-------------+   +---------------+   +-------------+   +-----------+
                                                                            +>| 2D convert  |-->| Image Quality |-->| MobileFace  |-->| NULL sink |
                                                                              |(mobileface) |   | Check         |   | inference   |   +-----------+
                                                                              +-------------+   +---------------+   +-------------+

                     +-----------------+
                     |  Main app:      |
   User app clbk     | ML output       |   <------- ML Inference output callback -------
                     | post processing |
                     | State machine   |   -------- Adding detected labeled rectangles + updating text area -->
                     +-----------------+
```

### Detailed description

The application builds a single pipeline that is split into several branches:

- The main branch (run-to-completion) runs the camera, a JPEG decoder, then the display path: 2D convert, labeled rectangle, image compose and display.
- A first `mpp_split()` creates an inference pre-processing branch (run-to-completion) that applies a common 2D convert to the decoded camera frame.
- From that branch, a second `mpp_split(mp_split, 2, ...)` creates two preemptable branches (SCRFD and Antispoofing) and an `mpp_background()` branch (MobileFaceNet), forming the three inference paths.
- The three inference branches run with `MPP_EXEC_PREEMPT` so they can be preempted by the run-to-completion preview/display path.
- Each inference branch has its own 2D convert (model-specific crop/scale) followed by its inference element and is closed with a null sink. The MobileFaceNet branch additionally runs an Image Quality Check before inference.
- The application state machine starts and stops the individual inference branches to select the active model at runtime (detection, then anti-spoofing, then recognition).

### Pipeline elements description

* The camera element produces a single stream (JPEG when a USB camera is used, otherwise a raw stream for the FlexIO/static-image sources).
* The JPEG decoder element decodes the camera stream from JPEG to raw image data (only added when the source format is JPEG).
* Display element is configured for a specific pixel format and resolution (board dependent).
* The display-path 2D convert element is configured to perform:
  - color space conversion from camera pixel format to the display pixel format
  - image flip if required by the display orientation
* The common inference 2D convert element on the split branch performs color conversion and a center crop to prepare the frame shared by all inference branches.
* Each per-model 2D convert element (SCRFD, Antispoofing, MobileFaceNet) performs the color conversion, crop and scaling to match that model's input size, plus a flip if required by the display orientation.
* The Image Quality Check element validates image brightness and contrast before recognition (MobileFaceNet branch only).
* The labeled rectangle element draws a detection zone and displays detected face boxes with labels.
* The IMG Compose element combines multiple images:
  - Camera preview (main area)
  - NXP logo (top area)
  - Text information (user name, confidence, inference times, state)
  - Inference preview (optional debug feature)
* The application uses three separate inference branches, each with its own model:
  - SCRFD_KPS: Face detection with keypoints
  - Antispoofing: Liveness detection (real vs fake face)
  - MobileFaceNet: Face recognition / embedding extraction
* A NULL sink element closes each inference branch (in MPP concept, only sink elements can close a branch).
* At every inference, the inference element invokes a callback containing the inference outputs. These outputs are post-processed by the callback client component (in this case, the main task of the application) which implements a state machine to manage the face recognition workflow:
  - STATE_DETECTING: Running SCRFD_KPS for face detection
  - STATE_DETECTED: Face detected, preparing for antispoofing check
  - STATE_CHECKING_ANTISPOOFING: Running antispoofing model
  - STATE_SPOOF: Fake face detected
  - STATE_REAL: Real face confirmed, preparing for recognition
  - STATE_RECOGNIZING: Running MobileFaceNet for face recognition
  - STATE_RECOGNIZED: Face successfully recognized
  - STATE_NOT_RECOGNIZED: Face not found in database (triggers registration if in registration mode)
  - STATE_NOTIFYING_USER: Displaying results to user
  - STATE_USER_NOTIFIED: Ready to return to detection state

* The Antispoofing model is disabled by default and can be enabled via configuration (set `USE_ANTISPOOFING` to 1 in the per-board `mpp_config.h` located under `boards/<board>/examples/camera_face_recognition_view/`).

---

## Running the Demo

Follow the steps below to build and run the application.

1. This documentation assumes that the user has west installed and the environment configured. Refer to the SDK documentation to install west and set up your environment: https://kex-daily.nxp.com/mcuxsdk-internal/latest/gsd/installation.html

2. Install the MCUXpresso SDK and ensure all dependencies are properly configured in your environment. Follow the instructions from the MCUXpresso SDK documentation: https://kex-daily.nxp.com/mcuxsdk-internal/latest/gsd/install/github.html

3. Under the `mcuxpresso-sdk/mcuxsdk` directory, run the following command to build the camera_face_recognition_view example:
   - On RT700: `west build -b mimxrt700evk ./examples/eiq_examples/mpp/camera_face_recognition_view -p always --config flash_release --toolchain armgcc -Dcore_id=cm33_core0`

4. Download the program to the target board, then press the reset button (SW2) to begin running the demo (CPU reset via MCU-Link/CMSIS may not work).

EXPECTED OUTPUTS:

- Type `start fr` on the console to start the face recognition pipeline.
- Initially, there will be no face recognized as no face was previously registered. On the right-hand side, under the NXP logo, you will see the user name `Unknown`.

  Note that on the console, you will not see anything until a face is registered.

- To register a new user, type `add 'your name' x`, where `x` is the timeout in seconds for the registration process.
- Once a face is successfully registered, the application will automatically stop the face recognition and will enter display-only mode.
- To restart the face recognition pipeline, type `start fr` on the console again. This time, the registered face will be recognized and displayed with the corresponding user name on the right side of the screen. The console output will show the recognized username and similarity score as shown below:

```
[00:00:05.400] [LOG] *** Recognized username ***
[00:00:05.400] [LOG] [CTRL] Recognized username, similarity 90
```

- To register additional users, repeat the process by typing `add 'your name' x` with a new name and timeout value.
- To see the full list of supported console commands, type `help` on the console.

---

## Shell Console Interface

The application is controlled from the debug serial console. The following commands are available
(descriptions taken from each command's built-in help text; type `help` on the console to print them):

| Command | Usage | Description |
|---------|-------|-------------|
| `start` | `start <target>` | Start a target. `target` is one of `display` or `fr`: `display` starts only the display; `fr` starts face recognition and the display. |
| `stop`  | `stop <target>`  | Stop a target. `target` is one of `display` or `fr`: `display` stops both the display and face detection; `fr` stops face recognition (the display stays active). |
| `add`   | `add <name> <timeout>` | Register a new person. `name` is the name of the person to register; `timeout` is the registration timeout in seconds. |
| `image` | `image <index>` | (Only when built with `USE_STATIC_IMAGE`) Select the static image fed into the pipeline by `index`. Use `image list` to show the available images. The pipeline always starts with the largest image of the list (in bytes), so that any other image can be selected later on. |

---

## Important Notes

- The example runs on a single core (cm33_core0); there is no inter-core (RPMsg) camera handling in this example.
- The anti-spoofing stage is disabled by default (`USE_ANTISPOOFING = 0`). When disabled, the workflow runs face detection followed by recognition only.
- By default the NPU (Neutron npu64) model variants are selected (`APP_USE_NEUTRON64_MODEL`). Undefine it to use the CPU model variants.
- The tensor arena is sized for the largest model (MobileFaceNet). If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Replace the model file

Each of the three models (SCRFD_KPS, MobileFaceNet, Antispoofing) can be replaced individually by converting your `.tflite` model to a C header array and updating the corresponding `APP_TFLITE_*_DATA` / `APP_TFLITE_*_INFO` defines in the per-board `mpp_config.h`.

For NPU boards, MPP uses the eIQ **Neutron compiler** (`neutron-compiler`) to convert a `.tflite` model into an NPU-optimized model and its corresponding `.h` header. MPP wraps this flow in the helper script `tools/convert_models.py`.

### Step 1: Set the compiler environment variables

```bash
# Neutron compiler for i.MX RT700 (npu64)
export CONVERTER_RT700_PATH="/path/to/neutron-compiler-rt700"
```

### Step 2: Convert the models

The exact commands run by `tools/convert_models.py` for this example's models are (i.MX RT700 / npu64):

```bash
neutron-compiler --input scrfd_kps_500m_full_integer_quant_256x256.tflite \
                 --output scrfd_kps_500m_full_integer_quant_256x256_npu64.tflite --target imxrt700
neutron-compiler --input mobilefacenet_96_96.tflite \
                 --output mobilefacenet_96_96_npu64.tflite --target imxrt700
neutron-compiler --input antispoofing.tflite \
                 --output antispoofing_npu64.tflite --target imxrt700
```

Or run the helper script, which converts all MPP models and regenerates their headers:

```bash
python3 tools/convert_models.py
```

When `APP_USE_NEUTRON64_MODEL` is defined the `_npu64` headers are used; otherwise the plain CPU headers (e.g. SCRFD 128x128) are selected.

### Step 3: Point the example to the new models

Update the matching `APP_TFLITE_*_DATA` / `APP_TFLITE_*_INFO` defines in the per-board `mpp_config.h` to reference the regenerated headers. If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)
- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
