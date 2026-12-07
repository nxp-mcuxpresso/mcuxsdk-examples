/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _GESTURE_RECOGNITION_CONFIG_H_
#define _GESTURE_RECOGNITION_CONFIG_H_

#include "mpp_config.h"
#include "mpp_api.h"
#include APP_TFLITE_BLAZE_DETECTOR_PTQ_INFO
#include APP_TFLITE_HAND_LANDMARK_INFO
#include APP_TFLITE_GESTURE_EMBEDDER_INFO
#include APP_TFLITE_GESTURE_CLASSIFIER_INFO
#include "blaze_detector_ptq_output_postproc.h"
#include "hand_landmark_quant_output_postproc.h"
#include "canned_gesture_classifier_output_postproc.h"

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

#ifndef DEBUG_FRAME_ID
#define DEBUG_FRAME_ID 0
#endif

#ifndef DISPLAY_BLAZE_PALM_RECTS_LDMKS
#define DISPLAY_BLAZE_PALM_RECTS_LDMKS 0
#endif

/* 1: straighten the hand crop before the landmark model (default off if not set in mpp_config.h) */
#ifndef APP_HAND_ROTATION
#define APP_HAND_ROTATION 0
#endif

/* 1: rotate the landmarks back to the image orientation before the gesture
 * embedder (only used when APP_HAND_ROTATION is 1). 0: the embedder gets the
 * landmarks of the rotated (upright) hand crop as they are. */
#ifndef APP_HAND_ROTATION_COMPENSATE
#define APP_HAND_ROTATION_COMPENSATE 1
#endif

#ifndef PRINT_JPEG_VALIDATION_STATS
#define PRINT_JPEG_VALIDATION_STATS 0
#endif

#ifndef DISPLAY_TEXT
#define DISPLAY_TEXT 1
#endif

#ifndef DEBUG_PREVIEW_RECOGNITION
#define DEBUG_PREVIEW_RECOGNITION 0
#endif

#ifndef DEBUG_PREVIEW_HAND_IDX
#define DEBUG_PREVIEW_HAND_IDX 0
#endif

#ifndef CONTINUOUSLY_RUN_HAND_DETECTOR
#define CONTINUOUSLY_RUN_HAND_DETECTOR 1
#endif

/*******************************************************************************
 * Constants
 ******************************************************************************/
#define OUTPUT_PRINT_PERIOD_MS  1000
#define BLAZE_DETECTION_LABEL   "hand"
#define MAX_LABEL_RECTS         10
#define MAX_PROCESSED_HANDS     2

/* landmark line width */
#ifdef USE_USB_CAMERA
#define LANDMARK_POINT_SIZE     4
#else
#define LANDMARK_POINT_SIZE     2
#endif
/* label rect line width */
#define RECT_LINE_WIDTH         2

/* Text buffer dimensions: PANEL_DIM wide, DISPLAY_SMALL_DIM tall (same for all rotations) */
#define TEXT_WIDTH              (80)
#define TEXT_HEIGHT             (290)

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*
 * SWAP_DIMS = 1 if source/display dims are reversed
 * SWAP_DIMS = 0 if source/display have the same orientation
 */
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

/* APP_COMPOSE_ROTATE_SWAPS_DIMS = 1 when 90/270 rotation swaps width and height */
#if ((APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 90) || (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 270))
#define APP_COMPOSE_ROTATE_SWAPS_DIMS 1
#else
#define APP_COMPOSE_ROTATE_SWAPS_DIMS 0
#endif

/* Compile-time check: ROTATE_0/180 needs a landscape panel; ROTATE_90/270 needs a portrait panel. */
#if ((APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 0) || (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 180))
#  if (APP_DISPLAY_HEIGHT > APP_DISPLAY_WIDTH)
#    error "APP_DISPLAY_LANDSCAPE_ROTATE_NUM 0/180 requires a landscape display (WIDTH >= HEIGHT)."
#  endif
#elif ((APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 90) || (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 270))
#  if (APP_DISPLAY_WIDTH >= APP_DISPLAY_HEIGHT)
#    error "APP_DISPLAY_LANDSCAPE_ROTATE_NUM 90/270 requires a portrait display (HEIGHT > WIDTH)."
#  endif
#endif

