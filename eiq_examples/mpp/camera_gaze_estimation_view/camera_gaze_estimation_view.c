/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * @brief This example application shows usage of MultiMedia Pipeline to build an iris
 * landmark / gaze estimation graph.
 *
 * The eye/iris analysis branch uses the TensorFlow-Lite Iris Landmark model. It decodes
 * 5 iris cardinal points and 4 eye-contour cardinal points from a cropped eye
 * region, and derives a MediaPipe-style gaze direction vector.
 *
 * Pipeline Architecture:
 *  2D camera -> [JPEG decoder] -> split into 2 branches:
 *
 * Branch 1 (Iris inference):
 *   -> background task: Iris Landmark detector (TFLite) -> null sink
 *
 * Display Branch (from camera source):
 *   -> [optional image converter] -> draw labeled rectangles and landmarks -> [optional rotate] -> display
 */


/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"
#include "string.h"
#include "stdbool.h"
#include "stdio.h"
#include "atomic.h"
#include "math.h"

/* NXP includes. */
#include "fsl_device_registers.h"
#include "fsl_debug_console.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "app.h"

/* MPP includes */
#include "mpp_api.h"
#include "mpp_config.h"

#include "hal_utils.h"  /* for search_mjpeg_frame */
#include "hal_log.h"


/* utility functions */
#include "utils.h"

/* on-screen text panel */
#include "draw_text.h"

#ifndef APP_STRIPE_MODE
#define APP_STRIPE_MODE 0
#endif

#ifndef PRINT_API_STATS
#define PRINT_API_STATS 0
#endif

#ifndef PRINT_MPP_STATS
#define PRINT_MPP_STATS 0
#endif

#ifndef PRINT_ELEM_STATS
#define PRINT_ELEM_STATS 0
#endif

#ifndef DISPLAY_TEXT
#define DISPLAY_TEXT 1
#endif


#ifndef USE_STATIC_VIDEO
#define USE_STATIC_VIDEO 0  /* Set to 1 to use video file instead of camera */
#endif


#if USE_STATIC_VIDEO
/*
 * Video file mode: there is no physical camera, so APP_CAMERA_NAME/WIDTH/
 * HEIGHT/FORMAT (unused in this mode) are aliased to the board's
 * APP_VIDEO_* macros, which describe the static video file's own geometry
 * and are kept distinct from APP_CAMERA_* on purpose.
 */
#define APP_CAMERA_NAME    APP_VIDEO_NAME
#define APP_CAMERA_WIDTH   APP_VIDEO_WIDTH
#define APP_CAMERA_HEIGHT  APP_VIDEO_HEIGHT
#define APP_CAMERA_FORMAT  APP_VIDEO_FORMAT

#define VIDEO_FILE_PATH   "/001.mjp"        /* path to video file on SD card (MJPEG) */
#define VIDEO_FILE_FORMAT APP_VIDEO_FORMAT
#define VIDEO_FILE_WIDTH  APP_VIDEO_WIDTH
#define VIDEO_FILE_HEIGHT APP_VIDEO_HEIGHT
#define VIDEO_FILE_LOOP   true          /* loop the video */
#define FILE_BUF_SIZE     (128 * 1024)

SDK_ALIGN(static uint8_t s_fileBuf[FILE_BUF_SIZE], HAL_JPEG_DEC_BUFF_ALIGN);
#endif

/* fallback camera fps if not defined by board mpp_config.h (e.g. Flexio path) */
#ifndef APP_CAMERA_FPS
#define APP_CAMERA_FPS 30
#endif

/* Tensorflow lite model data/info input (iris_landmark) */
#include APP_TFLITE_IRIS_LANDMARK_DATA
#include APP_TFLITE_IRIS_LANDMARK_INFO

#include "iris_landmark_output_postproc.h"


/*******************************************************************************
 * Definitions
 ******************************************************************************/

/* Derive APP_DISPLAY_LANDSCAPE_ROTATE enum from the integer set in mpp_config.h */
#if   (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 90)
#define APP_DISPLAY_LANDSCAPE_ROTATE  ROTATE_90
#elif (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 180)
#define APP_DISPLAY_LANDSCAPE_ROTATE  ROTATE_180
#elif (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 270)
#define APP_DISPLAY_LANDSCAPE_ROTATE  ROTATE_270
#else
#define APP_DISPLAY_LANDSCAPE_ROTATE  ROTATE_0
#endif

/*
 * SWAP_DIMS = 1 if source/display dims are reversed
 * SWAP_DIMS = 0 if source/display have the same orientation
 */
#ifdef APP_SKIP_CONVERT_FOR_DISPLAY
#define SWAP_DIMS 0
#else
#define SWAP_DIMS (((APP_DISPLAY_LANDSCAPE_ROTATE == ROTATE_90) || (APP_DISPLAY_LANDSCAPE_ROTATE == ROTATE_270)) ? 1 : 0)
#endif

/* display small and large dims */
#define DISPLAY_SMALL_DIM MIN(APP_DISPLAY_WIDTH, APP_DISPLAY_HEIGHT)
#define DISPLAY_LARGE_DIM MAX(APP_DISPLAY_WIDTH, APP_DISPLAY_HEIGHT)

/* View (camera) small and large dims */
#define VIEW_SMALL_DIM MIN(APP_CAMERA_WIDTH, APP_CAMERA_HEIGHT)
#define VIEW_LARGE_DIM MAX(APP_CAMERA_WIDTH, APP_CAMERA_HEIGHT)

/* if display_aspect_ratio > view_aspect_ratio */
#if (DISPLAY_LARGE_DIM * VIEW_SMALL_DIM > VIEW_LARGE_DIM * DISPLAY_SMALL_DIM)
#define SCALED_VIEW_WIDTH APP_DISPLAY_WIDTH
#define SCALED_VIEW_HEIGHT (APP_DISPLAY_WIDTH * APP_CAMERA_WIDTH / APP_CAMERA_HEIGHT )
#else /* if display_aspect_ratio < view_aspect_ratio */
#define SCALED_VIEW_WIDTH (APP_DISPLAY_HEIGHT * APP_CAMERA_HEIGHT / APP_CAMERA_WIDTH )
#define SCALED_VIEW_HEIGHT APP_DISPLAY_HEIGHT
#endif

/* label rect line width */
#define RECT_LINE_WIDTH 2

#define MODEL_ASPECT_RATIO   (1.0f * IRIS_LANDMARK_WIDTH / IRIS_LANDMARK_HEIGHT)
/* output is displayed in landscape mode */
#define DISPLAY_ASPECT_RATIO (1.0f * DISPLAY_LARGE_DIM / DISPLAY_SMALL_DIM)
/* camera aspect ratio */
#define CAMERA_ASPECT_RATIO  (1.0f * APP_CAMERA_WIDTH / APP_CAMERA_HEIGHT)


