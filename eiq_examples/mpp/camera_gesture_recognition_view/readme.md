# camera_gesture_recognition_view

## Overview

<!-- start:summary -->
This example demonstrates how to use the Media Processing Pipeline (MPP) library to create a hand detection, hand landmark detection, and gesture recognition use-case using a camera as the source.
<!-- end:summary -->

The machine learning framework used is TensorFlow Lite Micro. The application uses a cascade of four models:
1. **Blaze Hand Detector** - Detects hands in the input image and provides bounding boxes with rotation angles
2. **Hand Landmark Detector** - Provides 21 3D hand keypoints (landmarks) for detected hands
3. **Gesture Embedder** - Converts hand landmarks into feature embeddings
4. **Gesture Classifier** - Classifies hand gestures based on embeddings (e.g., thumbs up, peace sign, pointing, etc.)

### Key Features

- **Use-case**: Hand detection, hand landmark detection, and gesture recognition from camera
- **Models**: Blaze Hand Detector, Hand Landmark Detector, Gesture Embedder, Gesture Classifier (cascade)
- **Inference Engine**: TensorFlow Lite Micro
- **Highlight**: Dynamic pipeline switching driven by hand detection and shell console control

### Model Details

#### Blaze Hand Detector Model
- **Input**: 192x192 RGB image
- **Output**: Hand bounding boxes, 7 palm landmarks per detected hand, and rotation angles
- **Purpose**: Initial hand detection and localization
- **Landmarks**: 7 keypoints representing palm region (used for hand orientation)

#### Hand Landmark Detector Model
- **Input**: 224x224 RGB image (cropped and rotated hand region)
- **Output**: 21 3D hand landmarks (x, y, z coordinates), hand presence score, handedness (left/right)
- **Purpose**: Detailed hand keypoint detection for gesture recognition
- **Landmarks**: 21 keypoints representing:
  - Wrist (1 point)
  - Thumb (4 points)
  - Index finger (4 points)
  - Middle finger (4 points)
  - Ring finger (4 points)
  - Pinky finger (4 points)

#### Gesture Embedder Model
- **Input**: 63 values (21 landmarks x 3 coordinates)
- **Output**: 128-dimensional feature embedding vector
- **Purpose**: Convert hand landmarks into a compact representation for gesture classification

#### Gesture Classifier Model
- **Input**: 128-dimensional embedding vector
- **Output**: Gesture classification scores for multiple gesture categories
- **Purpose**: Classify hand gestures into predefined categories
- **Supported Gestures**: the classifier outputs 8 classes. The first class, `None`, means no
  recognized gesture; the other 7 are the recognized hand gestures listed below.

| Gesture | Description |
|---------|-------------|
| `None` | No recognized gesture (hand present but pose does not match any known gesture) |
| `Closed_Fist` | All fingers curled into a closed fist |
| `Open_Palm` | Open hand with fingers extended and spread |
| `Pointing_Up` | Index finger extended upward, other fingers curled |
| `Thumb_Down` | Thumb extended pointing down |
| `Thumb_Up` | Thumb extended pointing up |
| `Victory` | Index and middle fingers extended in a "V" sign |
| `ILoveYou` | Thumb, index and pinky extended (ILY sign) |

![Supported gestures](../../../../middleware/eiq/mpp/docs/images/gestures.svg)

The class list is defined by `gesture_labels[]` in
`middleware/eiq/mpp/models/canned_gesture_classifier/canned_gesture_classifier_output_postproc.c`.
These are the 7 standard gesture classes of Google MediaPipe's open-source canned gesture
recognizer. The classifier was trained on the open-source MediaPipe HaGRID-derived gesture
dataset; see the MediaPipe Model Maker gesture recognition documentation for the dataset and
training recipe: https://ai.google.dev/edge/mediapipe/solutions/customization/gesture_recognizer

---

## Project Files