#ifdef APP_SKIP_CONVERT_FOR_DISPLAY
#define SWAP_DIMS 0
#else
#define SWAP_DIMS APP_COMPOSE_ROTATE_SWAPS_DIMS
#endif

/* display small and large dims */
#define DISPLAY_SMALL_DIM MIN(APP_DISPLAY_WIDTH, APP_DISPLAY_HEIGHT)
#define DISPLAY_LARGE_DIM MAX(APP_DISPLAY_WIDTH, APP_DISPLAY_HEIGHT)

/* View small and large dims */
#define VIEW_SMALL_DIM MIN(APP_CAMERA_WIDTH, APP_CAMERA_HEIGHT)
#define VIEW_LARGE_DIM MAX(APP_CAMERA_WIDTH, APP_CAMERA_HEIGHT)

/* if display_aspect_ratio > view_aspect_ratio */
#if (DISPLAY_LARGE_DIM * VIEW_SMALL_DIM > VIEW_LARGE_DIM * DISPLAY_SMALL_DIM)
#define SCALED_VIEW_WIDTH APP_DISPLAY_WIDTH
#define SCALED_VIEW_HEIGHT (APP_DISPLAY_WIDTH * APP_CAMERA_WIDTH / APP_CAMERA_HEIGHT )
#else /* if display_aspect_ratio < view_aspect_ratio */
#define SCALED_VIEW_WIDTH (APP_DISPLAY_HEIGHT * APP_CAMERA_HEIGHT / APP_CAMERA_WIDTH )
#define SCALED_VIEW_HEIGHT APP_DISPLAY_HEIGHT
#endif

#define MODEL_ASPECT_RATIO   (1.0f * BLAZE_DETECTOR_WIDTH / BLAZE_DETECTOR_HEIGHT)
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
 *
 * */
#define DETECTION_ZONE_RECT_HEIGHT ((CAMERA_ASPECT_RATIO >= MODEL_ASPECT_RATIO) ? \
        APP_CAMERA_HEIGHT : (APP_CAMERA_HEIGHT / MODEL_ASPECT_RATIO))
#define DETECTION_ZONE_RECT_WIDTH  ((CAMERA_ASPECT_RATIO >= MODEL_ASPECT_RATIO) ? \
        (APP_CAMERA_HEIGHT * MODEL_ASPECT_RATIO) : APP_CAMERA_HEIGHT)

/* detection zone top/left offsets */
#define DETECTION_ZONE_RECT_TOP  (APP_CAMERA_HEIGHT - DETECTION_ZONE_RECT_HEIGHT)/2
#define DETECTION_ZONE_RECT_LEFT (APP_CAMERA_WIDTH - DETECTION_ZONE_RECT_WIDTH)/2

/*
  * Crop parameters are the same as the DETECTION_ZONE parameters
  * They define the region of interest from the camera frame that will be fed to the model
  * Because the labeled rectangles are added before upscaling and other operations needed for display,
  * it is safe to assume that the crop parameters have the same values as the detection zone parameters
  */
#define CROP_SIZE_TOP       DETECTION_ZONE_RECT_HEIGHT
#define CROP_SIZE_LEFT      DETECTION_ZONE_RECT_WIDTH
#define CROP_TOP            DETECTION_ZONE_RECT_TOP
#define CROP_LEFT           DETECTION_ZONE_RECT_LEFT

/*
 * Detected boxes offsets: position in the camera frame of the image seen by
 * the models. The common inference convert is asked to crop at
 * DETECTION_ZONE_RECT_LEFT, but the GPU can start the crop a few pixels to
 * the right because of the source address alignment (e.g. 40 -> 48 px at
 * 320x240 RGB565 on VGLite). The left column really used is reported by
 * MPP_EVENT_CONVERT_PARAMS_READY and stored in g_boxes_offset_left, so boxes
 * and landmarks are drawn where the models saw them. The top row is not
 * changed by the GPU.
 */