/*
 * The detection zone is a rectangle centered on the camera view. It has the same shape as the model input.
 * The rectangle dimensions are calculated based on the camera height and respecting the model aspect ratio
 * The detection zone width and height depend on the camera_aspect_ratio compared to the model_aspect_ratio:
 * if the camera_aspect_ratio >= model_aspect_ratio then :
 *                  (width, height) = (camera_height * model_aspect_ratio, camera_height)
 * if the camera_aspect_ratio < model_aspect_ratio then :
 *                  (width, height) = (camera_height, camera_height / model_aspect_ratio)
 */
#define DETECTION_ZONE_RECT_HEIGHT ((CAMERA_ASPECT_RATIO >= MODEL_ASPECT_RATIO) ? \
        APP_CAMERA_HEIGHT : (APP_CAMERA_HEIGHT / MODEL_ASPECT_RATIO))
#define DETECTION_ZONE_RECT_WIDTH  ((CAMERA_ASPECT_RATIO >= MODEL_ASPECT_RATIO) ? \
        (APP_CAMERA_HEIGHT * MODEL_ASPECT_RATIO) : APP_CAMERA_HEIGHT)

/* detection zone top/left offsets */
#define DETECTION_ZONE_RECT_TOP  (APP_CAMERA_HEIGHT - DETECTION_ZONE_RECT_HEIGHT)/2
#define DETECTION_ZONE_RECT_LEFT (APP_CAMERA_WIDTH - DETECTION_ZONE_RECT_WIDTH)/2

/*
 * Crop parameters are the same as the DETECTION_ZONE parameters.
 * They define the region of interest from the camera frame that will be fed to the model.
 * Because the labeled rectangles are added before upscaling and other operations needed
 * for display, it is safe to assume that the crop parameters have the same values as the
 * detection zone parameters.
 */
#define CROP_SIZE_TOP       DETECTION_ZONE_RECT_HEIGHT
#define CROP_SIZE_LEFT      DETECTION_ZONE_RECT_WIDTH
#define CROP_TOP            DETECTION_ZONE_RECT_TOP
#define CROP_LEFT           DETECTION_ZONE_RECT_LEFT

#define OUTPUT_PRINT_PERIOD_MS 1000

static const char s_display_name[] = APP_DISPLAY_NAME;
static const char s_camera_name[] =  APP_CAMERA_NAME;

/** Default priority for application tasks.
   Tasks created by the application have a lower priority than pipeline tasks by default.
   Pipeline_task_max_prio in mpp_api_params_t structure should be adjusted with other application tasks.*/
#define APP_DEFAULT_PRIO        1

/* labels[0] = detection zone box */
#define MAX_LABEL_RECTS         1

/* number of iris landmarks decoded (kept for printing on console) */
#define NUM_IRIS_LANDMARKS IRIS_LANDMARK_NUM_IRIS_LANDMARKS

#define MAX_LABEL_LANDMK        5
#define IRIS_CENTER_LANDMK_IDX  0
#define EYE_LANDMK_BASE_IDX     1
#define NUM_EYE_LANDMK_DECODED  IRIS_LANDMARK_NUM_EYE_LANDMARKS_DECODED
/* iris center landmark point size, in view pixels */
#define IRIS_CENTER_LANDMK_SIZE 2
/* eye cardinal landmark point size, in view pixels */
#define EYE_LANDMK_SIZE         5


/*
 * Gaze vector visualization: drawn as a single arrow (shaft + arrowhead)
 */
#define MAX_LABEL_ARROWS             1
#define GAZE_VECTOR_ARROW_IDX        0
#define GAZE_VECTOR_LENGTH           90.0f  /* length of gaze vector in view pixels */
#define GAZE_VECTOR_LINE_WIDTH       8     /* arrow line thickness, in view pixels */

/* Landscape output text panel dimensions derived from display/view geometry.
 * Same approach as camera_gesture_recognition_view: the text panel fills the
 * strip of the landscape output not covered by the (aspect-preserved) camera
 * view, showing the live pupil/iris coordinates and inference timing. */
#define PANEL_DIM  (DISPLAY_LARGE_DIM - DISPLAY_SMALL_DIM * VIEW_LARGE_DIM / VIEW_SMALL_DIM)

#define TEXT_WIDTH  PANEL_DIM
#define TEXT_HEIGHT DISPLAY_SMALL_DIM
#define TEXT_BPP    (2)

/*
 * Canvas-space dest_area positions for the text panel image, and the camera
 * input_area, depending on the display rotation. Rotation mapping
 * conventions (CCW positive), same as camera_gesture_recognition_view:
 *   ROTATE_0:   canvas == output (identity)
 *   ROTATE_90:  output(ox,oy) = (canvas_y,  SMALL-1-canvas_x)
 *   ROTATE_180: output(ox,oy) = (LARGE-1-canvas_x, SMALL-1-canvas_y)
 *   ROTATE_270: output(ox,oy) = (LARGE-1-canvas_y, canvas_x)
 */
#if (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 0)
#define TEXT_LEFT_POS     (DISPLAY_LARGE_DIM - PANEL_DIM)
#define TEXT_TOP_POS      (0)
#define TEXT_RIGHT_POS    (DISPLAY_LARGE_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_SMALL_DIM - 1)
#define COMPOSE_INPUT_AREA_LEFT   (0)
#define COMPOSE_INPUT_AREA_TOP    (0)
#define COMPOSE_INPUT_AREA_RIGHT  (DISPLAY_LARGE_DIM - PANEL_DIM - 1)
#define COMPOSE_INPUT_AREA_BOTTOM (DISPLAY_SMALL_DIM - 1)
#elif (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 180)
#define TEXT_LEFT_POS     (0)
#define TEXT_TOP_POS      (0)
#define TEXT_RIGHT_POS    (PANEL_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_SMALL_DIM - 1)
#define COMPOSE_INPUT_AREA_LEFT   (PANEL_DIM)
#define COMPOSE_INPUT_AREA_TOP    (0)
#define COMPOSE_INPUT_AREA_RIGHT  (DISPLAY_LARGE_DIM - 1)
#define COMPOSE_INPUT_AREA_BOTTOM (DISPLAY_SMALL_DIM - 1)
#elif (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 90)
#define TEXT_LEFT_POS     (0)
#define TEXT_TOP_POS      (DISPLAY_LARGE_DIM - PANEL_DIM)
#define TEXT_RIGHT_POS    (DISPLAY_SMALL_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_LARGE_DIM - 1)
#define COMPOSE_INPUT_AREA_LEFT   (0)
#define COMPOSE_INPUT_AREA_TOP    (0)
#define COMPOSE_INPUT_AREA_RIGHT  (DISPLAY_SMALL_DIM - 1)
#define COMPOSE_INPUT_AREA_BOTTOM (DISPLAY_LARGE_DIM - PANEL_DIM - 1)
#else /* ROTATE_270 */
#define TEXT_LEFT_POS     (0)
#define TEXT_TOP_POS      (0)
#define TEXT_RIGHT_POS    (DISPLAY_SMALL_DIM - 1)
#define TEXT_BOTTOM_POS   (PANEL_DIM - 1)
#define COMPOSE_INPUT_AREA_LEFT   (0)
#define COMPOSE_INPUT_AREA_TOP    (PANEL_DIM)
#define COMPOSE_INPUT_AREA_RIGHT  (DISPLAY_SMALL_DIM - 1)
#define COMPOSE_INPUT_AREA_BOTTOM (DISPLAY_LARGE_DIM - 1)
#endif