| File | Description |
|------|-------------|
| `camera_gesture_recognition_view.c` | Example main function and pipeline setup |
| `camera_gesture_recognition_view.h` | Example header (parameters and declarations) |
| `main.c` | Application entry point |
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
│       └── camera_gesture_recognition_view/
│           ├── app.cmake
│           ├── camera_gesture_recognition_view.c
│           ├── camera_gesture_recognition_view.h
│           ├── CMakeLists.txt
│           ├── example.yml
│           ├── main.c
│           └── readme.md
└── _boards/
    └── <board_name>/
        └── eiq_examples/
            └── mpp/
                └── examples/
                    └── camera_gesture_recognition_view/
                        ├── mpp_config.h       # HAL + application configuration + model selection
                        ├── prj.conf           # Kconfig components selection
                        └── reconfig.cmake     # board + application cmake overrides
```

The four model data headers (blaze detector, hand landmark, gesture embedder, gesture classifier) are generated from the `.tflite` files under `middleware/eiq/mpp/models/` and selected via the `APP_TFLITE_*` defines in the per-board `mpp_config.h`.

---

## Toolchains supported

Refer to build instructions:
- [Build](../../../../middleware/eiq/mpp/Build.md)

---

## Supported Cameras and Displays

The display is selected in the per-board `mpp_config.h`; the camera / image source is selected only through `CAMERA_PROFILE` (`build_mpp.py -M CAMERA_PROFILE=...` or `west build -DCAMERA_PROFILE=...`, or the fallback profile set in `reconfig.cmake` - `OV` by default - when not given, e.g. from VS Code; see below).

| Board | Source (default) | Source (optional) | Display |
|-------|------------------|-------------------|---------|
| MIMXRT700-EVK | OV7670 via FlexIO (`HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670`) | USB UVC (`USE_USB_CAMERA`) or static image (`USE_STATIC_IMAGE`) | Fbdev / RK055 MIPI DSI (`HAL_ENABLE_DISPLAY_DEV_Fbdev` / `_Lcdifv2Rk055`) |
| FRDM-IMXRT700 | OV7670 via FlexIO (`HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670`) | USB UVC (`USE_USB_CAMERA`) or static image (`USE_STATIC_IMAGE`) | Raspberry Pi 7-inch (`HAL_ENABLE_DISPLAY_DEV_LcdifRpi7Inch`) |

### Switching the camera source

On both i.MX RT700 boards the camera source is selected **only** through the `CAMERA_PROFILE` CMake variable, handled by the per-board `reconfig.cmake` (`boards/<board>/examples/camera_gesture_recognition_view/reconfig.cmake`). Select it from the command line, without editing any file, either with `build_mpp.py` (`-M CAMERA_PROFILE=<profile>`) or directly with `west build` (`-DCAMERA_PROFILE=<profile>`):

```bash
# build_mpp.py: -M NAME=VALUE is passed to west as -DNAME=VALUE
python3 build_mpp.py -b frdmimxrt700 -e camera_gesture_recognition_view -M CAMERA_PROFILE=USB