extern volatile int g_boxes_offset_left;
#define BOXES_OFFSET_LEFT g_boxes_offset_left
#define BOXES_OFFSET_TOP  DETECTION_ZONE_RECT_TOP

#define MAX_LANDMARKS       MAX(MODEL_NUM_LANDMARKS, MODEL_NUM_3D_LANDMARKS)
#define NUM_BOXES_MAX       MIN(APP_MAX_BOXES, BLAZE_DETECTOR_NUM_BOXES) /* max nb of boxes to filter */

/* Landscape output text panel dimensions derived from display/view geometry */
#define PANEL_DIM  (DISPLAY_LARGE_DIM - DISPLAY_SMALL_DIM * VIEW_LARGE_DIM / VIEW_SMALL_DIM)

/* Text buffer dimensions BPP */
#define TEXT_BPP    (2)

/* RGB565 title colors, matching the landmark colors of each hand */
#define TEXT_COLOR_RIGHT_HAND   (0x001F) /* blue */
#define TEXT_COLOR_LEFT_HAND    (0x07E0) /* green */

/* Inference preview buffer dimensions (Blaze hand detector input size) */
#define INFPVW_WIDTH  HAND_LANDMARK_WIDTH
#define INFPVW_HEIGHT HAND_LANDMARK_HEIGHT
#define INFPVW_BPP    (3)

/*
 * Displayed preview size when DEBUG_PREVIEW_RECOGNITION is enabled.
 * The text panel is PANEL_DIM wide (output-landscape horizontal) and
 * DISPLAY_SMALL_DIM tall (output-landscape vertical). PANEL_DIM is the fixed
 * dimension left over from the screen after the camera view is placed.
 * The preview is scaled to fill the full panel width (INFPVW_FIT_W) and
 * consumes just enough of the text area depth (INFPVW_FIT_H) to preserve the
 * native preview aspect ratio INFPVW_WIDTH:INFPVW_HEIGHT.
 * The compose element scales the INFPVW_WIDTHxINFPVW_HEIGHT buffer into the
 * dest_area rectangle, so these fit dimensions define the on-screen size.
 */
#define INFPVW_FIT_W  PANEL_DIM
#define INFPVW_FIT_H  (PANEL_DIM * INFPVW_HEIGHT / INFPVW_WIDTH)

/*
 * Canvas-space dest_area positions for the text and inference-preview images.
 * The landscape output always shows: camera on the left, text panel on the right.
 * Text fills the top portion of the text panel.
 * When DEBUG_PREVIEW_RECOGNITION is enabled, INFPVW is placed in the bottom-right
 * corner of the text panel (landscape output coordinates) and the text area is
 * reduced to avoid overlap.  When not defined, text fills the full panel height.
 * All coordinates are mapped back to pre-rotation canvas space.
 *
 * Rotation mapping conventions (CCW positive):
 *   ROTATE_0:   canvas == output (identity)
 *   ROTATE_90:  output(ox,oy) = (canvas_y,  SMALL-1-canvas_x)
 *   ROTATE_180: output(ox,oy) = (LARGE-1-canvas_x, SMALL-1-canvas_y)
 *   ROTATE_270: output(ox,oy) = (LARGE-1-canvas_y, canvas_x)
 */
#if (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 0)

/* ROTATE_0: canvas == output
 * Landscape text panel: ox=[LARGE-PANEL_DIM..LARGE-1], oy=[0..SMALL-1]
 * INFPVW bottom-right corner: ox=[LARGE-INFPVW_W..LARGE-1], oy=[SMALL-INFPVW_H..SMALL-1] */
#if (DEBUG_PREVIEW_RECOGNITION == 1)
/* Preview fills the full panel width and consumes INFPVW_FIT_H of text depth,
 * anchored to the bottom of the panel; aspect ratio preserved. */