/* text panel image index in the compose element's image_list */
#define COMPOSE_TEXT_INDEX   0
#define COMPOSE_MAX_IMAGES   1

/* text panel content: live pupil/iris coordinates, gaze label and inference timing */
typedef struct {
    bool has_iris;
    int center_x;
    int center_y;
    int radius;
    int inference_time_ms;
    bool has_gaze;
    float gaze_x;
    float gaze_y;
    float gaze_magnitude;
    char gaze_label[IRIS_CLASSIFIER_MAX_LABEL_LENGTH];
} text_info_t;

typedef struct {
    int center_x_start_x;
    int center_x_stop_x;
    int center_y_start_x;
    int center_y_stop_x;
    int radius_start_x;
    int radius_stop_x;
    int inf_time_start_x;
    int inf_time_stop_x;
    int gaze_x_start_x;
    int gaze_x_stop_x;
    int gaze_label_start_x;
    int gaze_label_stop_x;
} text_position_t;


typedef struct _user_data_t {
    int inference_frame_num;
    mpp_t mp;
    mpp_elem_handle_t labrect_elem;
    uint32_t accessing; /* boolean protecting access */
    uint32_t iris_ldmk_inference_time_ms;
    iris_data iris;
    eye_data eye;
    gaze_vector_t gaze;
    mpp_labeled_rect_t labels[MAX_LABEL_RECTS];
    mpp_landmark_t landmarks[MAX_LABEL_LANDMK];
    mpp_arrow_t arrows[MAX_LABEL_ARROWS];
} user_data_t;

/*******************************************************************************
 * Variables
 ******************************************************************************/
static text_position_t text_position = {0};
static text_context_t  text_ctx = {0};
static uint8_t g_text_img[TEXT_WIDTH*TEXT_HEIGHT*TEXT_BPP] __attribute__((aligned(64)));



/*******************************************************************************
 * Prototypes

 ******************************************************************************/
static void app_task(void *params);
int mpp_event_listener(mpp_t mpp, mpp_evt_t evt, void *evt_data, void *user_data_ptr);
void HAL_DCACHE_CleanByRange(uint32_t addr, uint32_t size);

/*******************************************************************************
 * Code
 ******************************************************************************/
 /*!
 * @brief drawing of text by cpu into a buffer.
 */
static void init_text_area(void* buf, uint32_t size, text_info_t* text)
{
    int start_y_middle = get_font_height()/2 + 2;
    int row_indentation = get_font_width()/2;
    int x_pos = 0;

    memset(buf, 0, size);
    init_text_buf(&text_ctx, buf, size, TEXT_WIDTH, TEXT_HEIGHT, TEXT_WIDTH);

    draw_text_line(&text_ctx, "GAZE DEMO", row_indentation, start_y_middle);
    start_y_middle += 2 * get_font_height();

    /* Pupil horizontal position */
    draw_text_line(&text_ctx, "Pupil X:", row_indentation, start_y_middle);
    start_y_middle += get_font_height();
    x_pos = draw_text_line(&text_ctx, "    ", row_indentation, start_y_middle);
    text_position.center_x_start_x = x_pos;
    text_position.center_x_stop_x = x_pos;

    /* Pupil vertical position */
    start_y_middle += get_font_height();
    draw_text_line(&text_ctx, "Pupil Y:", row_indentation, start_y_middle);
    start_y_middle += get_font_height();
    x_pos = draw_text_line(&text_ctx, "    ", row_indentation, start_y_middle);
    text_position.center_y_start_x = x_pos;
    text_position.center_y_stop_x = x_pos;

    /* Gaze label (e.g. "Up left", "Center") */
    start_y_middle += get_font_height();
    draw_text_line(&text_ctx, "Gaze label:", row_indentation, start_y_middle);
    start_y_middle += get_font_height();
    x_pos = draw_text_line(&text_ctx, "    ", row_indentation, start_y_middle);
    text_position.gaze_label_start_x = x_pos;
    text_position.gaze_label_stop_x = x_pos;

    /* Inference time */

    start_y_middle += get_font_height();
    draw_text_line(&text_ctx, "Inf time:", row_indentation, start_y_middle);
    start_y_middle += get_font_height();
    x_pos = draw_text_line(&text_ctx, "    ", row_indentation, start_y_middle);
    text_position.inf_time_start_x = x_pos;
    text_position.inf_time_stop_x = x_pos;

    /* make sure all data are pushed to the memory */
    HAL_DCACHE_CleanByRange((uint32_t)buf, size);
}

/*
 * Update the text panel (pupil/iris coordinates).
 */
static void draw_text_area(text_info_t* text)
{
    int start_y_middle = get_font_height()/2 + 2;
    char tmp[32];
    int x_start, clear_width;

    start_y_middle += 2 * get_font_height();

    /* Pupil X */
    start_y_middle += get_font_height();
    memset(tmp, 0, sizeof(tmp));
    if (text->has_iris)
        snprintf(tmp, sizeof(tmp), "%d px", text->center_x);
    else
        snprintf(tmp, sizeof(tmp), "---");
    x_start = text_position.center_x_start_x;
    clear_width = text_position.center_x_stop_x - text_position.center_x_start_x;
    clear_text_line(&text_ctx, x_start, start_y_middle, clear_width);
    text_position.center_x_stop_x = draw_text_line(&text_ctx, tmp, x_start, start_y_middle);

    /* Pupil Y */
    start_y_middle += 2 * get_font_height();
    memset(tmp, 0, sizeof(tmp));
    if (text->has_iris)
        snprintf(tmp, sizeof(tmp), "%d px", text->center_y);
    else
        snprintf(tmp, sizeof(tmp), "---");
    x_start = text_position.center_y_start_x;
    clear_width = text_position.center_y_stop_x - text_position.center_y_start_x;
    clear_text_line(&text_ctx, x_start, start_y_middle, clear_width);
    text_position.center_y_stop_x = draw_text_line(&text_ctx, tmp, x_start, start_y_middle);

    /* Gaze label (e.g. "Up left", "Center") */
    start_y_middle += 2 * get_font_height();
    memset(tmp, 0, sizeof(tmp));
    if (text->has_gaze)
        snprintf(tmp, sizeof(tmp), "%s", text->gaze_label);
    else
        snprintf(tmp, sizeof(tmp), "---");
    x_start = text_position.gaze_label_start_x;
    clear_width = text_position.gaze_label_stop_x - text_position.gaze_label_start_x;
    clear_text_line(&text_ctx, x_start, start_y_middle, clear_width);
    text_position.gaze_label_stop_x = draw_text_line(&text_ctx, tmp, x_start, start_y_middle);

    /* Inference time */
    start_y_middle += 2 * get_font_height();
    memset(tmp, 0, sizeof(tmp));
    snprintf(tmp, sizeof(tmp), "%dms", text->inference_time_ms);

    x_start = text_position.inf_time_start_x;
    clear_width = text_position.inf_time_stop_x - text_position.inf_time_start_x;
    clear_text_line(&text_ctx, x_start, start_y_middle, clear_width);
    text_position.inf_time_stop_x = draw_text_line(&text_ctx, tmp, x_start, start_y_middle);

    /* make sure all data are pushed to the memory */
    HAL_DCACHE_CleanByRange((uint32_t) text_ctx.fb, text_ctx.size);
}

