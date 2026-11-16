# camera_usb_final_fr_app_view

> ## ⚠️ AI Components Disclaimer
>
> The AI components are provided solely for demonstration, evaluation, and benchmarking purposes and are not designed, licensed, or authorized for production use, deployment, or reliance in any operational setting or safety-related environment. Any use beyond NXP's expressly defined intended purpose is undertaken entirely at the Licensee's own risk and responsibility, including all applicable regulatory, compliance, and liability obligations. Nothing herein shall be construed as a representation or warranty that the AI components are production-ready or suitable for use in real-world or regulated environments. The AI components may not be used to train, fine tune, adapt, or create derivative AI models, nor to extract or reuse model artefacts, except as expressly permitted for the stated demonstration purposes.

## Overview

<!-- start:summary -->
This example demonstrates how to run the face recognition application using the Media Processing Pipeline (MPP) library. The application demonstrates real-time face detection and recognition using a USB camera input on the RT700 NXP development board.
<!-- end:summary -->

The application uses a pre-built core1 image that handles the USB camera and sends the frames to core0 for face recognition processing via the RPMsg-Lite IPC mechanism. The face recognition application can be run in VS Code with the MCUXpresso extension or in MCUXpresso IDE.

This version of the face recognition solution does not support the kex package. To build the application, use the MCUXpresso SDK from the NXP Bitbucket repository.

### Key Features

- **Use-case**: Real-time face detection and recognition with liveness (anti-spoofing) check
- **Source**: USB camera with dual stream output (RGB + IR), running on core1
- **Models**: SCRFD_KPS (face detection with keypoints), Antispoofing (liveness), MobileFaceNet (recognition)
- **Inference Engine**: TensorFlow Lite Micro
- **Multicore**: core1 handles the USB camera; core0 runs the MPP pipelines and face recognition
- **IPC**: RPMsg-Lite between core1 and core0

---

## Project Files

| File | Description |
|------|-------------|
| `camera_usb_final_fr_app_view.c` | Example main function and pipeline setup (core0) |
| `main.c` | Application entry point |
| `event_listener.c` | ML inference output callback and state machine handling |
| `mpp_app_task_notify.c` / `mpp_app_task_notify.h` | Task notification helpers |
| `app_constants.h` | Application constants |
| `app_msg.h` | Inter-core message definitions |
| `app_types.h` | Application type definitions |
| `CMakeLists.txt` | CMake build configuration |
| `sysbuild.cmake` / `Kconfig.sysbuild` | Sysbuild (multicore) configuration |
| `example.yml` | Example metadata descriptor |
| `core1/*` | Pre-built core1 image sources (USB camera handling) |
| `readme.md` | This documentation file |

### Project Structure in MCU SDK

Only primary files are listed here:

```bash
Path_to_MCUSDK/mcuxsdk/examples/
├── eiq_examples/
│   └── mpp/
│       └── camera_usb_final_fr_app_view/
│           ├── camera_usb_final_fr_app_view.c
│           ├── main.c
│           ├── event_listener.c
│           ├── mpp_app_task_notify.c / .h
│           ├── app_constants.h / app_msg.h / app_types.h
│           ├── CMakeLists.txt
│           ├── sysbuild.cmake
│           ├── Kconfig.sysbuild
│           ├── example.yml
│           ├── readme.md
│           └── core1/            # pre-built core1 image sources (USB camera)
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_usb_final_fr_app_view/
                        ├── cm33_core0/
                        │   ├── mpp_config.h          # HAL + application + model selection
                        │   ├── prj.conf
                        │   ├── reconfig.cmake
                        │   └── core1_image_*.bin     # pre-built core1 binaries
                        └── cm33_core1/
                            ├── prj.conf
                            └── reconfig.cmake
```

The three model data headers (SCRFD_KPS, Antispoofing, MobileFaceNet) are generated from the `.tflite` files under `middleware/eiq/mpp/models/` and selected via the `APP_TFLITE_*` defines in the per-board `cm33_core0/mpp_config.h`.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Cameras and Displays