#define INFPVW_LEFT_POS   (DISPLAY_LARGE_DIM - INFPVW_FIT_W)
#define INFPVW_TOP_POS    (DISPLAY_SMALL_DIM - INFPVW_FIT_H)
#define INFPVW_RIGHT_POS  (DISPLAY_LARGE_DIM - 1)
#define INFPVW_BOTTOM_POS (DISPLAY_SMALL_DIM - 1)
#define TEXT_LEFT_POS     (DISPLAY_LARGE_DIM - PANEL_DIM)
#define TEXT_TOP_POS      (0)
#define TEXT_RIGHT_POS    (DISPLAY_LARGE_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_SMALL_DIM - INFPVW_FIT_H - 1)
#else

#define INFPVW_LEFT_POS   (DISPLAY_LARGE_DIM - INFPVW_WIDTH)
#define INFPVW_TOP_POS    (DISPLAY_SMALL_DIM - INFPVW_HEIGHT)
#define INFPVW_RIGHT_POS  (DISPLAY_LARGE_DIM - 1)
#define INFPVW_BOTTOM_POS (DISPLAY_SMALL_DIM - 1)
#define TEXT_LEFT_POS     (DISPLAY_LARGE_DIM - PANEL_DIM)
#define TEXT_TOP_POS      (0)
#define TEXT_RIGHT_POS    (DISPLAY_LARGE_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_SMALL_DIM - 1)
#endif
#define COMPOSE_INPUT_AREA_LEFT   (0)
#define COMPOSE_INPUT_AREA_TOP    (0)
#define COMPOSE_INPUT_AREA_RIGHT  (DISPLAY_LARGE_DIM - PANEL_DIM - 1)
#define COMPOSE_INPUT_AREA_BOTTOM (DISPLAY_SMALL_DIM - 1)

#elif (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 180)

/* ROTATE_180: output(ox,oy) = (LARGE-1-cx, SMALL-1-cy)  =>  cx=LARGE-1-ox, cy=SMALL-1-oy
 * Landscape text panel: ox=[LARGE-PANEL_DIM..LARGE-1], oy=[0..SMALL-1]
 *   canvas: cx=[0..PANEL_DIM-1], cy=[0..SMALL-1]
 * INFPVW bottom-right corner in output: ox=[LARGE-INFPVW_W..LARGE-1], oy=[SMALL-INFPVW_H..SMALL-1]
 *   canvas: cx=[0..INFPVW_W-1], cy=[0..INFPVW_H-1] */
#if (DEBUG_PREVIEW_RECOGNITION == 1)
/* Preview fills the full panel width and consumes INFPVW_FIT_H of text depth;
 * aspect ratio preserved. */
#define INFPVW_LEFT_POS   (0)
#define INFPVW_TOP_POS    (0)
#define INFPVW_RIGHT_POS  (INFPVW_FIT_W - 1)
#define INFPVW_BOTTOM_POS (INFPVW_FIT_H - 1)
#define TEXT_LEFT_POS     (0)
#define TEXT_TOP_POS      (INFPVW_FIT_H)
#define TEXT_RIGHT_POS    (PANEL_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_SMALL_DIM - 1)
#else

#define INFPVW_LEFT_POS   (0)
#define INFPVW_TOP_POS    (0)
#define INFPVW_RIGHT_POS  (INFPVW_WIDTH - 1)
#define INFPVW_BOTTOM_POS (INFPVW_HEIGHT - 1)
#define TEXT_LEFT_POS     (0)
#define TEXT_TOP_POS      (0)
#define TEXT_RIGHT_POS    (PANEL_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_SMALL_DIM - 1)
#endif
#define COMPOSE_INPUT_AREA_LEFT   (PANEL_DIM)
#define COMPOSE_INPUT_AREA_TOP    (0)
#define COMPOSE_INPUT_AREA_RIGHT  (DISPLAY_LARGE_DIM - 1)
#define COMPOSE_INPUT_AREA_BOTTOM (DISPLAY_SMALL_DIM - 1)

#elif (APP_DISPLAY_LANDSCAPE_ROTATE_NUM == 90)