# plain west (without build_mpp.py), from the SDK root: pass -DCAMERA_PROFILE=<profile>
west build -b frdmimxrt700 ./examples/eiq_examples/mpp/camera_gesture_recognition_view -p always --config flash_release --toolchain armgcc -Dcore_id=cm33_core0 -DCAMERA_PROFILE=STATIC_IMAGE
```

#### Building from VS Code (MCUXpresso for VS Code extension)

When building from VS Code there is no command line to pass `CAMERA_PROFILE`, so select the profile directly in the per-board `reconfig.cmake` used by the project (`boards/<board>/examples/camera_gesture_recognition_view/reconfig.cmake` in the SDK repository, or the copy inside the imported project if it was imported as a freestanding project). Change the value of the fallback line:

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
| `USB` | USB UVC camera (MJPEG) | `-DUSE_USB_CAMERA` |
| `STATIC_IMAGE` | Static JPEG image (`APP_STATIC_IMAGE_NAME`) | `-DUSE_STATIC_IMAGE` |

The profile injects the camera-source define (which switches the camera HAL device and JPEG decoder in `mpp_config.h`) and selects the per-profile RTOS heap and non-cacheable memory sizes (`RTOS_HEAP_SIZE` / `NCACHE_SIZE`, set in the matching branch of `reconfig.cmake`), so each source - e.g. a higher OV camera resolution - can get its own memory budget. An unknown profile name stops the CMake configuration with an error.

> **Note**: `CAMERA_PROFILE` is a CMake cache variable, so it persists in an existing build directory; pass it again or do a pristine build (`-p always`) to change it.

> **Warning**: switching the camera by any other means (defining `USE_USB_CAMERA` / `USE_STATIC_IMAGE` in `mpp_config.h`, in the sources, from the IDE, or as compiler flags such as `build_mpp.py -f`) is not supported and may not work: the memory settings would not match the camera source and the defines could conflict with the ones injected by `reconfig.cmake`.

---

## Configuration Defines

These defines are set in the per-board `mpp_config.h`.

### HAL configuration (mandatory)

| Define | Behavior when set |
|--------|-------------------|
| `HAL_ENABLE_CAMERA` | Enables the camera HAL. |
| `HAL_ENABLE_CAMERA_DEV_EzhV_Ov7670` | Enables the FlexIO OV7670 camera device (1 = on). |
| `HAL_ENABLE_CAMERA_DEV_USB` | Enables the USB UVC camera device (1 = on). |
| `HAL_ENABLE_DISPLAY` / `HAL_ENABLE_DISPLAY_DEV_Fbdev` / `_Lcdifv2Rk055` | Enables the display HAL and selects the panel driver. |
| `HAL_ENABLE_2D_IMGPROC` | Enables the 2D image-processing element (color convert, scale, rotate). |
| `HAL_ENABLE_JPEG_HW` / `HAL_ENABLE_JPEG_CPU` | Selects the hardware or software JPEG decoder (USB/MJPEG or static JPEG). |
| `HAL_ENABLE_GFX_DEV_GPU` / `_Pxp` / `_Cpu` | Selects the graphics backend (GPU/VGLite, PXP, CPU). |
| `HAL_ENABLE_INFERENCE_TFLITE` | 1 to enable the TensorFlow Lite Micro inference engine. |
| `HAL_TFLM_TENSOR_ARENA_SIZE_KB` | Size (KB) of the TFLite Micro tensor arena (1200 KB NPU / 1300 KB CPU). |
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
| `USE_USB_CAMERA` | Uses the USB UVC camera. Injected by `CAMERA_PROFILE=USB` (see above); do not set manually. |
| `USE_STATIC_IMAGE` | Feeds a static JPEG image instead of a live camera. Injected by `CAMERA_PROFILE=STATIC_IMAGE` (see above); do not set manually. |
| `MATCH_FORMAT` | USB camera stream format: `MATCH_FORMAT_ANY` (0), `MATCH_FORMAT_MJPEG` (1), `MATCH_FORMAT_UNCOMPRESSED` (2). |
| `APP_USE_NEUTRON64_MODEL` | Selects the i.MX RT700 NPU (npu64) model variant for the blaze and hand-landmark models. |
| `APP_TFLITE_BLAZE_DETECTOR_PTQ_DATA` / `_INFO` | Headers for the Blaze hand detector model data and metadata. |
| `APP_TFLITE_HAND_LANDMARK_DATA` / `_INFO` | Headers for the hand landmark model data and metadata. |
| `APP_TFLITE_GESTURE_EMBEDDER_DATA` / `_INFO` | Headers for the gesture embedder model data and metadata. |
| `APP_TFLITE_GESTURE_CLASSIFIER_DATA` / `_INFO` | Headers for the gesture classifier model data and metadata. |
| `APP_STATIC_IMAGE_NAME` / `APP_STATIC_IMAGE_NAME_1` ... `_7` | Static image headers used when `USE_STATIC_IMAGE` is set (up to 8). The largest image is fed at startup; the others are selected at runtime with the `image` shell command. |
| `APP_STATIC_IMAGE_LIST(X)` | Optional X-macro listing the selectable images as `X(name, data_array, width, height, format)`. See [Static images](#static-images) for how to configure it. |
| `APP_CAMERA_*` / `APP_DISPLAY_*` | Camera and display device name, resolution, and pixel format. |
| `SCALED_VIEW` | Scales the camera view to fit the display while keeping aspect ratio. |
| `APP_DISPLAY_LANDSCAPE_ROTATE_NUM` / `APP_SRC_DISPLAY_FLIP` | Display rotation (degrees) and image flip for the panel orientation. |
| `APP_PIPELINE_TASK_MAX_PRIO` | Highest FreeRTOS priority used by the pipeline tasks (kept below the shell task). |
| `APP_MAX_BOXES` | Maximum number of detection boxes stored in RAM. |
| `APP_FONT_HEADER` | Font header used by the on-screen text/labels. |
| `APP_HAND_ROTATION` | 1 (default on both boards) rotates the hand crop by the Blaze hand angle before the landmark model; 0 never rotates it. The full hand angle is used (the landmark model always sees an upright hand). |
| `APP_HAND_ROTATION_COMPENSATE` | 1 (default) rotates the landmarks back to the image orientation before the gesture embedder, so thumb down stays thumb down; 0 passes the landmarks of the upright crop unchanged (thumb up/down can then be confused). Only used when `APP_HAND_ROTATION` is 1. |
| `BLAZE_DETECTOR_MIN_LANDMARK_AREA_RATIO` | 0.2 on both boards (0.15 if not set). Minimum area of the bounding box of all 7 palm landmarks, relative to the palm box area, to trust the hand angle. Below it (all the landmarks packed in a small part of the box, e.g. hand pointing to the camera) the angle is set to 0 and the crop is not rotated. Relative to the box, so a hand far from the camera is not affected. 0 disables the check. |
| `DISPLAY_BLAZE_PALM_RECTS_LDMKS` | Displays the 7 Blaze palm landmark points (red) in addition to the hand box. |

---

## Use-case Description


### High-level description
```
                                                                              +------------------------------------------------------------------+
                                                                              |                                                                  |
                                                                              |                                                                  |
                                                                             \ /                                                                 |
                +-------------+     +-----------+     +-------------+      +-------------+      +------------------+       +-------------+       |
                |             |     |   JPEG    |     |             |      |             |      |                  |       |             |       |