| Board | Camera | Display |
|-------|--------|---------|
| MIMXRT700-EVK | USB UVC dual stream (RGB + IR), handled on core1 and exposed as a virtual camera (`HAL_ENABLE_VIRTUAL_CAMERA`) | RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055`), alternative Fbdev (`HAL_ENABLE_DISPLAY_DEV_Fbdev`) |
| FRDM-IMXRT700 | USB UVC dual stream (RGB + IR), handled on core1 and exposed as a virtual camera (`HAL_ENABLE_VIRTUAL_CAMERA`) | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |

The USB camera is driven by core1 and the frames are forwarded to core0 via RPMsg-Lite; on core0 it appears as a virtual camera element. A USB camera with dual stream output (RGB + IR) is required. The display is selected by the `HAL_ENABLE_DISPLAY_DEV_*` defines (switch between RK055 and Fbdev by toggling the two `_Lcdifv2Rk055` / `_Fbdev` defines).

---

## Configuration Defines

These defines are set in `cm33_core0/mpp_config.h`.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_CAMERA` | Enables the camera HAL. |
| `HAL_ENABLE_VIRTUAL_CAMERA` | Enables the virtual camera element fed by core1 over RPMsg-Lite (1 = on). |
| `HAL_ENABLE_CAMERA_DEV_USB` / `_EzhV_Ov7670` | Direct USB / FlexIO camera devices (0 here; core1 owns the USB camera). |
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_Lcdifv2Rk055` / `_Fbdev` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
| `HAL_ENABLE_JPEG_HW` / `HAL_ENABLE_JPEG_CPU` | Selects the hardware or software JPEG decoder for the RGB and IR streams. |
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
| `USE_ANTISPOOFING` | 1 to enable the anti-spoofing (liveness) stage; 0 (default) runs detection + recognition only. |
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) model variants (SCRFD 256x256, MobileFaceNet, Antispoofing); otherwise the CPU variants (SCRFD 128x128, ...) are used. |
| `APP_TFLITE_SCRFD_KPS_DATA` / `_INFO` | Headers for the SCRFD_KPS face-detection model data and metadata. |
| `APP_TFLITE_MOBILEFACENET_DATA` / `_INFO` | Headers for the MobileFaceNet recognition model data and metadata. |
| `APP_TFLITE_ANTISPOOFING_DATA` / `_INFO` | Headers for the Antispoofing model data and metadata. |
| `APP_DATABASE_NAME` / `APP_DATABASE_INFOS` | Headers holding the persisted face database and its metadata. |
| `APP_CAMERA_*` / `APP_DISPLAY_*` | Camera (virtual dual-stream) and display name, resolution, and pixel format. |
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
                     |                                                                   +--------------------------------------------------------------+
      CORE1          |                                                CORE0              |                                                              |
                     |                                                                   |                                                              |
                     |                                                                  \ /                                                             |
                     |                         +-----------+     +-------------+      +-------------+      +------------------+      +-------------+    |
                     |                         |   JPEG    |     |             |      |             |      |                  |      |             |    |
                     |      Pipeline 0     +-> |  decoder  | --> |  2D convert | -->  |   labeled   | -->  |   IMG compose    | -->  |   Display   |    |
                     |                     |   | (HW/RGB)  |     |(color+flip) |      |  rectangle  |      | (logo+text+inf)  |      |             |    |
   +-------------+   |                     |   +-----------+     +-------------+      +-------------+      +------------------+      +-------------+    |
   |             |   |     +-----------+   |                                                                                                            |
   | USB camera  |   |     |   USB     |   |                                                                                                            |
   | (dual stream| --+-----|  Virtual  | --+                                                                                                            |
   |  RGB + IR)  |   |     | Cam elem  |   |                                                                                                            |
   |             |   |     +-----------+   |   +-------------+      +-------------+      +------------------+      +-------------+     +-------------+  |
   +-------------+   |                     |   |   JPEG      |      |             |      |                  |      |             |     |             |  |
                     |       Pipeline 1    +-> |  decoder    | -->  |  2D convert | -->  | Image Quality    | -->  | ML Inference| --> |  NULL sink  |  |
                     |                         | (HW/IR)     |      |             |      | Check            |      | (SCRFD/     |     |             |  |
                     |                         +-------------+      +-------------+      +------------------+      | Antispoofing|     +-------------+  |
                     |                                                                                             | /MobileFace)|                      |
                     |                                                                                             +-------------+                      |
                     |                                                                                                   |                              |
                     |                                                                                                   |                              |
                     |                     +-----------------+                                                           |                              |
                     |                     |  Main app:      |                                                           |                              |
                     |     User app clbk   | ML output       |   <------- ML Inference output callback ------------------+                              |
                     |                     | post processing |                                                                                          |
                     |                     | State machine   |   -------- Adding detected labeled rectangles + updating text area ----------------------+
                     |                     +-----------------+
```