/* ROTATE_90: output(ox,oy) = (cy, SMALL-1-cx)  =>  cx=SMALL-1-oy, cy=ox
 * Landscape text panel: ox=[LARGE-PANEL_DIM..LARGE-1], oy=[0..SMALL-1]
 *   canvas: cy=[LARGE-PANEL_DIM..LARGE-1], cx=[0..SMALL-1]
 * INFPVW bottom-right corner in output: ox=[LARGE-INFPVW_W..LARGE-1], oy=[SMALL-INFPVW_H..SMALL-1]
 *   canvas: cy=[LARGE-INFPVW_W..LARGE-1], cx=[0..INFPVW_H-1] */
#if (DEBUG_PREVIEW_RECOGNITION == 1)
/* Preview fills the full panel width (mapped to canvas-y span PANEL_DIM) and
 * consumes INFPVW_FIT_H of text depth (mapped to canvas-x span); aspect ratio
 * preserved. */
#define INFPVW_LEFT_POS   (0)
#define INFPVW_TOP_POS    (DISPLAY_LARGE_DIM - INFPVW_FIT_W)
#define INFPVW_RIGHT_POS  (INFPVW_FIT_H - 1)
#define INFPVW_BOTTOM_POS (DISPLAY_LARGE_DIM - 1)
#define TEXT_LEFT_POS     (INFPVW_FIT_H)
#define TEXT_TOP_POS      (DISPLAY_LARGE_DIM - PANEL_DIM)
#define TEXT_RIGHT_POS    (DISPLAY_SMALL_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_LARGE_DIM - 1)
#else

#define INFPVW_LEFT_POS   (0)
#define INFPVW_TOP_POS    (DISPLAY_LARGE_DIM - INFPVW_WIDTH)
#define INFPVW_RIGHT_POS  (INFPVW_HEIGHT - 1)
#define INFPVW_BOTTOM_POS (DISPLAY_LARGE_DIM - 1)
#define TEXT_LEFT_POS     (0)
#define TEXT_TOP_POS      (DISPLAY_LARGE_DIM - PANEL_DIM)
#define TEXT_RIGHT_POS    (DISPLAY_SMALL_DIM - 1)
#define TEXT_BOTTOM_POS   (DISPLAY_LARGE_DIM - 1)
#endif
#define COMPOSE_INPUT_AREA_LEFT   (0)
#define COMPOSE_INPUT_AREA_TOP    (0)
#define COMPOSE_INPUT_AREA_RIGHT  (DISPLAY_SMALL_DIM - 1)
#define COMPOSE_INPUT_AREA_BOTTOM (DISPLAY_LARGE_DIM - PANEL_DIM - 1)

#else /* ROTATE_270 */

/* ROTATE_270: output(ox,oy) = (LARGE-1-cy, cx)  =>  cx=oy, cy=LARGE-1-ox
 * Landscape text panel: ox=[LARGE-PANEL_DIM..LARGE-1], oy=[0..SMALL-1]
 *   canvas: cx=[0..SMALL-1], cy=[0..PANEL_DIM-1]
 * INFPVW bottom-right corner in output: ox=[LARGE-INFPVW_W..LARGE-1], oy=[SMALL-INFPVW_H..SMALL-1]
 *   canvas: cx=[SMALL-INFPVW_H..SMALL-1], cy=[0..INFPVW_W-1] */
#if (DEBUG_PREVIEW_RECOGNITION == 1)
/* Preview fills the full panel width (mapped to canvas-x span PANEL_DIM via
 * BOTTOM) and consumes INFPVW_FIT_H of text depth (mapped to canvas-x span
 * SMALL-INFPVW_FIT_H..SMALL-1); aspect ratio preserved. */
#define INFPVW_LEFT_POS   (DISPLAY_SMALL_DIM - INFPVW_FIT_H)
#define INFPVW_TOP_POS    (0)
#define INFPVW_RIGHT_POS  (DISPLAY_SMALL_DIM - 1)
#define INFPVW_BOTTOM_POS (INFPVW_FIT_W - 1)
#define TEXT_LEFT_POS     (0)
#define TEXT_TOP_POS      (0)
#define TEXT_RIGHT_POS    (DISPLAY_SMALL_DIM - INFPVW_FIT_H - 1)
#define TEXT_BOTTOM_POS   (PANEL_DIM - 1)
#else