Pipeline 0      |    camera   | --> |  decoder  | --> |  2D convert | -->  |   labeled   | -->  |    2D convert    |  -->  |    Display  |       |
                |             |     | (usb cam) | |   |(color+flip) |      |  rectangle  |      | (rotation+scale) |       |             |       |
                +-------------+     +-----------+ |   +-------------+      +-------------+      +------------------+       +-------------+       |
                                                  |                                                                                              |
                                                  |                                                                                              |
                                                  |     +-------------+      +--------------+      +-------------+                               |
                                                  |     |             |      |  Blaze Hand  |      |             |                               |
Pipeline 1                                        +---> |  2D convert | -->  |   Detector   | -->  |  NULL sink  |                               |
(Hand Detection)                                  |     | (crop+scale)|      | (TFLite BG)  |      |             |                               |
                                                  |     +-------------+      +--------------+      +-------------+                               |
                                                  |                                   |                                                          |
                                                  |                                   | (hand detected)                                          |
                                                  |                                   +-------------------------------------------------------+  |
                                                  |     +-------------+      +--------------+      +------------------+      +-------------+  |  |
                                                  |     |             |      |     Hand     |      |     Gesture      |      |   Gesture   |  |  |
Pipeline 2                                        +---> |  2D convert | -->  |   Landmark   | ---> |    Embedder      | ---> | Classifier  |  |  |
(Landmark & Gesture)                                    |(crop+rotate)|      |  (TFLite BG) |      |   (TFLite BG)    |      | (TFLite BG) |  |  |
                                                        +-------------+      +--------------+      +------------------+      +-------------+  |  |
                                                                                       |                                             |         |  |
                                                                                       |                                             |         |  |
                                                                                       |                                             |         |  |
        +-----------------+                                                            |                                             |         |  |
        |  Main app:      |                                                            |                                             |         |  |
        | ML output       |   <----- ML Inference output callbacks --------------------+---------------------------------------------+---------+  |
        | post processing |                                                                                                                       |
        |                 |   ------ Update labeled rectangles and landmarks ---------------------------------------------------------------------+
        +-----------------+