/* Application entry point. */
int main()
{
    BaseType_t ret;
    TaskHandle_t handle = NULL;

    /* Init board hardware. */
    BOARD_Init();

    ret = xTaskCreate(
          app_task,
          "app_task",
          configMINIMAL_STACK_SIZE + 1000,
          NULL,
          APP_DEFAULT_PRIO,
          &handle);

    if (pdPASS != ret)
    {
        MPP_LOGE("Failed to create app_task task");
        while (1);
    }

    vTaskStartScheduler();
    for (;;)
        vTaskSuspend(NULL);
    return 0;
}

static void app_task(void *params)
{
    int ret;
    bool stripe_mode = (APP_STRIPE_MODE > 0) ? true : false;

    MPP_LOG("[%s]", mpp_get_version());
    MPP_LOG("Inference Engine: TensorFlow-Lite Micro");


#if USE_STATIC_VIDEO
    MPP_LOG("Video Source: File (%s), %dx%d", VIDEO_FILE_PATH, VIDEO_FILE_WIDTH, VIDEO_FILE_HEIGHT);
#else
    MPP_LOG("Video Source: Camera (%s), %dx%d", s_camera_name, APP_CAMERA_WIDTH, APP_CAMERA_HEIGHT);
#endif

    /* init API */
    mpp_api_params_t api_param = {0};
    static mpp_stats_t api_stats = {0};
#if ((defined APP_RC_CYCLE_INC) && (defined APP_RC_CYCLE_MIN))
    api_param.rc_cycle_inc = APP_RC_CYCLE_INC;
    api_param.rc_cycle_min = APP_RC_CYCLE_MIN;
#endif
    api_param.stats = &api_stats;
    ret = mpp_api_init(&api_param);
    if (ret)
        goto err;



#if USE_STATIC_VIDEO
    /* Initialize storage (SD card + filesystem) for video file */
    ret = mpp_storage_init();
    if (ret == MPP_SUCCESS)
    {
        uint64_t free_space, total_space;
        ret = mpp_storage_get_free_space(&free_space, &total_space);
        if (ret == MPP_SUCCESS)
        {
            uint32_t free_mb = (uint32_t)(free_space >> 20);
            uint32_t total_mb = (uint32_t)(total_space >> 20);
            MPP_LOG("SD Card - Free: %u MB, Total: %u MB", free_mb, total_mb);
        }
    }
    else
    {
        MPP_LOGE("SD Card initialization failed");
        goto err;
    }
#endif

    mpp_t mp;
    mpp_params_t mpp_params;
    static mpp_stats_t mpp_stats = {0};
    static user_data_t user_data = {0};
    memset(&mpp_params, 0, sizeof(mpp_params));
    mpp_params.evt_callback_f = &mpp_event_listener;
    mpp_params.mask = MPP_EVENT_ALL;
    mpp_params.cb_userdata = &user_data;
    mpp_params.exec_flag = MPP_EXEC_RC;
    mpp_params.stats = &mpp_stats;

    mp = mpp_create(&mpp_params, &ret);
    if (mp == MPP_INVALID)
        goto err;

#if USE_STATIC_VIDEO
    /* Add video file source element (file geometry: VIDEO_FILE_WIDTH/HEIGHT/FORMAT) */
    mpp_filesrc_params_t filesrc_params;
    memset(&filesrc_params, 0, sizeof(mpp_filesrc_params_t));
    filesrc_params.filepath = VIDEO_FILE_PATH;
    filesrc_params.file_buffer_size = FILE_BUF_SIZE;
    filesrc_params.loop = VIDEO_FILE_LOOP;
    filesrc_params.width = VIDEO_FILE_WIDTH;
    filesrc_params.height = VIDEO_FILE_HEIGHT;
    filesrc_params.format = VIDEO_FILE_FORMAT;

    /* select slice search function matching the file format */
    if (VIDEO_FILE_FORMAT == MPP_PIXEL_JPEG)
        filesrc_params.slice_search_func = search_jpeg_frame;
    else
        filesrc_params.slice_search_func = search_h264_frame;

    ret = mpp_filesrc_add(mp, &filesrc_params, s_fileBuf, NULL);
    if (ret) {
        MPP_LOGE("Failed to add video file source");
        goto err;
    }

    /* add matching decoder for the file format */
    if (VIDEO_FILE_FORMAT == MPP_PIXEL_JPEG)
    {
        mpp_element_params_t elem_params_decoder;
        memset(&elem_params_decoder, 0, sizeof(mpp_element_params_t));
#ifdef APP_DECODE_BACKEND_NAME
        elem_params_decoder.decode.dev_name = APP_DECODE_BACKEND_NAME;
#else
        elem_params_decoder.decode.dev_name = NULL;
#endif
        elem_params_decoder.decode.width = VIDEO_FILE_WIDTH;
        elem_params_decoder.decode.height = VIDEO_FILE_HEIGHT;
        elem_params_decoder.decode.out_format = MPP_PIXEL_YUYV;

        ret = mpp_element_add(mp, MPP_ELEMENT_IMG_DECODE, &elem_params_decoder, NULL);
        if (ret) {
            MPP_LOGE("Failed to add JPEG decoder");
            goto err;
        }
    }
    else if (VIDEO_FILE_FORMAT == MPP_PIXEL_YUV420P)
    {
        mpp_element_params_t vdec_elem_params;
        memset(&vdec_elem_params, 0, sizeof(mpp_element_params_t));
        vdec_elem_params.decode.width = VIDEO_FILE_WIDTH;
        vdec_elem_params.decode.height = VIDEO_FILE_HEIGHT;
        vdec_elem_params.decode.out_format = MPP_PIXEL_YUV420P;

        ret = mpp_element_add(mp, MPP_ELEMENT_VIDEO_DECODE, &vdec_elem_params, NULL);
        if (ret) {
            MPP_LOGE("Failed to add H.264 decoder");
            goto err;
        }
    }

#else
    /* Add camera element (NIR/IR USB camera, frames delivered as JPEG) */
    mpp_camera_params_t cam_params;
    memset(&cam_params, 0, sizeof(cam_params));
    cam_params.height = APP_CAMERA_HEIGHT;
    cam_params.width  = APP_CAMERA_WIDTH;
    cam_params.format = APP_CAMERA_FORMAT;
    cam_params.fps    = APP_CAMERA_FPS;
    cam_params.stripe = stripe_mode;
#ifdef USE_USB_CAMERA
    cam_params.in_advance_enqueue = true;
#endif
    ret = mpp_camera_add(mp, s_camera_name, &cam_params, NULL);
    if (ret) {
        MPP_LOGE("Failed to add camera %s", s_camera_name);
        goto err;
    }

    /* Add JPEG decoder if the camera delivers compressed frames. */
    static mpp_stats_t decoder_stats = {0};
    if (APP_CAMERA_FORMAT == MPP_PIXEL_JPEG)
    {
        mpp_element_params_t elem_params_decoder;
        memset(&elem_params_decoder, 0, sizeof(mpp_element_params_t));
#ifdef APP_DECODE_BACKEND_NAME
        elem_params_decoder.decode.dev_name = APP_DECODE_BACKEND_NAME;
#else
        elem_params_decoder.decode.dev_name = NULL;
#endif
        elem_params_decoder.decode.width = APP_CAMERA_WIDTH;
        elem_params_decoder.decode.height = APP_CAMERA_HEIGHT;
        elem_params_decoder.decode.out_format = MPP_PIXEL_YUYV;
        elem_params_decoder.stats = &decoder_stats;

        ret = mpp_element_add(mp, MPP_ELEMENT_IMG_DECODE, &elem_params_decoder, NULL);
        if (ret) {
            MPP_LOGE("Failed to add element DECODE");
            goto err;
        }
        else {
            MPP_LOG("Added HW jpeg decoder to the branch mp !");
        }
    }
#endif

    /* split the pipeline into 2 branches */
    mpp_t mp_split;
    static mpp_stats_t mpp_split_stats = {0};
    mpp_params.exec_flag = MPP_EXEC_RC;
    mpp_params.stats = &mpp_split_stats;

    ret = mpp_split(mp, 1, &mpp_params, &mp_split);
    if (ret) {
        MPP_LOGE("Failed to split pipeline");
        goto err;
    }

    /* INFERENCE BRANCH: crop detection zone + scale + color convert */
    mpp_element_params_t elem_params;
    memset(&elem_params, 0, sizeof(elem_params));
    static mpp_stats_t convert_stats = {0};
#ifdef APP_GFX_BACKEND_NAME
    elem_params.convert.dev_name = APP_GFX_BACKEND_NAME;
#else
    elem_params.convert.dev_name = NULL;
#endif
    elem_params.convert.out_buf.width  = IRIS_LANDMARK_WIDTH;
    elem_params.convert.out_buf.height = IRIS_LANDMARK_HEIGHT;
    elem_params.convert.pixel_format = IRIS_LANDMARK_PIXEL_FORMAT;
    elem_params.convert.ops = MPP_CONVERT_COLOR;
    elem_params.convert.crop.top    = CROP_TOP;
    elem_params.convert.crop.bottom = CROP_TOP + CROP_SIZE_TOP - 1;
    elem_params.convert.crop.left   = CROP_LEFT;
    elem_params.convert.crop.right  = CROP_LEFT + CROP_SIZE_LEFT - 1;
    elem_params.convert.ops |= MPP_CONVERT_CROP;
    elem_params.convert.scale.width  = IRIS_LANDMARK_WIDTH;
    elem_params.convert.scale.height = IRIS_LANDMARK_HEIGHT;
    elem_params.convert.ops |= MPP_CONVERT_SCALE;
#ifndef APP_SKIP_CONVERT_FOR_DISPLAY
    elem_params.convert.flip = APP_SRC_DISPLAY_FLIP;
    elem_params.convert.ops |= MPP_CONVERT_ROTATE;
#endif
    elem_params.convert.stripe_in  = stripe_mode;
    elem_params.convert.stripe_out = false; /* model takes full frames */
    elem_params.stats = &convert_stats;


    ret = mpp_element_add(mp_split, MPP_ELEMENT_CONVERT, &elem_params, NULL);
    if (ret) {
        MPP_LOGE("Failed to add element CONVERT (inference)");
        goto err;
    }

    /* Create a background mpp (preemptable branch) */
    mpp_t mp_bg;
    static mpp_stats_t mpp_stats_bg = {0};
    mpp_params.exec_flag = MPP_EXEC_PREEMPT;
    mpp_params.stats = &mpp_stats_bg;

    ret = mpp_background(mp_split, &mpp_params, &mp_bg);
    if (ret) {
        MPP_LOGE("Failed to create background pipeline");
        goto err;
    }

    /* configure inference element*/
    mpp_element_params_t iris_landmark_params;
    memset(&iris_landmark_params, 0, sizeof(mpp_element_params_t));

    static mpp_stats_t iris_landmark_stats = {0};
    iris_landmark_params.ml_inference.model_data = iris_landmark_data;
    iris_landmark_params.ml_inference.model_size = iris_landmark_data_len;
    iris_landmark_params.ml_inference.tensor_order = MPP_TENSOR_ORDER_NHWC;
    iris_landmark_params.ml_inference.model_input_mean = IRIS_LANDMARK_INPUT_MEAN;
    iris_landmark_params.ml_inference.model_input_std = IRIS_LANDMARK_INPUT_STD;
    iris_landmark_params.ml_inference.type = MPP_INFERENCE_TYPE_TFLITE;
    iris_landmark_params.ml_inference.inference_params.num_inputs = 1;
    iris_landmark_params.ml_inference.inference_params.num_outputs = 2;
    iris_landmark_params.stats = &iris_landmark_stats;

    ret = mpp_element_add(mp_bg, MPP_ELEMENT_INFERENCE, &iris_landmark_params, NULL);

    if (ret) {
        MPP_LOGE("Failed to add element MPP_ELEMENT_INFERENCE");
        goto err;
    }

    /* close the inference branch with a null sink */
    ret = mpp_nullsink_add(mp_bg);
    if (ret) {
        MPP_LOGE("Failed to add NULL sink");
        goto err;
    }

#ifndef APP_SKIP_CONVERT_FOR_DISPLAY
    memset(&elem_params, 0, sizeof(elem_params));
    static mpp_stats_t convert_display_stats = {0};
#ifdef APP_GFX_BACKEND_NAME
    elem_params.convert.dev_name = APP_GFX_BACKEND_NAME;
#else
    elem_params.convert.dev_name = NULL;
#endif
    elem_params.convert.out_buf.width  = APP_CAMERA_WIDTH;
    elem_params.convert.out_buf.height = APP_CAMERA_HEIGHT;
    elem_params.convert.pixel_format = APP_DISPLAY_FORMAT;
    elem_params.convert.ops = MPP_CONVERT_COLOR;
    elem_params.convert.flip = APP_SRC_DISPLAY_FLIP;
    elem_params.convert.ops |= MPP_CONVERT_ROTATE;
    elem_params.stats = &convert_display_stats;

    ret = mpp_element_add(mp, MPP_ELEMENT_CONVERT, &elem_params, NULL);
    if (ret) {
        MPP_LOGE("Failed to add element CONVERT (display)");
        goto err;
    }
#endif

/* LABELS ELEMENT: draw landmarks and detection zone */
    memset(&elem_params, 0, sizeof(elem_params));
    memset(&user_data.labels, 0, sizeof(user_data.labels));
    static mpp_stats_t labels_stats = {0};

    elem_params.labels.max_rect = MAX_LABEL_RECTS;
    elem_params.labels.detected_rect = 1;
    elem_params.labels.rectangles = user_data.labels;
    elem_params.labels.max_landmk = MAX_LABEL_LANDMK;
    elem_params.labels.detected_landmk = 0;
    elem_params.labels.landmarks = user_data.landmarks;
    elem_params.labels.max_arrow = MAX_LABEL_ARROWS;
    elem_params.labels.detected_arrow = 0;
    elem_params.labels.arrows = user_data.arrows;

    /* add detection zone box */
    user_data.labels[0].top    = DETECTION_ZONE_RECT_TOP;
    user_data.labels[0].left   = DETECTION_ZONE_RECT_LEFT;
    user_data.labels[0].bottom = DETECTION_ZONE_RECT_TOP + DETECTION_ZONE_RECT_HEIGHT;
    user_data.labels[0].right  = DETECTION_ZONE_RECT_LEFT + DETECTION_ZONE_RECT_WIDTH;
    user_data.labels[0].line_width = RECT_LINE_WIDTH;
    user_data.labels[0].line_color.rgb.G = 0xff;

    elem_params.stats = &labels_stats;


    ret = mpp_element_add(mp, MPP_ELEMENT_LABELED_RECTANGLE, &elem_params, &user_data.labrect_elem);
    if (ret) {
        MPP_LOGE("Failed to add element LABELED_RECTANGLE (0x%x)", ret);
        goto err;
    }
    user_data.mp = mp;

#if !DISPLAY_TEXT
#ifndef APP_SKIP_CONVERT_FOR_DISPLAY
    static mpp_stats_t rotate_stats = {0};
    if (APP_DISPLAY_LANDSCAPE_ROTATE != ROTATE_0) {
        memset(&elem_params, 0, sizeof(elem_params));
#ifdef APP_GFX_ROTATE_BACKEND_NAME
        elem_params.convert.dev_name = APP_GFX_ROTATE_BACKEND_NAME;
#endif
        elem_params.convert.out_buf.width  = APP_DISPLAY_WIDTH;
        elem_params.convert.out_buf.height = APP_DISPLAY_HEIGHT;
        elem_params.convert.angle = APP_DISPLAY_LANDSCAPE_ROTATE;
        elem_params.convert.ops = MPP_CONVERT_ROTATE;
#ifdef SCALED_VIEW
        elem_params.convert.scale.width  = SCALED_VIEW_WIDTH;
        elem_params.convert.scale.height = SCALED_VIEW_HEIGHT;
        elem_params.convert.ops |= MPP_CONVERT_SCALE;
#endif
        elem_params.stats = &rotate_stats;
        ret = mpp_element_add(mp, MPP_ELEMENT_CONVERT, &elem_params, NULL);
        if (ret) {
            MPP_LOGE("Failed to add element CONVERT (rotate)");
            goto err;
        }
    }
#endif
#else
    static text_info_t txt_info = {0};
    static mpp_stats_t compose_stats = {0};
    mpp_element_params_t elem_params_compose;
    memset(&elem_params_compose, 0, sizeof(mpp_element_params_t));
    elem_params_compose.stats = &compose_stats;

    init_text_area(g_text_img, sizeof(g_text_img), &txt_info);

    elem_params_compose.compose.out_angle = APP_DISPLAY_LANDSCAPE_ROTATE;
    elem_params_compose.compose.out_flip = FLIP_NONE;
    elem_params_compose.compose.out_format = APP_DISPLAY_FORMAT;
    elem_params_compose.compose.out_width = APP_DISPLAY_WIDTH;
    elem_params_compose.compose.out_height = APP_DISPLAY_HEIGHT;
    elem_params_compose.compose.nb_images = COMPOSE_MAX_IMAGES;

    static mpp_img_compose_param_t compose_images[COMPOSE_MAX_IMAGES];
    memset(compose_images, 0, sizeof(compose_images));
    elem_params_compose.compose.image_list = compose_images;

    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].width = TEXT_WIDTH;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].height = TEXT_HEIGHT;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].format = MPP_PIXEL_RGB565;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].buffer = g_text_img;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].dest_area.left   = TEXT_LEFT_POS;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].dest_area.top    = TEXT_TOP_POS;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].dest_area.right  = TEXT_RIGHT_POS;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].dest_area.bottom = TEXT_BOTTOM_POS;

    elem_params_compose.compose.input_area.left   = COMPOSE_INPUT_AREA_LEFT;
    elem_params_compose.compose.input_area.top    = COMPOSE_INPUT_AREA_TOP;
    elem_params_compose.compose.input_area.right  = COMPOSE_INPUT_AREA_RIGHT;
    elem_params_compose.compose.input_area.bottom = COMPOSE_INPUT_AREA_BOTTOM;

    ret = mpp_element_add(mp, MPP_ELEMENT_IMG_COMPOSE, &elem_params_compose, NULL);
    if (ret) {
        MPP_LOGE("Failed to add element IMG_COMPOSE (0x%x)", ret);
        goto err;
    }