#define INFPVW_LEFT_POS   (DISPLAY_SMALL_DIM - INFPVW_HEIGHT)
#define INFPVW_TOP_POS    (0)
#define INFPVW_RIGHT_POS  (DISPLAY_SMALL_DIM - 1)
#define INFPVW_BOTTOM_POS (INFPVW_WIDTH - 1)
#define TEXT_LEFT_POS     (0)
#define TEXT_TOP_POS      (0)
#define TEXT_RIGHT_POS    (DISPLAY_SMALL_DIM - 1)
#define TEXT_BOTTOM_POS   (PANEL_DIM - 1)
#endif
#define COMPOSE_INPUT_AREA_LEFT   (0)
#define COMPOSE_INPUT_AREA_TOP    (PANEL_DIM)
#define COMPOSE_INPUT_AREA_RIGHT  (DISPLAY_SMALL_DIM - 1)
#define COMPOSE_INPUT_AREA_BOTTOM (DISPLAY_LARGE_DIM - 1)

#endif /* APP_DISPLAY_LANDSCAPE_ROTATE_NUM */

/*******************************************************************************
 * Data structure
 ******************************************************************************/
typedef struct _convert_params_t {
    uint32_t left;
    uint32_t right;
    uint32_t top;
    uint32_t bottom;
    float custom_rotation;
    float vglite_m[3][3];
} convert_params_t;

/* New structure for 2D landmark conversion parameters */
typedef struct _landmark_convert_params_t {
    const coord_t* src_landmark;
    mpp_landmark_t* dst_landmark;
    uint32_t hand_idx;
    uint32_t landmark_idx;
    mpp_color_t *color;
} landmark_convert_params_t;

/* New structure for 3D landmark conversion parameters */
typedef struct _landmark_3d_convert_params_t {
    const coord_3d_t* src_landmark;
    mpp_landmark_t* dst_landmark;
    uint32_t hand_idx;
    uint32_t landmark_idx;
    uint32_t detection_w;
    uint32_t detection_h;
    mpp_color_t *color;
    uint32_t offset_left;
    uint32_t offset_top;
} landmark_3d_convert_params_t;

typedef struct _user_data_t {
    int inference_frame_num;
    mpp_t mp;
    mpp_t common_inf_input_convert_mp;
    mpp_t blaze_detector_mp;
    mpp_t landmark_mp;
    mpp_elem_handle_t cam_elem;         /* camera / static image source element */
    mpp_elem_handle_t label_rect_elem;
    mpp_elem_handle_t blaze_palm_elem;
    mpp_elem_handle_t landmark_input_convert_elem;
    mpp_elem_handle_t hand_ldmk_elem;
    mpp_elem_handle_t gesture_emb_elem;
    mpp_elem_handle_t gesture_cls_elem;
    mpp_elem_handle_t compose_elem;
    mpp_element_params_t landmark_input_convert_params[MAX_PROCESSED_HANDS];
    mpp_element_params_t label_rect_params;
    convert_params_t last_hand_ldk_crop_params[MAX_PROCESSED_HANDS];
    box_data boxes[NUM_BOXES_MAX];
    mpp_labeled_rect_t rectangles[MAX_LABEL_RECTS];
    mpp_landmark_t landmarks[MAX_LABEL_RECTS * MAX_LANDMARKS];
    /*
     * Published results: written once per landmark cycle (one pass per hand),
     * read by the print task. Protected by 'lock'.
     */
    hand_data hand_data[MAX_PROCESSED_HANDS];
    float has_hand_rotation[MAX_PROCESSED_HANDS];
    float has_hand_matrix[MAX_PROCESSED_HANDS][3][3];
    gesture_data gesture_data[MAX_PROCESSED_HANDS];
    uint32_t result_count;   /* number of hands of the last completed cycle */
    void *lock;              /* FreeRTOS mutex: results, display labels, pending detection */

    /*
     * Landmark cycle work data: owned by the landmark pipeline task only.
     * A cycle starts at the convert callback of pass 0 and ends at the
     * gesture classifier callback of the last pass.
     */
    bool cycle_active;
    uint32_t cycle_count;    /* number of passes of the running cycle */
    uint32_t applied_count;  /* number of passes currently set in the landmark pipeline */
    bool work_valid[MAX_PROCESSED_HANDS];
    hand_data work_hand[MAX_PROCESSED_HANDS];
    gesture_data work_gesture[MAX_PROCESSED_HANDS];

    /*
     * Last detector result not applied yet to the landmark pipeline. It is
     * applied between two cycles so the crops never change in the middle of a
     * cycle. Protected by 'lock'.
     */
    bool pending_valid;
    uint32_t pending_count;
    mpp_element_params_t pending_convert_params[MAX_PROCESSED_HANDS];

    uint32_t detected_count; /* number of detected boxes (detector task) */
    uint32_t blaze_detect_inference_time_ms;
    uint32_t hand_ldmk_inference_time_ms;
    uint32_t gesture_emb_inference_time_ms;
    uint32_t gesture_cls_inference_time_ms;
    uint32_t blaze_detector_frame_id;
    uint32_t hand_ldmk_convert_frame_id;
    uint32_t hand_ldmk_frame_id;
#if (DEBUG_PREVIEW_RECOGNITION == 1)
    uint8_t *inference_view;            /* pointer to inference preview pixel buffer */
    mpp_element_params_t *p_params_compose; /* pointer to compose element params for live update */
#endif
} user_data_t;