### Detailed description

Application creates two pipelines (on core0):

- One pipeline that runs the camera preview with labeled rectangles and composed output.
- Another pipeline that runs the ML inference on the IR stream from the USB camera.
- Pipeline 1 is split from pipeline 0.
- Pipeline 0 executes the processing of each element sequentially and CANNOT be preempted by another pipeline.
- Pipeline 1 is composed of two parts: one that CANNOT be preempted (JPEG decoder + 2D convert + Image Quality Check) and one that CAN be preempted (ML inference).

### Pipeline elements description

* USB Camera is running on CORE1 and produces dual stream output (RGB + IR) in JPEG format (it is not part of the pipeline).
* Display element is configured for a specific pixel format and resolution (board dependent).
* JPEG decoder elements decode both RGB and IR camera streams from JPEG format to raw image data.
* First 2D convert element on pipeline 0 is configured to perform:
  - color space conversion from camera pixel format to the display pixel format
  - image flip if required by the display orientation
* 2D convert element on pipeline 1 is configured to perform:
  - color space conversion from IR camera pixel format to RGB888
  - cropping to maintain image aspect ratio
  - scaling to match the model input size (dynamically updated based on active model: SCRFD_KPS, Antispoofing, or MobileFaceNet)
  - image flip if required by the display orientation
* The Image Quality Check element validates image brightness and contrast before recognition.
* The labeled rectangle element draws a detection zone and displays detected face boxes with labels.
* The IMG Compose element combines multiple images:
  - Camera preview (main area)
  - NXP logo (top area)
  - Text information (user name, confidence, inference times, state)
  - Inference preview (optional debug feature)
* The ML inference element dynamically switches between three models:
  - SCRFD_KPS: Face detection with keypoints
  - Antispoofing: Liveness detection (real vs fake face)
  - MobileFaceNet: Face recognition / embedding extraction
* The NULL sink element closes pipeline 1 (in MPP concept, only sink elements can close a pipeline).
* At every inference, the ML inference element invokes a callback containing the inference outputs. These outputs are post-processed by the callback client component (in this case, the main task of the application) which implements a state machine to manage the face recognition workflow:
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

* The Antispoofing model is disabled by default and can be enabled via configuration (set `USE_ANTISPOOFING` to 1 in the application configuration header - `mpp_config.h` file at path `./examples/_boards/mimxrt700evk/eiq_examples/mpp/examples/camera_usb_final_fr_app_view/cm33_core0/mpp_config.h`).

---

## Running the Application

Follow the steps below to build and run the application.

1. This documentation assumes that the user has west installed and the environment configured. Refer to the SDK documentation to install west and set up your environment: https://kex-daily.nxp.com/mcuxsdk-internal/latest/gsd/installation.html

2. Install the MCUXpresso SDK and ensure all dependencies are properly configured in your environment. Follow the instructions from the MCUXpresso SDK documentation: https://kex-daily.nxp.com/mcuxsdk-internal/latest/gsd/install/github.html

3. Under the `mcuxpresso-sdk/mcuxsdk` directory, run the following command to build the camera_usb_final_fr_app_view example:
   - On RT700: `west build -b mimxrt700evk ./examples/eiq_examples/mpp/camera_usb_final_fr_app_view -p always --config flash_release --toolchain armgcc -Dcore_id=cm33_core0`

4. Download the program to the target board, then press the reset button (SW2) to begin running the demo (CPU reset via MCU-Link/CMSIS may not work).

---

## Running the Demo

EXPECTED OUTPUTS:

1. Running the camera_usb_final_fr_app_view example:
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

---

## Replace the model file

Each of the three models (SCRFD_KPS, MobileFaceNet, Antispoofing) can be replaced individually by converting your `.tflite` model to a C header array and updating the corresponding `APP_TFLITE_*_DATA` / `APP_TFLITE_*_INFO` defines in `cm33_core0/mpp_config.h`.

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

Update the matching `APP_TFLITE_*_DATA` / `APP_TFLITE_*_INFO` defines in `cm33_core0/mpp_config.h` to reference the regenerated headers. If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