```

### Detailed description

Application creates multiple pipelines with dynamic switching:

- **Pipeline 0**: Camera preview pipeline that displays the camera feed with overlaid detection results
- **Pipeline 1**: Hand detection pipeline using Blaze Hand Detector (runs initially)
- **Pipeline 2**: Hand landmark and gesture recognition pipeline (activated when a hand is detected)
- Pipeline 1 and 2 are split from pipeline 0.
- Pipeline 0 executes the processing of each element sequentially and CANNOT be preempted by another pipeline.
- Pipeline 1 and 2 are composed of two parts each:
  - One that CANNOT be preempted (2D convert element)
  - One that CAN be preempted (ML inference elements running in background tasks)

### Pipeline Switching Logic

1. **Initial State**: Pipeline 1 (Blaze Hand Detector) runs continuously.
2. **Hand Detected**: When a hand is detected:
   - Pipeline 1 stops
   - Pipeline 2 starts (Hand Landmark -> Gesture Embedder -> Gesture Classifier)
   - Bounding box is used to crop and rotate the hand region for landmark detection
3. **Hand Lost**: When a hand is no longer detected:
   - Pipeline 2 stops
   - Pipeline 1 restarts to search for hands again

### Pipeline elements description

* **Camera element** is configured for a specific pixel format and resolution (board dependent).
* **Display element** is configured for a specific pixel format and resolution (board dependent).
* **JPEG decoder element** decodes the camera input stream from JPEG format to raw image data (YUV format). This element is present in the pipeline only when the camera output is in JPEG format (e.g. USB camera).
* **First 2D convert element on pipeline 0** is configured to perform:
  - color space conversion from camera pixel format to the display pixel format
  - image flip if required by the display orientation
* **Second 2D convert element on pipeline 0** is configured to perform:
  - rotation depending on the display orientation compared to camera orientation
  - scaling to match the display resolution
* **2D convert element on pipeline 1** (Blaze detector input) is configured to perform:
  - color space conversion from camera pixel format to RGB888
  - cropping to maintain image aspect ratio (detection zone: 480x480 centered on 640x480 frame)
  - scaling to match the model input dimensions (192x192 for Blaze detector)
  - image flip if required by the display orientation
* **2D convert element on pipeline 2** (Hand landmark input) is configured to perform:
  - color space conversion from camera pixel format to RGB888
  - dynamic cropping based on detected hand bounding box
  - dynamic rotation based on hand rotation angle from Blaze detector
  - scaling to match the model input dimensions (224x224 for Hand Landmark detector)
  - see [Hand crop and rotation](#hand-crop-and-rotation) for how the crop is computed
  - image flip if required by the display orientation
* **The labeled rectangle element** draws:
  - A green detection zone window (480x480) showing the area monitored for hand detection
  - Blue bounding boxes with "hand" labels for detected hands (from Blaze detector)
  - Red landmark points (7 keypoints) from Blaze detector when DISPLAY_BLAZE_PALM_RECTS_LDMKS is enabled
  - Green landmark points (21 3D keypoints) from Hand Landmark detector representing finger joints and palm positions
* **The ML inference elements** run inferences on pre-processed images:
  - **Blaze Hand Detector**: Detects hands and provides bounding boxes, rotation angles, and 7 palm landmarks
  - **Hand Landmark Detector**: Provides 21 3D hand keypoints (x, y, z coordinates) and handedness (left/right)
  - **Gesture Embedder**: Converts 21 3D landmarks into a 128-dimensional feature vector
  - **Gesture Classifier**: Classifies gestures into categories (e.g., "Closed_Fist", "Open_Palm", "Pointing_Up", "Thumb_Up", "Victory", etc.)
* **The NULL sink elements** close pipeline 1 and 2 (in MPP concept, only sink elements can close a pipeline).
* At every inference, the ML inference elements invoke callbacks containing the inference outputs. These outputs are post-processed by the callback client component (in this case, the main task of the application).

### Hand crop and rotation

The hand crop given to the Hand Landmark detector follows the MediaPipe approach:

1. **Square hand region**: the Blaze palm box is turned into a square whose side is 2.6 times the longer box side, shifted towards the fingers along the wrist -> middle-finger direction. A square keeps the hand undistorted in the square 224x224 model input. Near the image borders the square is moved back inside the detection zone instead of being clipped.
2. **Hand angle**: the angle of the wrist -> middle-finger vector (0 = fingers up, +/-180 = fingers down). Angles below 45 degrees are ignored (no rotation). The angle is also ignored when the 7 palm landmarks cover a too small part of the palm box (see `BLAZE_DETECTOR_MIN_LANDMARK_AREA_RATIO`), for example when the hand points to the camera.
3. **Rotated crop** (`APP_HAND_ROTATION` = 1): the 2D convert element rotates the hand square by the full hand angle, so the landmark model always sees an upright hand, and scales it so that the hand square fills the whole 224x224 input (cover mode, `convert.custom_cover`). The crop read from the image is the bounding box of the rotated square, clipped to the detection zone; the parts of the square outside the zone are filled with black.
4. **Rotation compensation** (`APP_HAND_ROTATION_COMPENSATE` = 1): the 21 landmarks are rotated back to the image orientation before the Gesture Embedder, so that the gesture keeps its direction (a thumb down stays a thumb down). The landmarks drawn on the display are always mapped back to the camera image.

The cover mode is implemented in the VGLite (`hal_graphics_vglite.c`) and FlexGPU (`hal_graphics_flexgpu.c`) graphics HALs. Other graphics devices do not support it.

### Visualization
- **Detection Zone**: Green rectangle (480x480)
- **Blaze Detector Output**: Blue bounding boxes with "hand" labels
- **Blaze Palm Landmarks**: Red points (7 keypoints) - optional, controlled by DISPLAY_BLAZE_PALM_RECTS_LDMKS
- **Hand Landmarks**: Green points (21 keypoints) - displayed when a hand is tracked
- Each landmark is displayed with a 4-pixel width for easy identification

---

## Shell Console Interface

The gesture recognition pipeline is controlled from the debug serial console. The following commands
are available (descriptions taken from each command's built-in help text; type `help` on the console
to print them):

| Command | Usage | Description |
|---------|-------|-------------|
| `start_gesture` | `start_gesture [logs]` | Build and start the full gesture recognition pipeline. `logs` is optional: `1` enables the inference statistics output, `0` disables it (default: `0`). |
| `stop_gesture`  | `stop_gesture [deinit]` | Stop the pipeline. `deinit` is optional: `0` (default) only stops it (it can be restarted cheaply with `start_gesture`); `1` fully de-initializes the pipeline, prints heap stats, and frees all resources. |
| `image` | `image <index>` | (Only when built with `CAMERA_PROFILE=STATIC_IMAGE`) Select the static image fed into the pipeline by `index`, while the pipeline is running (the pipeline always starts with the largest image). Use `image list` to show the available images (the current one is marked). |

After each command the shell prompt is redrawn automatically.

### Static images

When the `STATIC_IMAGE` camera profile is selected, the images fed into the pipeline have to be provided by the user. To configure them:

1. In the per-board `mpp_config.h`, set `APP_STATIC_IMAGE_NAME` and optionally `APP_STATIC_IMAGE_NAME_1` ... `APP_STATIC_IMAGE_NAME_7` to the image header files (up to 8 images).
2. In `camera_gesture_recognition_view.c`, update the `APP_STATIC_IMAGE_LIST(X)` X-macro so that each entry matches one of the configured headers: `X(name, data_array, width, height, format)`, using the data array and the width/height/format macros defined by that header. Alternatively, define `APP_STATIC_IMAGE_LIST(X)` in `mpp_config.h`, which overrides the default list in the `.c` file.

By default both boards use `hands` (two hands, one of them tilted), `hand_rotated_60deg`, `hand`, `hand_thumbs_up` and `hand_thumbs_down`.

Every image must match `APP_CAMERA_WIDTH`, `APP_CAMERA_HEIGHT` and `APP_CAMERA_FORMAT`; this is checked at build time. The pipeline always starts with the largest image of the list (in bytes), so that the static image element can switch to any other image of the list later on. At runtime, use `image list` to print the configured images (the current one is marked) and `image <index>` to switch to another one.

> **Note**: the former `APP_IMAGE_SOURCE` build define and the predefined `APP_CONFIG*` build configurations in `camera_gesture_recognition_view.conf` have been removed. The image is now selected at runtime with the `image` command, and the camera source only through `CAMERA_PROFILE` (`build_mpp.py -M CAMERA_PROFILE=...` or `west build -DCAMERA_PROFILE=...`, or the fallback profile set in `reconfig.cmake` - `OV` by default - when not given, e.g. from VS Code).

---

## Running the Demo

EXPECTED OUTPUTS:
- A green detection zone rectangle displayed on the screen (480x480 centered)
- For each detected hand, a blue labeled rectangle with "hand" label
- For each detected hand, 21 green landmark points representing hand keypoints (fingertips, joints, palm)
- Gesture classification results displayed on the console
- Inference timing information for all four models
- Logs below should be displayed on the debug console

Logs for camera_gesture_recognition_view example using a TensorFlow Lite Micro model should look like this:
```
[00:00:00.123] [LOG] [MPP_VERSION_3.6.0]
[00:00:00.125] [LOG] Inference Engine: TensorFlow-Lite Micro
[00:00:00.130] [LOG] === Camera Parameters ===
[00:00:00.130] [LOG] APP_CAMERA_WIDTH: 640
[00:00:00.130] [LOG] APP_CAMERA_HEIGHT: 480
[00:00:00.130] [LOG] === Model Input Dimensions ===
[00:00:00.130] [LOG] BLAZE_DETECTOR_WIDTH: 192
[00:00:00.130] [LOG] BLAZE_DETECTOR_HEIGHT: 192
[00:00:00.130] [LOG] === Display Dimensions ===
[00:00:00.130] [LOG] DISPLAY_SMALL_DIM: 480
[00:00:00.130] [LOG] DISPLAY_LARGE_DIM: 640
[00:00:00.130] [LOG] APP_DISPLAY_WIDTH: 640
[00:00:00.130] [LOG] APP_DISPLAY_HEIGHT: 480
[00:00:00.130] [LOG] SWAP_DIMS: 0
[00:00:00.130] [LOG] === Detection Zone Parameters ===
[00:00:00.130] [LOG] DETECTION_ZONE_RECT_WIDTH: 480
[00:00:00.130] [LOG] DETECTION_ZONE_RECT_HEIGHT: 480
[00:00:00.130] [LOG] DETECTION_ZONE_RECT_LEFT: 80
[00:00:00.130] [LOG] DETECTION_ZONE_RECT_TOP: 0
[00:00:00.130] [LOG] === Crop Parameters ===
[00:00:00.130] [LOG] CROP_SIZE_LEFT: 480
[00:00:00.130] [LOG] CROP_SIZE_TOP: 480
[00:00:00.130] [LOG] CROP_LEFT: 80
[00:00:00.130] [LOG] CROP_TOP: 0
[00:00:00.130] [LOG] === Boxes Offset Parameters ===
[00:00:00.130] [LOG] BOXES_OFFSET_LEFT: 80
[00:00:00.130] [LOG] BOXES_OFFSET_TOP: 0
[00:00:01.200] [LOG] =======================================================
[00:00:01.200] [LOG] inference time blaze palm model: 22 ms
[00:00:01.200] [LOG] inference time hand landmark model: 0 ms
[00:00:01.200] [LOG] inference time gesture embedder model: 0 ms
[00:00:01.200] [LOG] inference time gesture classifier model: 0 ms
[00:00:01.200] [LOG] =======================================================
[00:00:01.233] [LOG] =======================================================
[00:00:01.233] [LOG] inference time blaze palm model: 21 ms
[00:00:01.233] [LOG] inference time hand landmark model: 0 ms
[00:00:01.233] [LOG] inference time gesture embedder model: 0 ms
[00:00:01.233] [LOG] inference time gesture classifier model: 0 ms
[00:00:01.233] [LOG] =======================================================
[00:00:01.300] [LOG] =======================================================
[00:00:01.300] [LOG] inference time blaze palm model: 22 ms
[00:00:01.300] [LOG] inference time hand landmark model: 35 ms
[00:00:01.300] [LOG] inference time gesture embedder model: 8 ms
[00:00:01.300] [LOG] inference time gesture classifier model: 2 ms
[00:00:01.300] [LOG] Detected hand score: 98%
[00:00:01.300] [LOG] Left hand: no
[00:00:01.300] [LOG] Detected gesture: Thumb_Up (95%)
[00:00:01.300] [LOG] =======================================================
[00:00:01.350] [LOG] =======================================================
[00:00:01.350] [LOG] inference time blaze palm model: 0 ms
[00:00:01.350] [LOG] inference time hand landmark model: 36 ms
[00:00:01.350] [LOG] inference time gesture embedder model: 8 ms
[00:00:01.350] [LOG] inference time gesture classifier model: 2 ms
[00:00:01.350] [LOG] Detected hand score: 97%
[00:00:01.350] [LOG] Left hand: no
[00:00:01.350] [LOG] Detected gesture: Thumb_Up (94%)
[00:00:01.350] [LOG] =======================================================
[00:00:01.400] [LOG] =======================================================
[00:00:01.400] [LOG] inference time blaze palm model: 0 ms
[00:00:01.400] [LOG] inference time hand landmark model: 35 ms
[00:00:01.400] [LOG] inference time gesture embedder model: 8 ms
[00:00:01.400] [LOG] inference time gesture classifier model: 2 ms
[00:00:01.400] [LOG] Detected hand score: 99%
[00:00:01.400] [LOG] Left hand: yes
[00:00:01.400] [LOG] Detected gesture: Victory (92%)
[00:00:01.400] [LOG] =======================================================
```

---

## Important Notes

TensorFlow Lite Micro is an optional engine for the ML Inference component of MPP. This project embeds NXP's custom TensorFlow Lite Micro code by default. TensorFlow Lite allows short-listing the "Operations" used by a specific model in order to reduce the binary image footprint. This is done by implementing the function:

```cpp
tflite::MicroOpResolver &MODEL_GetOpsResolver()
```

This example implements its own function `MODEL_GetOpsResolver` dedicated to the four models used:
- Blaze Hand Detector
- Hand Landmark Detector
- Gesture Embedder
- Gesture Classifier

Users may provide their own implementation of `MODEL_GetOpsResolver` when using different models.

---

## Replace the model file

Each of the four models can be replaced individually by converting your `.tflite` model to a C header array and updating the corresponding `APP_TFLITE_*_DATA` / `APP_TFLITE_*_INFO` defines in the per-board `mpp_config.h`.

For NPU boards, MPP uses the eIQ **Neutron compiler** (`neutron-compiler`) to convert a `.tflite` model into an NPU-optimized model and its corresponding `.h` header. MPP wraps this flow in the helper script `tools/convert_models.py`.

### Step 1: Set the compiler environment variables

```bash
# Neutron compiler for i.MX RT700 (npu64)
export CONVERTER_RT700_PATH="/path/to/neutron-compiler-rt700"
```

### Step 2: Convert the models

The exact commands run by `tools/convert_models.py` for this example's models are (i.MX RT700 / npu64):

```bash
neutron-compiler --input palm_detection_lite_int8.tflite \
                 --output palm_detection_lite_int8_npu64.tflite --target imxrt700