#endif

    /* Add display element */
    mpp_display_params_t disp_params;
    memset(&disp_params, 0, sizeof(disp_params));
    disp_params.format = APP_DISPLAY_FORMAT;
    disp_params.width  = APP_DISPLAY_WIDTH;
    disp_params.height = APP_DISPLAY_HEIGHT;
    disp_params.stripe = stripe_mode;
#ifdef APP_SKIP_CONVERT_FOR_DISPLAY
    disp_params.rotate = APP_DISPLAY_LANDSCAPE_ROTATE;
#endif
    ret = mpp_display_add(mp, s_display_name, &disp_params);
    if (ret) {
        MPP_LOGE("Failed to add display %s", s_display_name);
        goto err;
    }

    mpp_stats_enable(MPP_STATS_GRP_API);
    mpp_stats_enable(MPP_STATS_GRP_MPP);
    mpp_stats_enable(MPP_STATS_GRP_ELEMENT);

    /* start preemptable pipeline branch (iris landmark inference) */
    ret = mpp_start(mp_bg, 0, false);
    if (ret) {
        MPP_LOGE("Failed to start preempt-able pipeline branch");
        goto err;
    }
    /* start secondary pipeline branch (inference conversion) */
    ret = mpp_start(mp_split, 0, false);
    if (ret) {
        MPP_LOGE("Failed to start secondary pipeline branch");
        goto err;
    }
    /* start main pipeline branch (display) */
    ret = mpp_start(mp, 1, false);
    if (ret) {
        MPP_LOGE("Failed to start main pipeline branch");
        goto err;
    }

    TickType_t xLastWakeTime;
    const TickType_t xFrequency = OUTPUT_PRINT_PERIOD_MS / portTICK_PERIOD_MS;
    xLastWakeTime = xTaskGetTickCount();
    uint32_t last_inf_frame_num = user_data.inference_frame_num;
    for (;;) {
        xTaskDelayUntil(&xLastWakeTime, xFrequency);
        if (Atomic_CompareAndSwap_u32(&user_data.accessing, 1, 0) == ATOMIC_COMPARE_AND_SWAP_SUCCESS) {
            if (last_inf_frame_num != user_data.inference_frame_num) {
                MPP_LOG("============================================================");
                MPP_LOG("iris landmark inference time %u (ms)", user_data.iris_ldmk_inference_time_ms);
                MPP_LOG("iris landmark : center x=%d, y=%d, radius=%d px",
                       (int16_t)user_data.iris.center_x,
                       (int16_t)user_data.iris.center_y,
                       (int16_t)user_data.iris.radius);
                for (int j = 0; j < NUM_IRIS_LANDMARKS; j++) {
                    MPP_LOG("\tiris landmark %d: x=%d, y=%d", j,
                           (int16_t)user_data.iris.landmarks[j].x,
                           (int16_t)user_data.iris.landmarks[j].y);
                }

                MPP_LOG("---------------------------------------");
                for (int j = 0; j < NUM_EYE_LANDMK_DECODED; j++) {
                    MPP_LOG("\teye landmark %d: x=%d, y=%d", j,
                           (int16_t)user_data.eye.landmarks[j].x,
                           (int16_t)user_data.eye.landmarks[j].y);
                }

                MPP_LOG("---------------------------------------");
                MPP_LOG("gaze vector: direction_x=%.2f, direction_y=%.2f, magnitude=%.2f",
                       user_data.gaze.direction_x,
                       user_data.gaze.direction_y,
                       user_data.gaze.magnitude);

#if DISPLAY_TEXT
                txt_info.has_iris = user_data.iris.has_iris;
                txt_info.center_x = (int16_t)user_data.iris.center_x;
                txt_info.center_y = (int16_t)user_data.iris.center_y;
                txt_info.inference_time_ms = (int)user_data.iris_ldmk_inference_time_ms;
                txt_info.has_gaze = user_data.gaze.has_gaze;
                txt_info.gaze_x = (int16_t)user_data.gaze.direction_x;
                txt_info.gaze_y = (int16_t)user_data.gaze.direction_y;
                snprintf(txt_info.gaze_label, sizeof(txt_info.gaze_label), "%s", user_data.gaze.iris);
                draw_text_area(&txt_info);
#endif
                last_inf_frame_num = user_data.inference_frame_num;
            }

            __atomic_store_n(&user_data.accessing, 0, __ATOMIC_SEQ_CST);
        }

#if PRINT_API_STATS
        mpp_stats_disable(MPP_STATS_GRP_API);
        MPP_LOG("=== API Stats ===");
        MPP_LOG("RC cycle: %d ms", api_stats.api.rc_cycle);
        MPP_LOG("RC cycle max: %d ms", api_stats.api.rc_cycle_max);
        MPP_LOG("PR slot: %d ms", api_stats.api.pr_slot);
        MPP_LOG("PR rounds: %d", api_stats.api.pr_rounds);
        MPP_LOG("App slot: %d ms", api_stats.api.app_slot);
        MPP_LOG("CPU load: %d %%", api_stats.api.cpu_load);
        mpp_stats_enable(MPP_STATS_GRP_API);
#endif

#if PRINT_MPP_STATS
        mpp_stats_disable(MPP_STATS_GRP_MPP);
        MPP_LOG("=== MPP Stats ===");
        MPP_LOG("Main pipeline fps: %d", mpp_stats.mpp.fps);
        MPP_LOG("Main pipeline exec_time: %d ms", mpp_stats.mpp.mpp_exec_time);
        MPP_LOG("Split pipeline fps: %d", mpp_split_stats.mpp.fps);
        MPP_LOG("Split pipeline exec_time: %d ms", mpp_split_stats.mpp.mpp_exec_time);
        MPP_LOG("Background pipeline fps: %d", mpp_stats_bg.mpp.fps);
        MPP_LOG("Background pipeline exec_time: %d ms", mpp_stats_bg.mpp.mpp_exec_time);
        mpp_stats_enable(MPP_STATS_GRP_MPP);
#endif

#if PRINT_ELEM_STATS
        mpp_stats_disable(MPP_STATS_GRP_ELEMENT);
        MPP_LOG("=== Element Stats ===");
        MPP_LOG("Decoder exec_time: %d ms", decoder_stats.elem.elem_exec_time);
        MPP_LOG("Convert (inference) exec_time: %d ms", convert_stats.elem.elem_exec_time);
        MPP_LOG("Iris landmark exec_time: %d ms", iris_landmark_stats.elem.elem_exec_time);
#ifndef APP_SKIP_CONVERT_FOR_DISPLAY

        MPP_LOG("Convert (display) exec_time: %d ms", convert_display_stats.elem.elem_exec_time);
#endif
        MPP_LOG("Labels exec_time: %d ms", labels_stats.elem.elem_exec_time);
#ifndef APP_SKIP_CONVERT_FOR_DISPLAY
        MPP_LOG("Rotate exec_time: %d ms", rotate_stats.elem.elem_exec_time);
#endif
        mpp_stats_enable(MPP_STATS_GRP_ELEMENT);
#endif

#if (PRINT_API_STATS || PRINT_MPP_STATS || PRINT_ELEM_STATS)
        MPP_LOG("");
#endif
    }

