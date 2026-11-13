# MIMXRT2660-EVK MPP Board Support

⚠️ **AI Components Disclaimer**

The AI components are provided solely for demonstration, evaluation, and benchmarking purposes and are not designed, licensed, or authorized for production use, deployment, or reliance in any operational setting or safety-related environment. Any use beyond NXP's expressly defined intended purpose is undertaken entirely at the Licensee's own risk and responsibility, including all applicable regulatory, compliance, and liability obligations. Nothing herein shall be construed as a representation or warranty that the AI components are production-ready or suitable for use in real-world or regulated environments. The AI components may not be used to train, fine tune, adapt, or create derivative AI models, nor to extract or reuse model artefacts, except as expressly permitted for the stated demonstration purposes.

## Hardware requirements

- MIMXRT2660-EVK board (Cortex-M85, MIMXRT2663)
- Mini/micro USB cable
- Personal computer
- RK055MHD091A0 MIPI-DSI display (720x1280, portrait)
- OV5640 BTB (board-to-board) camera module

## Board settings

- Connect external power to the board as per the EVK getting-started guide.
- Connect the RK055MHD091A0 MIPI-DSI display to its BTB connector.
- Connect the OV5640 BTB camera module to its BTB connector.

## Prepare the Demo

1. Connect a USB cable between the host PC and the OpenSDA/MCU-Link USB port on the target board.
2. Open a serial terminal with the following settings:
   - 115200 baud rate
   - 8 data bits
   - No parity
   - One stop bit
   - No flow control
3. Build the project (see examples below).
4. Download the program to the target board using a flasher or debugger utility.
5. Press the reset button on the board to begin running the demo.

## Supported examples

| Example | Notes |
|---------|-------|
| static_image_persondetect_view | Person detection from static image (TFLite-Micro, Neutron NPU npu256) |
| camera_view | Basic camera preview (OV5640 + ISI/CSI2RX) |
| camera_persondetect_view | Person detection from live camera (TFLite-Micro, Neutron NPU npu256) |

## Build example

```bash
python3 ./build_mpp.py -b mimxrt2660evk -e camera_persondetect_view
```

## Device support

| Category | Devices |
|----------|---------|
| Camera | OV5640 (MIPI CSI-2 + ISI) |
| Display | RK055MHD091A0 (MIPI-DSI) |
| Graphics | NXP FlexGPU (VGLite, middleware.flexgpu) is the default backend; CPU (gfx_CPU) is available |
| Inference | TensorFlow Lite Micro + Neutron NPU (npu256 models) |

## Known limitations

- The FlexGPU buffer alignment values in `hal/hal_graphics_vglite.c` are inherited from the GC555 and are not verified against the FlexGPU documentation.
- The camera capture buffers are sized for 640x480 RGB565 and are allocated in non-cacheable PSRAM.
- Memory placement (cacheable vs non-cacheable PSRAM, buffer sizes) is not optimized.
- The FreeRTOS run-time-stats timer (STM, 1 MHz, 32-bit) wraps after about 71.5 minutes. It is only enabled when a test defines `configGENERATE_RUN_TIME_STATS=1`.