neutron-compiler --input hand_landmark_quant_int8.tflite \
                 --output hand_landmark_quant_int8_npu64.tflite --target imxrt700
neutron-compiler --input gesture_embedder1_i8_opt.tflite \
                 --output gesture_embedder1_i8_opt_npu64.tflite --target imxrt700
neutron-compiler --input canned_gesture_classifier_i8_opt.tflite \
                 --output canned_gesture_classifier_i8_opt_npu64.tflite --target imxrt700
```

Or run the helper script, which converts all MPP models and regenerates their headers:

```bash
python3 tools/convert_models.py
```

The blaze detector and hand landmark models have NPU (`_npu64`) and plain CPU variants selected by `APP_USE_NEUTRON64_MODEL`; the gesture embedder and classifier use their CPU headers directly.

### Step 3: Point the example to the new models

Update the matching `APP_TFLITE_*_DATA` / `APP_TFLITE_*_INFO` defines in the per-board `mpp_config.h` to reference the regenerated headers. If `AllocateTensors()` fails or you see a "Failed to resize buffer" message, increase `HAL_TFLM_TENSOR_ARENA_SIZE_KB`.

---

## Supported Boards

- [MIMXRT700-EVK](../../../_boards/mimxrt700evk/eiq_examples/mpp/board_readme.md)
- [FRDM-IMXRT700](../../../_boards/frdmimxrt700/eiq_examples/mpp/board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