err:
    for (;;) {
        MPP_LOGE("Error building application pipeline : ret %d", ret);
        vTaskSuspend(NULL);
    }
}

/* Build a display-space landmarks points for iris+eye boundaries */
static void build_iris_center_landmark(const iris_data* iris, mpp_landmark_t* dst_landmark)
{
    iris_view_params_t view_params = {
        .zone_left   = (float)DETECTION_ZONE_RECT_LEFT,
        .zone_top    = (float)DETECTION_ZONE_RECT_TOP,
        .zone_width  = (float)DETECTION_ZONE_RECT_WIDTH,
        .zone_height = (float)DETECTION_ZONE_RECT_HEIGHT,
    };
    mpp_color_t color = {0};
    color.rgb.R = 0xFF;

    IrisLandmark_BuildCenterLandmark(iris, &view_params, (uint16_t)IRIS_CENTER_LANDMK_SIZE,
                                      color, dst_landmark);
}

static void build_eye_landmarks(const eye_data* eye, mpp_landmark_t* dst_landmarks)
{
    iris_view_params_t view_params = {
        .zone_left   = (float)DETECTION_ZONE_RECT_LEFT,
        .zone_top    = (float)DETECTION_ZONE_RECT_TOP,
        .zone_width  = (float)DETECTION_ZONE_RECT_WIDTH,
        .zone_height = (float)DETECTION_ZONE_RECT_HEIGHT,
    };
    mpp_color_t color = {0};
    color.rgb.G = 0xFF;
    IrisLandmark_BuildEyeLandmarks(eye, &view_params, (uint16_t)EYE_LANDMK_SIZE,
                                color, dst_landmarks);
}