/* New structure for statistics pointers */
typedef struct _stats_collection_t {
    mpp_stats_t *api_stats;
    mpp_stats_t *mpp_stats;
    mpp_stats_t *mpp_split_stats;
    mpp_stats_t *mpp_split_stats_pr;
    mpp_stats_t *mpp_stats_blaze;
    mpp_stats_t *decoder_stats;
    mpp_stats_t *convert_inf_common_stats;
    mpp_stats_t *convert_blaze_stats;
    mpp_stats_t *blaze_detector_stats;
    mpp_stats_t *convert_hand_ldmk_stats;
    mpp_stats_t *hand_landmark_stats;
    mpp_stats_t *gesture_embedder_stats;
    mpp_stats_t *gesture_classifier_stats;
    mpp_stats_t *convert_display_stats;
    mpp_stats_t *labels_stats;
#if !DISPLAY_TEXT
    mpp_stats_t *rotate_stats;
#else
    mpp_stats_t *compose_stats;
#endif
} stats_collection_t;

/* info to be dislayed in text area */
typedef struct {
    struct {
        char gesture[GESTURE_CLASSIFIER_MAX_LABEL_LENGTH];
        float hand_confidence;
        float confidence;
        int left_hand;
        float hand_rotation;
    } hand[MAX_PROCESSED_HANDS];
    uint32_t left_hand_index;
    uint32_t right_hand_index;
    int blaze_detector_inference_time;
    int hand_landmark_inference_time;
    int gesture_embbeder_inference_time;
    int gesture_classifier_inference_time;
} text_info_t;

/* Groups the x-range and y-coordinate of a single dynamic text field. */
typedef struct {
    int start_x;
    int stop_x;
    int y;
} text_field_t;

typedef struct {
    text_field_t gesture;
    text_field_t confidence;
    text_field_t hand_confidence;
    text_field_t hand_rotation;
} text_hand_t;

typedef struct {
    text_hand_t  right_hand;
    text_hand_t  left_hand;
    text_field_t blaze_detector;
    text_field_t hand_landmark;
    text_field_t gesture_embedder;
    text_field_t gesture_classifier;
} text_position_t;

/* Define image indices for the composition array */
typedef enum {
    COMPOSE_INFPVW_INDEX = 0, /* inference preview (index 0 = camera slot override) */
    COMPOSE_TEXT_INDEX   = 1,
    COMPOSE_MAX_IMAGES
} compose_image_index_t;

#endif /* _GESTURE_RECOGNITION_CONFIG_H_ */