/* Build a single arrow (shaft + arrowhead) representing the gaze vector */
static void build_gaze_vector_arrow(const gaze_vector_t* gaze, mpp_arrow_t* dst_arrow)
{
    mpp_color_t color = {0};
    color.rgb.R = 0xFF;  

    dst_arrow->clear      = 0;
    dst_arrow->line_width  = GAZE_VECTOR_LINE_WIDTH;
    dst_arrow->line_color  = color;
    dst_arrow->start_x     = (int16_t)gaze->start_x;
    dst_arrow->start_y     = (int16_t)gaze->start_y;
    dst_arrow->end_x       = (int16_t)gaze->end_x;
    dst_arrow->end_y       = (int16_t)gaze->end_y;
    dst_arrow->tag         = 0;
    dst_arrow->stripe      = false;
}



int mpp_event_listener(mpp_t mpp, mpp_evt_t evt, void *evt_data, void *user_data_ptr) {
    /* user_data handle contains application private data */
    user_data_t *app_priv = (user_data_t *)user_data_ptr;

    switch(evt) {
    case MPP_EVENT_INFERENCE_OUTPUT_READY:
    {
        status_t ret;
        /* cast evt_data pointer to correct structure matching the event */
        mpp_inference_cb_param_t *inf_output = (mpp_inference_cb_param_t *) evt_data;

        /* process new iris data from inference */
        if (Atomic_CompareAndSwap_u32(&app_priv->accessing, 1, 0) == ATOMIC_COMPARE_AND_SWAP_SUCCESS) {
            /* Process iris landmarks (output tensor 1) */
            ret = IrisLandmark_ProcessOutput(inf_output, &app_priv->iris);
            if (ret != kStatus_Success)
                MPP_LOGE("mpp_event_listener: process output error for iris landmark model!");

            /* Process eye landmarks (output tensor 0) */
            ret = IrisLandmark_ProcessEyeOutput(inf_output, &app_priv->eye);
            if (ret != kStatus_Success)
                MPP_LOGE("mpp_event_listener: process eye output error for iris landmark model!");

            /* Map iris and eye to view space for gaze calculation */
            iris_data iris_view;
            eye_data eye_view;
            iris_view_params_t view_params = {
                .zone_left   = (float)DETECTION_ZONE_RECT_LEFT,
                .zone_top    = (float)DETECTION_ZONE_RECT_TOP,
                .zone_width  = (float)DETECTION_ZONE_RECT_WIDTH,
                .zone_height = (float)DETECTION_ZONE_RECT_HEIGHT,
            };

            IrisLandmark_MapToView(&app_priv->iris, &view_params, &iris_view);
            IrisLandmark_MapEyeToView(&app_priv->eye, &view_params, &eye_view);

            ret = IrisLandmark_ComputeGazeVector(&iris_view, &eye_view,
                                                  GAZE_VECTOR_LENGTH, &app_priv->gaze);
            if (ret != kStatus_Success)
                MPP_LOGE("mpp_event_listener: compute gaze vector error!");

            app_priv->iris_ldmk_inference_time_ms = inf_output->inference_time_ms;

            /* Update labeled rectangle element with the iris bounding box */
            if (app_priv->labrect_elem != 0) {
                mpp_element_params_t elem_params;
                memset(&elem_params, 0, sizeof(elem_params));

                /* Set rectangle parameters: [0] detection zone */
                elem_params.labels.max_rect = MAX_LABEL_RECTS;
                elem_params.labels.rectangles = app_priv->labels;
                elem_params.labels.detected_rect = 1; /* detection zone */

                /* Set landmark parameters: [0] iris center, [1..4] eye cardinal points */
                elem_params.labels.max_landmk = MAX_LABEL_LANDMK;
                elem_params.labels.landmarks = app_priv->landmarks;

                /* Set arrow parameters: [0] gaze vector */
                elem_params.labels.max_arrow = MAX_LABEL_ARROWS;
                elem_params.labels.arrows = app_priv->arrows;

                int num_landmarks = 0;
                int num_arrows = 0;

                if (app_priv->iris.has_iris)
                {
                    /* Draw a single point marking the iris center */
                    build_iris_center_landmark(&app_priv->iris, &app_priv->landmarks[IRIS_CENTER_LANDMK_IDX]);
                    num_landmarks++;
                }
                else
                {
                    /* No iris detected: clear the iris center landmark */
                    app_priv->landmarks[IRIS_CENTER_LANDMK_IDX].clear = 1;
                }

                if (app_priv->eye.has_eye)
                {
                    /* Draw the 4 eye cardinal landmarks */
                    build_eye_landmarks(&app_priv->eye, &app_priv->landmarks[EYE_LANDMK_BASE_IDX]);
                    num_landmarks += NUM_EYE_LANDMK_DECODED;
                }
                else
                {
                    /* clear all eye landmarks */
                    for (int i = 0; i < NUM_EYE_LANDMK_DECODED; i++)
                    {
                        app_priv->landmarks[EYE_LANDMK_BASE_IDX + i].clear = 1;
                    }
                }

                if (app_priv->gaze.has_gaze)
                {
                    /* draw gaze vector as a single arrow */
                    build_gaze_vector_arrow(&app_priv->gaze,
                                             &app_priv->arrows[GAZE_VECTOR_ARROW_IDX]);
                    num_arrows++;
                }
                else
                {
                    /* No gaze: clear the gaze vector arrow */
                    app_priv->arrows[GAZE_VECTOR_ARROW_IDX].clear = 1;
                }

                elem_params.labels.detected_landmk = num_landmarks;
                elem_params.labels.detected_arrow = num_arrows;
                mpp_element_update(app_priv->mp, app_priv->labrect_elem, &elem_params, true);
            }

            app_priv->inference_frame_num++;

            /* end of modification of user data */
            __atomic_store_n(&app_priv->accessing, 0, __ATOMIC_SEQ_CST);
        }
        break;
    }
    case MPP_EVENT_INVALID:
    default:
        break;
    }

    return 0;
}

