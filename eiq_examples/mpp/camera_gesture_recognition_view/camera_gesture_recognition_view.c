/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * @brief This example application shows usage of MultiMedia Pipeline to build a gesture recognition graph with multiple branches:
 *
 * Pipeline Architecture:
 * 2D camera -> [optional JPEG decoder] -> split into 2 branches:
 *
 * Branch 1 (Hand Detection):
 *   -> image converter -> background task: Blaze hand detector (TFLite) -> null sink
 *
 * Branch 2 (Hand Landmark & Gesture Recognition):
 *   -> image converter -> background task: Hand landmark detector (TFLite)
 *                      -> Gesture embedder (TFLite)
 *                      -> Gesture classifier (TFLite) -> null sink
 *
 * Display Branch (from camera source):
 *   -> [optional image converter] -> draw labeled rectangles and landmarks -> [optional rotate] -> display
 *
 * Features:
 * - Dynamic pipeline switching: Blaze detector runs until hand is detected, then switches to landmark/gesture pipeline
 * - Hand landmark detection provides 21 3D keypoints for gesture recognition
 * - Gesture classification identifies hand gestures (e.g., thumbs up, peace sign, etc.)
 * - Real-time visualization of detection zone, bounding boxes, and hand landmarks on display
 * - Stripe mode support for reduced memory footprint (when supported by camera and display)
 * - All inference models run in preemptable background tasks using TensorFlow Lite Micro
 * - Results (hand detection, landmarks, gesture classification, inference times) displayed on UART console
 */

#include <math.h>

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"
#include "string.h"
#include "stdbool.h"
#include "stdio.h"
#include "atomic.h"

/* NXP includes. */
#include "fsl_device_registers.h"
#include "hal_log.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "app.h"

/* MPP includes */
#include "mpp_api.h"
#include "mpp_config.h"

#include "mpp_api_types_internal.h"
#include "hal_vdec_dev.h"

#include "draw_text.h"
#include "camera_gesture_recognition_view.h"

#include "gesture_recognition_config.h"
#include "gesture_recognition_postproc.h"

/* Model data input */
#include APP_TFLITE_BLAZE_DETECTOR_PTQ_DATA
#include APP_TFLITE_HAND_LANDMARK_DATA
#include APP_TFLITE_GESTURE_EMBEDDER_DATA
#include APP_TFLITE_GESTURE_CLASSIFIER_DATA

/* Model info */
#include APP_TFLITE_BLAZE_DETECTOR_PTQ_INFO
#include APP_TFLITE_HAND_LANDMARK_INFO
#include APP_TFLITE_GESTURE_EMBEDDER_INFO
#include APP_TFLITE_GESTURE_CLASSIFIER_INFO

#include "blaze_detector_ptq_output_postproc.h"
#include "hand_landmark_quant_output_postproc.h"
#include "canned_gesture_classifier_output_postproc.h"

#ifdef USE_STATIC_IMAGE
/*
 * Static image configuration.
 *
 * Up to 8 image headers can be included through APP_STATIC_IMAGE_NAME and
 * APP_STATIC_IMAGE_NAME_1 ... APP_STATIC_IMAGE_NAME_7 (defined in mpp_config.h).
 * The list of selectable images is described by the X-macro
 * APP_STATIC_IMAGE_LIST(X), where each entry is:
 *     X(name_string, data_array, width, height, format)
 * If APP_STATIC_IMAGE_LIST is not defined, the default hand images are used.
 * The largest image of the list (in bytes) is fed at startup, so that the
 * static image element can later switch to any other image of the list
 * at runtime with the "image <index>" shell command.
 */
#include APP_STATIC_IMAGE_NAME
#ifdef APP_STATIC_IMAGE_NAME_1
#include APP_STATIC_IMAGE_NAME_1
#endif
#ifdef APP_STATIC_IMAGE_NAME_2
#include APP_STATIC_IMAGE_NAME_2
#endif
#ifdef APP_STATIC_IMAGE_NAME_3
#include APP_STATIC_IMAGE_NAME_3
#endif
#ifdef APP_STATIC_IMAGE_NAME_4
#include APP_STATIC_IMAGE_NAME_4
#endif
#ifdef APP_STATIC_IMAGE_NAME_5
#include APP_STATIC_IMAGE_NAME_5
#endif
#ifdef APP_STATIC_IMAGE_NAME_6
#include APP_STATIC_IMAGE_NAME_6
#endif
#ifdef APP_STATIC_IMAGE_NAME_7
#include APP_STATIC_IMAGE_NAME_7
#endif

#ifndef APP_STATIC_IMAGE_LIST
#define APP_STATIC_IMAGE_LIST(X)                                                          \
    X("hands (two hands)", hands_640_480_data,                                            \
      SRC_IMAGE_HANDS_640_480_WIDTH, SRC_IMAGE_HANDS_640_480_HEIGHT,                      \
      SRC_IMAGE_HANDS_640_480_FORMAT)                                                     \
    X("hand_rotated_60deg (one rotated hand)", hand_rotated_60deg_640_480_data,           \
      SRC_IMAGE_HAND_ROTATED_60DEG_640_480_WIDTH, SRC_IMAGE_HAND_ROTATED_60DEG_640_480_HEIGHT, \
      SRC_IMAGE_HAND_ROTATED_60DEG_640_480_FORMAT)                                        \
    X("hand (one hand)", hand_640_480_data,                                               \
      SRC_IMAGE_HAND_640_480_WIDTH, SRC_IMAGE_HAND_640_480_HEIGHT,                        \
      SRC_IMAGE_HAND_640_480_FORMAT)                                                      \
    X("hand_thumbs_up (one hand, thumb up)", hand_thumbs_up_640_480_data,                 \
      SRC_IMAGE_HAND_THUMBS_UP_640_480_WIDTH, SRC_IMAGE_HAND_THUMBS_UP_640_480_HEIGHT,    \
      SRC_IMAGE_HAND_THUMBS_UP_640_480_FORMAT)                                            \
    X("hand_thumbs_down (one hand, thumb down)", hand_thumbs_down_640_480_data,           \
      SRC_IMAGE_HAND_THUMBS_DOWN_640_480_WIDTH, SRC_IMAGE_HAND_THUMBS_DOWN_640_480_HEIGHT, \
      SRC_IMAGE_HAND_THUMBS_DOWN_640_480_FORMAT)
#endif

typedef struct {
    const char *name;
    const void *data;
    uint32_t size;
    int width;
    int height;
    mpp_pixel_format_t format;
} static_image_desc_t;

#define STATIC_IMAGE_DESC_ENTRY(n, d, w, h, f) \
    { (n), (const void *)(d), sizeof(d), (w), (h), (f) },
static const static_image_desc_t s_static_images[] = {
    APP_STATIC_IMAGE_LIST(STATIC_IMAGE_DESC_ENTRY)
};
#undef STATIC_IMAGE_DESC_ENTRY

#define STATIC_IMAGE_NUM (sizeof(s_static_images) / sizeof(s_static_images[0]))

/* every image must match the camera resolution and format of the pipeline */
#define STATIC_IMAGE_CHECK_ENTRY(n, d, w, h, f)                                              \
    _Static_assert((w) == APP_CAMERA_WIDTH, "static image width must be APP_CAMERA_WIDTH");  \
    _Static_assert((h) == APP_CAMERA_HEIGHT, "static image height must be APP_CAMERA_HEIGHT"); \
    _Static_assert((f) == APP_CAMERA_FORMAT, "static image format must be APP_CAMERA_FORMAT");
APP_STATIC_IMAGE_LIST(STATIC_IMAGE_CHECK_ENTRY)
#undef STATIC_IMAGE_CHECK_ENTRY

/* index of the image currently fed by the static image element */
static uint32_t s_crt_static_image = 0;

/*
 * Return the index of the largest image (in bytes) of s_static_images[].
 * The static image element is always created with this image so that its
 * output buffer can hold any image of the list; this allows switching to
 * every other image later on with the "image <index>" command.
 */
static uint32_t static_image_largest_index(void)
{
    uint32_t largest = 0;
    for (uint32_t i = 1; i < STATIC_IMAGE_NUM; i++)
    {
        if (s_static_images[i].size > s_static_images[largest].size)
        {
            largest = i;
        }
    }
    return largest;
}
#endif /* USE_STATIC_IMAGE */

static const char s_display_name[] = APP_DISPLAY_NAME;
static const char s_camera_name[] =  APP_CAMERA_NAME;

/*******************************************************************************
 * Helper Functions for Pipeline Element Addition
 ******************************************************************************/

static int add_camera_element(mpp_t mp, bool stripe_mode, mpp_elem_handle_t *cam_elem)
{
#ifdef USE_STATIC_IMAGE
    mpp_img_params_t img_params;
    memset(&img_params, 0, sizeof (mpp_img_params_t));
    /* always start with the largest image, see static_image_largest_index() */
    s_crt_static_image = static_image_largest_index();
    const static_image_desc_t *img = &s_static_images[s_crt_static_image];
    img_params.format = img->format;
    img_params.width = img->width;
    img_params.height = img->height;
    img_params.compressed_size = (img->format == MPP_PIXEL_JPEG) ? img->size : 0;
    int ret = mpp_static_img_add(mp, &img_params, (void *)img->data, cam_elem);

    if (ret) {
        MPP_LOGE("Failed to add static image element");
        return ret;
    }
#else
    mpp_camera_params_t cam_params;
    memset(&cam_params, 0 , sizeof(cam_params));
    cam_params.height = APP_CAMERA_HEIGHT;
    cam_params.width =  APP_CAMERA_WIDTH;
    cam_params.format = APP_CAMERA_FORMAT;
#ifdef APP_CAMERA_FPS
    cam_params.fps    = APP_CAMERA_FPS;
#else
    cam_params.fps    = 30;
#endif
    cam_params.stripe = stripe_mode;
#ifdef USE_USB_CAMERA
    cam_params.in_advance_enqueue = true;
#endif

    int ret = mpp_camera_add(mp, s_camera_name, &cam_params, cam_elem);

    if (ret) {
        MPP_LOGE("Failed to add camera %s", s_camera_name);
        return ret;
    }
#endif
    return 0;
}

static int add_jpeg_decoder_element(mpp_t mp, mpp_stats_t *decoder_stats)
{
    if (APP_CAMERA_FORMAT != MPP_PIXEL_JPEG) {
        return 0; // Skip if not JPEG format
    }

    mpp_element_params_t elem_params_decoder;
    memset(&elem_params_decoder, 0, sizeof(mpp_element_params_t));
    elem_params_decoder.decode.dev_name = APP_DECODE_BACKEND_NAME;
    elem_params_decoder.decode.width = APP_CAMERA_WIDTH;
    elem_params_decoder.decode.height = APP_CAMERA_HEIGHT;
    elem_params_decoder.decode.out_format = MPP_PIXEL_YUYV;
    elem_params_decoder.stats = decoder_stats;

    int ret = mpp_element_add(mp, MPP_ELEMENT_IMG_DECODE, &elem_params_decoder, NULL);
    if (ret) {
        MPP_LOGE("Failed to add element DECODE");
        return ret;
    }
    return 0;
}

static int add_inf_common_convert_element(mpp_t mp_split, bool stripe_mode, mpp_stats_t *convert_stats)
{
    mpp_element_params_t elem_params;
    memset(&elem_params, 0, sizeof(elem_params));

    elem_params.convert.dev_name = NULL;
    /* the crop really used by the GPU is reported with this id */
    elem_params.convert.elem_id = INF_COMMON_CONVERT_ELEM_ID;
    elem_params.convert.out_buf.width = CROP_SIZE_LEFT;
    elem_params.convert.out_buf.height = CROP_SIZE_TOP;
    /* Convert first to RGB565 as VGLite output requirement of 64 bytes for RGB888
     * cannot work with an unaligned crop to 64 pixels 
     * Also cannot avoid color conversion in this element because VGLite does 
     * not support YUYV output */
    elem_params.convert.pixel_format = MPP_PIXEL_RGB565;
    elem_params.convert.ops = MPP_CONVERT_COLOR;

    elem_params.convert.crop.top = CROP_TOP;
    elem_params.convert.crop.bottom = CROP_TOP + CROP_SIZE_TOP - 1;
    elem_params.convert.crop.left = CROP_LEFT;
    elem_params.convert.crop.right = CROP_LEFT + CROP_SIZE_LEFT - 1;
    elem_params.convert.ops |= MPP_CONVERT_CROP;

#ifndef APP_SKIP_CONVERT_FOR_DISPLAY
    elem_params.convert.flip = APP_SRC_DISPLAY_FLIP;
    elem_params.convert.ops |=  MPP_CONVERT_ROTATE;
#endif

    elem_params.convert.stripe_in = stripe_mode;
    elem_params.convert.stripe_out = false;
    elem_params.stats = convert_stats;

    int ret = mpp_element_add(mp_split, MPP_ELEMENT_CONVERT, &elem_params, NULL);
    if (ret) {
        MPP_LOGE("Failed to add element inf common CONVERT");
        return ret;
    }
    return 0;
}

static int add_blaze_detector_convert_element(mpp_t mp_split, bool stripe_mode, mpp_stats_t *convert_stats)
{
    mpp_element_params_t elem_params;
    memset(&elem_params, 0, sizeof(elem_params));

    elem_params.convert.dev_name = NULL;
    elem_params.convert.out_buf.width = BLAZE_DETECTOR_WIDTH;
    elem_params.convert.out_buf.height = BLAZE_DETECTOR_HEIGHT;
    elem_params.convert.pixel_format = MPP_PIXEL_RGB;
    elem_params.convert.ops = MPP_CONVERT_COLOR;

    elem_params.convert.scale.width = BLAZE_DETECTOR_WIDTH;
    elem_params.convert.scale.height = BLAZE_DETECTOR_HEIGHT;
    elem_params.convert.ops |= MPP_CONVERT_SCALE;

    elem_params.convert.stripe_in = stripe_mode;
    elem_params.convert.stripe_out = false;
    elem_params.stats = convert_stats;

    int ret = mpp_element_add(mp_split, MPP_ELEMENT_CONVERT, &elem_params, NULL);
    if (ret) {
        MPP_LOGE("Failed to add element blaze detector CONVERT");
        return ret;
    }
    return 0;
}

static int add_blaze_detector_inference_element(mpp_t mp_bg, user_data_t *user_data, mpp_stats_t *blaze_stats)
{
    mpp_element_params_t blaze_detector_params;
    memset(&blaze_detector_params, 0 , sizeof(mpp_element_params_t));

    blaze_detector_params.ml_inference.model_data = blaze_detector_data;
    blaze_detector_params.ml_inference.model_size = blaze_detector_data_len;
    blaze_detector_params.ml_inference.model_id   = BLAZE_DETECTOR_MODEL_ID;
    blaze_detector_params.ml_inference.model_input_mean = BLAZE_DETECTOR_INPUT_MEAN;
    blaze_detector_params.ml_inference.model_input_std = BLAZE_DETECTOR_INPUT_STD;
    blaze_detector_params.ml_inference.inference_params.num_inputs = 1;
    blaze_detector_params.ml_inference.inference_params.num_outputs = 2;
    blaze_detector_params.ml_inference.tensor_order = MPP_TENSOR_ORDER_NHWC;
    blaze_detector_params.ml_inference.type = MPP_INFERENCE_TYPE_TFLITE;
    blaze_detector_params.stats = blaze_stats;

    int ret = mpp_element_add(mp_bg, MPP_ELEMENT_INFERENCE, &blaze_detector_params, &user_data->blaze_palm_elem);
    if (ret) {
        MPP_LOGE("Failed to add element MPP_ELEMENT_INFERENCE");
        return ret;
    }
    return 0;
}

static int add_blaze_detector_nullsink(mpp_t mp_bg)
{
    int ret = mpp_nullsink_add(mp_bg);
    if (ret) {
        MPP_LOGE("Failed to add NULL sink");
    }
    return ret;
}

static int add_landmark_convert_element(mpp_t mp_split, bool stripe_mode, user_data_t *user_data, mpp_stats_t *convert_stats)
{
    memset(&user_data->landmark_input_convert_params[0], 0, sizeof(user_data->landmark_input_convert_params));

    for (int i = 0; i < MAX_PROCESSED_HANDS; i++) {
        memset(&user_data->landmark_input_convert_params[i], 0, sizeof(mpp_element_params_t));
        user_data->landmark_input_convert_params[i].convert.dev_name = NULL;
        user_data->landmark_input_convert_params[i].convert.elem_id = HAND_LANDMARK_CONVERT_ELEM_ID;
        user_data->landmark_input_convert_params[i].convert.out_buf.width = HAND_LANDMARK_WIDTH;
        user_data->landmark_input_convert_params[i].convert.out_buf.height = HAND_LANDMARK_HEIGHT;
        user_data->landmark_input_convert_params[i].convert.pixel_format = MPP_PIXEL_RGB;
        user_data->landmark_input_convert_params[i].convert.ops = MPP_CONVERT_COLOR;

        user_data->landmark_input_convert_params[i].convert.crop.top = 0;
        user_data->landmark_input_convert_params[i].convert.crop.bottom = CROP_SIZE_TOP - 1;
        user_data->landmark_input_convert_params[i].convert.crop.left = 0;
        user_data->landmark_input_convert_params[i].convert.crop.right = CROP_SIZE_LEFT - 1;
        user_data->landmark_input_convert_params[i].convert.ops |= MPP_CONVERT_CROP;

        user_data->landmark_input_convert_params[i].convert.scale.width = HAND_LANDMARK_WIDTH;
        user_data->landmark_input_convert_params[i].convert.scale.height = HAND_LANDMARK_HEIGHT;
        user_data->landmark_input_convert_params[i].convert.ops |= MPP_CONVERT_SCALE;

        user_data->landmark_input_convert_params[i].convert.stripe_in = stripe_mode;
        user_data->landmark_input_convert_params[i].convert.stripe_out = false;
        user_data->landmark_input_convert_params[i].stats = convert_stats;
    }

    int ret = mpp_multipass_element_add(mp_split, MPP_ELEMENT_CONVERT,
                                        &user_data->landmark_input_convert_params[0],
                                        MAX_PROCESSED_HANDS,
                                        &user_data->landmark_input_convert_elem);
    if (ret) {
        MPP_LOGE("Failed to add element landmark CONVERT");
        return ret;
    }
    return 0;
}

static int add_hand_landmark_inference_element(mpp_t mp_bg, user_data_t *user_data, mpp_stats_t *landmark_stats)
{
    mpp_element_params_t hand_landmark_params;
    memset(&hand_landmark_params, 0, sizeof(mpp_element_params_t));

    hand_landmark_params.ml_inference.model_data = hand_landmark_data;
    hand_landmark_params.ml_inference.model_size = hand_landmark_data_len;
    hand_landmark_params.ml_inference.model_id   = HANDLANDMARK_MODEL_ID;
    hand_landmark_params.ml_inference.tensor_order = MPP_TENSOR_ORDER_NHWC;
    hand_landmark_params.ml_inference.model_input_mean = HAND_LANDMARK_INPUT_MEAN;
    hand_landmark_params.ml_inference.model_input_std = HAND_LANDMARK_INPUT_STD;
    hand_landmark_params.ml_inference.type = MPP_INFERENCE_TYPE_TFLITE;
    hand_landmark_params.ml_inference.inference_params.num_inputs = 1;
    hand_landmark_params.ml_inference.inference_params.num_outputs = 4;
    hand_landmark_params.stats = landmark_stats;

    int ret = mpp_element_add(mp_bg, MPP_ELEMENT_INFERENCE, &hand_landmark_params, &user_data->hand_ldmk_elem);
    if (ret) {
        MPP_LOGE("Failed to add element VALGO_TFLite");
        return ret;
    }
    return 0;
}

static int add_gesture_embedder_inference_element(mpp_t mp_bg, user_data_t *user_data, mpp_stats_t *embedder_stats)
{
    mpp_element_params_t gesture_embedder_params;
    memset(&gesture_embedder_params, 0, sizeof(mpp_element_params_t));

    gesture_embedder_params.ml_inference.model_data = gesture_embedder_data;
    gesture_embedder_params.ml_inference.model_size = gesture_embedder_data_len;
    gesture_embedder_params.ml_inference.model_id   = GESTURE_EMBEDDER_MODEL_ID;
    gesture_embedder_params.ml_inference.tensor_order = MPP_TENSOR_ORDER_NHWC;
    gesture_embedder_params.ml_inference.model_input_mean = 0;
    gesture_embedder_params.ml_inference.model_input_std = 1;
    gesture_embedder_params.ml_inference.type = MPP_INFERENCE_TYPE_TFLITE;
    gesture_embedder_params.ml_inference.inference_params.num_inputs = 1;
    gesture_embedder_params.ml_inference.inference_params.num_outputs = 1;
    gesture_embedder_params.stats = embedder_stats;

    int ret = mpp_element_add(mp_bg, MPP_ELEMENT_INFERENCE, &gesture_embedder_params, &user_data->gesture_emb_elem);
    if (ret) {
        MPP_LOGE("Failed to add element VALGO_TFLite");
        return ret;
    }
    return 0;
}

static int add_gesture_classifier_inference_element(mpp_t mp_bg, user_data_t *user_data, mpp_stats_t *classifier_stats)
{
    mpp_element_params_t gesture_classifier_params;
    memset(&gesture_classifier_params, 0, sizeof(mpp_element_params_t));

    gesture_classifier_params.ml_inference.model_data = canned_gesture_classifier_data;
    gesture_classifier_params.ml_inference.model_size = canned_gesture_classifier_data_len;
    gesture_classifier_params.ml_inference.model_id   = GESTURE_CLASSIFIER_MODEL_ID;
    gesture_classifier_params.ml_inference.tensor_order = MPP_TENSOR_ORDER_NHWC;
    gesture_classifier_params.ml_inference.model_input_mean = 0;
    gesture_classifier_params.ml_inference.model_input_std = 1;
    gesture_classifier_params.ml_inference.type = MPP_INFERENCE_TYPE_TFLITE;
    gesture_classifier_params.ml_inference.inference_params.num_inputs = 1;
    gesture_classifier_params.ml_inference.inference_params.num_outputs = 1;
    gesture_classifier_params.stats = classifier_stats;

    int ret = mpp_element_add(mp_bg, MPP_ELEMENT_INFERENCE, &gesture_classifier_params, &user_data->gesture_cls_elem);
    if (ret) {
        MPP_LOGE("Failed to add element VALGO_TFLite");
        return ret;
    }
    return 0;
}

static int add_landmark_nullsink(mpp_t mp_bg_ldmk)
{
    int ret = mpp_nullsink_add(mp_bg_ldmk);
    if (ret) {
        MPP_LOGE("Failed to add NULL sink");
    }
    return ret;
}

static int add_display_convert_element(mpp_t mp, mpp_stats_t *convert_stats)
{
#ifdef APP_SKIP_CONVERT_FOR_DISPLAY
    return 0; // Skip if conversion not needed
#else
    mpp_element_params_t elem_params;
    memset(&elem_params, 0, sizeof(elem_params));

    elem_params.convert.dev_name = NULL;
    elem_params.convert.out_buf.width = APP_CAMERA_WIDTH;
    elem_params.convert.out_buf.height = APP_CAMERA_HEIGHT;
    elem_params.convert.pixel_format = APP_DISPLAY_FORMAT;
    elem_params.convert.ops = MPP_CONVERT_COLOR;
    elem_params.convert.flip = APP_SRC_DISPLAY_FLIP;
    elem_params.convert.ops |=  MPP_CONVERT_ROTATE;
    elem_params.stats = convert_stats;

    int ret = mpp_element_add(mp, MPP_ELEMENT_CONVERT, &elem_params, NULL);
    if (ret) {
        MPP_LOGE("Failed to add element display CONVERT");
        return ret;
    }
    return 0;
#endif
}

static int add_labeled_rectangle_element(mpp_t mp, user_data_t *user_data, mpp_stats_t *labels_stats)
{
    memset(&user_data->label_rect_params, 0, sizeof(user_data->label_rect_params));
    memset(&user_data->rectangles, 0, sizeof(user_data->rectangles));

    user_data->label_rect_params.labels.max_rect = MAX_LABEL_RECTS;
    user_data->label_rect_params.labels.detected_rect = 1;
    user_data->label_rect_params.labels.rectangles = user_data->rectangles;
    user_data->label_rect_params.labels.max_landmk = MAX_LABEL_RECTS * MAX_LANDMARKS;

    /* Add detection zone box */
    user_data->rectangles[0].top    = DETECTION_ZONE_RECT_TOP;
    user_data->rectangles[0].left   = DETECTION_ZONE_RECT_LEFT;
    user_data->rectangles[0].bottom = DETECTION_ZONE_RECT_TOP + DETECTION_ZONE_RECT_HEIGHT;
    user_data->rectangles[0].right  = DETECTION_ZONE_RECT_LEFT + DETECTION_ZONE_RECT_WIDTH;
    user_data->rectangles[0].line_width = RECT_LINE_WIDTH;
    user_data->rectangles[0].line_color.rgb.G = 0xff;
    strcpy((char *)user_data->rectangles[0].label, "Detection zone");

    user_data->label_rect_params.stats = labels_stats;

    int ret = mpp_element_add(mp, MPP_ELEMENT_LABELED_RECTANGLE, &user_data->label_rect_params, &user_data->label_rect_elem);
    if (ret) {
        MPP_LOGE("Failed to add element LABELED_RECTANGLE (0x%x)", ret);
        return ret;
    }

    user_data->mp = mp;
    return 0;
}

#if !DISPLAY_TEXT
static int add_display_rotate_element(mpp_t mp, mpp_stats_t *rotate_stats)
{
#ifdef APP_SKIP_CONVERT_FOR_DISPLAY
    return 0;
#else
    if (APP_DISPLAY_LANDSCAPE_ROTATE == ROTATE_0) {
        return 0; // No rotation needed
    }

    mpp_element_params_t elem_params;
    memset(&elem_params, 0, sizeof(elem_params));

    elem_params.convert.out_buf.width = APP_DISPLAY_WIDTH;
    elem_params.convert.out_buf.height = APP_DISPLAY_HEIGHT;
    elem_params.convert.angle = APP_DISPLAY_LANDSCAPE_ROTATE;
    elem_params.convert.ops = MPP_CONVERT_ROTATE;

#ifdef SCALED_VIEW
    elem_params.convert.scale.width =  SCALED_VIEW_WIDTH;
    elem_params.convert.scale.height = SCALED_VIEW_HEIGHT;
    elem_params.convert.ops |= MPP_CONVERT_SCALE;
#endif

    if (APP_DISPLAY_LANDSCAPE_ROTATE == ROTATE_270)
    {
        elem_params.convert.out_window.left = 0;
#ifdef SCALED_VIEW
        elem_params.convert.out_window.top = APP_DISPLAY_HEIGHT - SCALED_VIEW_HEIGHT - 1;
#else
        elem_params.convert.out_window.top = APP_DISPLAY_HEIGHT - (int)(APP_DISPLAY_WIDTH * ((float)APP_CAMERA_WIDTH/APP_CAMERA_HEIGHT));
#endif
        elem_params.convert.ops |= MPP_CONVERT_OUT_WINDOW;
    }

    elem_params.stats = rotate_stats;

    int ret = mpp_element_add(mp, MPP_ELEMENT_CONVERT, &elem_params, NULL);
    if (ret) {
        MPP_LOGE("Failed to add element display rotate CONVERT");
        return ret;
    }
    return 0;
#endif
}
#else
static int add_compose_element(mpp_t mp, user_data_t *user_data, text_info_t *txt_info, mpp_stats_t *compose_stats)
{
    static mpp_element_params_t elem_params_compose;
    memset(&elem_params_compose, 0, sizeof(mpp_element_params_t));
    elem_params_compose.stats = compose_stats;

    init_text_area(g_text_img, sizeof(g_text_img), txt_info);

    /* Output params */
    elem_params_compose.compose.out_angle = APP_DISPLAY_LANDSCAPE_ROTATE;
    elem_params_compose.compose.out_flip = FLIP_NONE;
    elem_params_compose.compose.out_format = APP_DISPLAY_FORMAT;
    elem_params_compose.compose.out_width = APP_DISPLAY_WIDTH;
    elem_params_compose.compose.out_height = APP_DISPLAY_HEIGHT;

    /* Set number of images to compose */
    elem_params_compose.compose.nb_images = COMPOSE_MAX_IMAGES;

    /* Allocate memory for image list */
    static mpp_img_compose_param_t compose_images[COMPOSE_MAX_IMAGES];
    memset(compose_images, 0, sizeof(compose_images));
    elem_params_compose.compose.image_list = compose_images;

    /* Configure text image using rotation-derived macros */
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].width = TEXT_WIDTH;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].height = TEXT_HEIGHT;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].format = MPP_PIXEL_RGB565;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].buffer = g_text_img;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].dest_area.left   = TEXT_LEFT_POS;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].dest_area.top    = TEXT_TOP_POS;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].dest_area.right  = TEXT_RIGHT_POS;
    elem_params_compose.compose.image_list[COMPOSE_TEXT_INDEX].dest_area.bottom = TEXT_BOTTOM_POS;

#if (DEBUG_PREVIEW_RECOGNITION == 1)
    /* Configure inference preview image slot */
    elem_params_compose.compose.image_list[COMPOSE_INFPVW_INDEX].width  = INFPVW_WIDTH;
    elem_params_compose.compose.image_list[COMPOSE_INFPVW_INDEX].height = INFPVW_HEIGHT;
    elem_params_compose.compose.image_list[COMPOSE_INFPVW_INDEX].format = MPP_PIXEL_RGB;
    elem_params_compose.compose.image_list[COMPOSE_INFPVW_INDEX].buffer = g_inf_img;
    elem_params_compose.compose.image_list[COMPOSE_INFPVW_INDEX].dest_area.left   = INFPVW_LEFT_POS;
    elem_params_compose.compose.image_list[COMPOSE_INFPVW_INDEX].dest_area.top    = INFPVW_TOP_POS;
    elem_params_compose.compose.image_list[COMPOSE_INFPVW_INDEX].dest_area.right  = INFPVW_RIGHT_POS;
    elem_params_compose.compose.image_list[COMPOSE_INFPVW_INDEX].dest_area.bottom = INFPVW_BOTTOM_POS;
    /* Store pointers so the event listener can update the INFPVW slot at runtime */
    user_data->inference_view    = g_inf_img;
    user_data->p_params_compose  = &elem_params_compose;
#endif

    /* Video input area in canvas coordinates */
    elem_params_compose.compose.input_area.left   = COMPOSE_INPUT_AREA_LEFT;
    elem_params_compose.compose.input_area.top    = COMPOSE_INPUT_AREA_TOP;
    elem_params_compose.compose.input_area.right  = COMPOSE_INPUT_AREA_RIGHT;
    elem_params_compose.compose.input_area.bottom = COMPOSE_INPUT_AREA_BOTTOM;

    int ret = mpp_element_add(mp, MPP_ELEMENT_IMG_COMPOSE, &elem_params_compose, &user_data->compose_elem);
    if (ret) {
        MPP_LOGE("Failed to add element IMG_COMPOSE (0x%x)", ret);
        return ret;
    }
    return 0;
}
#endif

static int add_display_element(mpp_t mp, bool stripe_mode)
{
    mpp_display_params_t disp_params;
    memset(&disp_params, 0 , sizeof(disp_params));
    disp_params.format = APP_DISPLAY_FORMAT;
    disp_params.width  = APP_DISPLAY_WIDTH;
    disp_params.height = APP_DISPLAY_HEIGHT;
    disp_params.stripe = stripe_mode;
#ifdef APP_SKIP_CONVERT_FOR_DISPLAY
    disp_params.rotate = APP_DISPLAY_LANDSCAPE_ROTATE;
#endif

    int ret = mpp_display_add(mp, s_display_name, &disp_params);
    if (ret) {
        MPP_LOGE("Failed to add display %s", s_display_name);
        return ret;
    }
    return 0;
}

/*******************************************************************************
 * Helper Functions for Pipeline Initialization
 ******************************************************************************/

static void print_configuration_info(void)
{
    MPP_LOG("[%s]", mpp_get_version());
    MPP_LOG("Inference Engine: TensorFlow-Lite Micro");

    /* Print camera parameters */
    MPP_LOG("=== Camera Parameters ===");
    MPP_LOG("APP_CAMERA_WIDTH: %d", APP_CAMERA_WIDTH);
    MPP_LOG("APP_CAMERA_HEIGHT: %d", APP_CAMERA_HEIGHT);

    /* Print model input dimensions */
    MPP_LOG("=== Model Input Dimensions ===");
    MPP_LOG("BLAZE_DETECTOR_WIDTH: %d", BLAZE_DETECTOR_WIDTH);
    MPP_LOG("BLAZE_DETECTOR_HEIGHT: %d", BLAZE_DETECTOR_HEIGHT);

    /* Print display dimensions */
    MPP_LOG("=== Display Dimensions ===");
    MPP_LOG("DISPLAY_SMALL_DIM: %d", (int)DISPLAY_SMALL_DIM);
    MPP_LOG("DISPLAY_LARGE_DIM: %d", (int)DISPLAY_LARGE_DIM);
    MPP_LOG("APP_DISPLAY_WIDTH: %d", (int)APP_DISPLAY_WIDTH);
    MPP_LOG("APP_DISPLAY_HEIGHT: %d", (int)APP_DISPLAY_HEIGHT);
    MPP_LOG("SWAP_DIMS: %d", SWAP_DIMS);

    /* Print detection zone parameters */
    MPP_LOG("=== Detection Zone Parameters ===");
    MPP_LOG("DETECTION_ZONE_RECT_WIDTH: %d", (int)DETECTION_ZONE_RECT_WIDTH);
    MPP_LOG("DETECTION_ZONE_RECT_HEIGHT: %d", (int)DETECTION_ZONE_RECT_HEIGHT);
    MPP_LOG("DETECTION_ZONE_RECT_LEFT: %d", (int)DETECTION_ZONE_RECT_LEFT);
    MPP_LOG("DETECTION_ZONE_RECT_TOP: %d", (int)DETECTION_ZONE_RECT_TOP);

    /* Print crop parameters */
    MPP_LOG("=== Crop Parameters ===");
    MPP_LOG("CROP_SIZE_LEFT: %d", (int)CROP_SIZE_LEFT);
    MPP_LOG("CROP_SIZE_TOP: %d", (int)CROP_SIZE_TOP);
    MPP_LOG("CROP_LEFT: %d", (int)CROP_LEFT);
    MPP_LOG("CROP_TOP: %d", (int)CROP_TOP);

    /* Print boxes offset parameters */
    MPP_LOG("=== Boxes Offset Parameters ===");
    MPP_LOG("BOXES_OFFSET_LEFT: %d", (int)BOXES_OFFSET_LEFT);
    MPP_LOG("BOXES_OFFSET_TOP: %d", (int)BOXES_OFFSET_TOP);
}

static int init_mpp_api(mpp_api_params_t *api_param, mpp_stats_t *api_stats)
{
    memset(api_param, 0, sizeof(mpp_api_params_t));
    memset(api_stats, 0, sizeof(mpp_stats_t));

#if ((defined APP_RC_CYCLE_INC) && (defined APP_RC_CYCLE_MIN))
    /* fine-tune RC cycle for stripe mode */
    api_param->rc_cycle_inc = APP_RC_CYCLE_INC;
    api_param->rc_cycle_min = APP_RC_CYCLE_MIN;
#endif
    api_param->stats = api_stats;

#ifdef APP_PIPELINE_TASK_MAX_PRIO
    /* Keep pipeline task max priority strictly below the shell and serial-manager
     * (SHELL_TASK_PRIORITY=2 OSA = FreeRTOS priority 5). With APP_PIPELINE_TASK_MAX_PRIO=4
     * the pipeline runs at FreeRTOS 4/3/2, leaving the shell at 5 to always win the CPU
     * when input bytes arrive, so RX is never starved. */
    api_param->pipeline_task_max_prio = APP_PIPELINE_TASK_MAX_PRIO;
#endif

    int ret = mpp_api_init(api_param);
    if (ret) {
        MPP_LOGE("Failed to initialize MPP API");
    }
    return ret;
}

static mpp_t create_main_pipeline(user_data_t *user_data, mpp_stats_t *mpp_stats)
{
    mpp_params_t mpp_params;
    memset(&mpp_params, 0, sizeof(mpp_params));
    memset(mpp_stats, 0, sizeof(mpp_stats_t));

    mpp_params.evt_callback_f = &mpp_event_listener;
    mpp_params.mask = MPP_EVENT_ALL;
    mpp_params.cb_userdata = user_data;
    mpp_params.exec_flag = MPP_EXEC_RC;
    mpp_params.stats = mpp_stats;

    int ret;
    mpp_t mp = mpp_create(&mpp_params, &ret);
    if (mp == MPP_INVALID) {
        MPP_LOGE("Failed to create main pipeline");
    }
    return mp;
}

static int create_split_pipelines(mpp_t mp, user_data_t *user_data, mpp_t *mp_split,
                                   mpp_stats_t *mpp_split_stats)
{
    mpp_params_t mpp_params_split;

    memset(mpp_split_stats, 0, sizeof(mpp_stats_t));

    mpp_params_split.evt_callback_f = &mpp_event_listener;
    mpp_params_split.mask = MPP_EVENT_ALL;
    mpp_params_split.cb_userdata = user_data;
    mpp_params_split.exec_flag = MPP_EXEC_RC;
    mpp_params_split.stats = mpp_split_stats;

    int ret = mpp_split(mp, 1, &mpp_params_split, mp_split);
    if (ret) {
        MPP_LOGE("Failed to split pipeline");
    }
    return ret;
}

static int create_split_preempt_pipelines(mpp_t mp, user_data_t *user_data, mpp_t *mp_split,
                                   mpp_stats_t *mpp_split_stats)
{
    mpp_params_t mpp_params_split;

    memset(mpp_split_stats, 0, sizeof(mpp_stats_t));

    mpp_params_split.evt_callback_f = &mpp_event_listener;
    mpp_params_split.mask = MPP_EVENT_ALL;
    mpp_params_split.cb_userdata = user_data;
    mpp_params_split.exec_flag = MPP_EXEC_PREEMPT;
    mpp_params_split.stats = mpp_split_stats;

    int ret = mpp_split(mp, 1, &mpp_params_split, mp_split);
    if (ret) {
        MPP_LOGE("Failed to split pipeline");
    }
    return ret;
}

static int create_blaze_detector_background_pipeline(mpp_t mp_split, user_data_t *user_data,
                                                      mpp_t *mp_bg, mpp_stats_t *mpp_stats_blaze)
{
    mpp_params_t mpp_params;
    memset(&mpp_params, 0, sizeof(mpp_params_t));
    memset(mpp_stats_blaze, 0, sizeof(mpp_stats_t));

    mpp_params.evt_callback_f = &mpp_event_listener;
    mpp_params.mask = MPP_EVENT_ALL;
    mpp_params.cb_userdata = user_data;
    mpp_params.exec_flag = MPP_EXEC_PREEMPT;
    mpp_params.stats = mpp_stats_blaze;

    int ret = mpp_background(mp_split, &mpp_params, mp_bg);
    if (ret) {
        MPP_LOGE("Failed to create background pipeline for blaze detector");
    }
    return ret;
}

static void enable_stats(void)
{
    mpp_stats_enable(MPP_STATS_GRP_API);
    mpp_stats_enable(MPP_STATS_GRP_MPP);
    mpp_stats_enable(MPP_STATS_GRP_ELEMENT);
}

static int start_pipelines(mpp_t mp, mpp_t mp_split, mpp_t mp_bg, mpp_t mp_split_pr)
{
    int ret;

    /* start preempt-able pipeline branch for blaze detector */
    ret = mpp_start(mp_bg, 0, false);
    if (ret) {
        MPP_LOGE("Failed to start blaze detector preempt-able pipeline branch");
        return ret;
    }

    /* start preempt-able pipeline branch for landmark */
    ret = mpp_start(mp_split_pr, 0, false);
    if (ret) {
        MPP_LOGE("Failed to start landmark preempt-able pipeline branch");
        return ret;
    }

    /* start blaze detector input convert pipeline branch */
    ret = mpp_start(mp_split, 0, false);
    if (ret) {
        MPP_LOGE("Failed to start blaze detector input pipeline branch");
        return ret;
    }

    /* Stop pipeline branch for hand landmark detection
     * It will be started only when hand is detected
     * It is still started above just to set the correct oper_status,
     * so it can be started later */
    ret = mpp_stop(mp_bg);
    if (ret) {
        MPP_LOGE("Failed to stop landmark input pipeline branch");
        return ret;
    }

    /* start main pipeline branch */
    ret = mpp_start(mp, 1, false);
    if (ret) {
        MPP_LOGE("Failed to start main pipeline branch");
        return ret;
    }

    return 0;
}
/*
 * Build and start the full gesture recognition pipeline.
 * Returns 0 on success, non-zero on failure.
 * All pipeline-related static state lives here.
 */
static int gesture_recognition_pipeline_start(user_data_t *user_data,
                                               stats_collection_t *stats,
                                               text_info_t *txt_info,
                                               bool stripe_mode)
{
    int ret;

    /* Mutex protecting results shared between pipeline tasks and print task */
    if (gesture_results_lock_create(user_data) != 0) {
        MPP_LOGE("Failed to create gesture results lock");
        return -1;
    }

    /* Initialize MPP API */
    static mpp_api_params_t api_param;
    static mpp_stats_t api_stats;
    ret = init_mpp_api(&api_param, &api_stats);
    if (ret)
        return ret;
    stats->api_stats = &api_stats;

    /* Create main pipeline */
    static mpp_stats_t mpp_stats;
    mpp_t mp = create_main_pipeline(user_data, &mpp_stats);
    if (mp == MPP_INVALID)
        return -1;
    stats->mpp_stats = &mpp_stats;

    /* Add camera element (handle kept to allow static image changes) */
    ret = add_camera_element(mp, stripe_mode, &user_data->cam_elem);
    if (ret)
        return ret;

    /* Add JPEG decoder if needed */
    static mpp_stats_t decoder_stats;
    ret = add_jpeg_decoder_element(mp, &decoder_stats);
    if (ret)
        return ret;
    stats->decoder_stats = &decoder_stats;

    /* Create split pipelines */
    mpp_t mp_split;
    static mpp_stats_t mpp_split_stats;
    ret = create_split_pipelines(mp, user_data, &mp_split, &mpp_split_stats);
    if (ret)
        return ret;
    stats->mpp_split_stats = &mpp_split_stats;

    /* Add common inference convert element */
    static mpp_stats_t convert_inf_common_stats;
    ret = add_inf_common_convert_element(mp_split, stripe_mode, &convert_inf_common_stats);
    if (ret)
        return ret;
    stats->convert_inf_common_stats = &convert_inf_common_stats;

    user_data->common_inf_input_convert_mp = mp_split;

    /* Create split preempt pipelines */
    mpp_t mp_split_pr;
    static mpp_stats_t mpp_split_stats_pr;
    ret = create_split_preempt_pipelines(mp_split, user_data, &mp_split_pr, &mpp_split_stats_pr);
    if (ret)
        return ret;
    stats->mpp_split_stats_pr = &mpp_split_stats_pr;

    /* Create background pipeline for blaze detector */
    mpp_t mp_bg;
    static mpp_stats_t mpp_stats_blaze;
    ret = create_blaze_detector_background_pipeline(mp_split, user_data, &mp_bg, &mpp_stats_blaze);
    if (ret)
        return ret;
    stats->mpp_stats_blaze = &mpp_stats_blaze;

    /* Add blaze detector convert element */
    static mpp_stats_t convert_blaze_stats;
    ret = add_blaze_detector_convert_element(mp_split_pr, stripe_mode, &convert_blaze_stats);
    if (ret)
        return ret;
    stats->convert_blaze_stats = &convert_blaze_stats;

    /* Add blaze detector inference element */
    static mpp_stats_t blaze_detector_stats;
    ret = add_blaze_detector_inference_element(mp_split_pr, user_data, &blaze_detector_stats);
    if (ret)
        return ret;
    stats->blaze_detector_stats = &blaze_detector_stats;

    /* Add null sink for blaze detector */
    ret = add_blaze_detector_nullsink(mp_split_pr);
    if (ret)
        return ret;

    user_data->blaze_detector_mp = mp_split_pr;

    /* Add landmark convert element */
    static mpp_stats_t convert_hand_ldmk_stats;
    ret = add_landmark_convert_element(mp_bg, stripe_mode, user_data, &convert_hand_ldmk_stats);
    if (ret)
        return ret;
    stats->convert_hand_ldmk_stats = &convert_hand_ldmk_stats;

    /* Add hand landmark inference element */
    static mpp_stats_t hand_landmark_stats;
    ret = add_hand_landmark_inference_element(mp_bg, user_data, &hand_landmark_stats);
    if (ret)
        return ret;
    stats->hand_landmark_stats = &hand_landmark_stats;

    user_data->landmark_mp = mp_bg;

    /* Add gesture embedder inference element */
    static mpp_stats_t gesture_embedder_stats;
    ret = add_gesture_embedder_inference_element(mp_bg, user_data, &gesture_embedder_stats);
    if (ret)
        return ret;
    stats->gesture_embedder_stats = &gesture_embedder_stats;

    /* Add gesture classifier inference element */
    static mpp_stats_t gesture_classifier_stats;
    ret = add_gesture_classifier_inference_element(mp_bg, user_data, &gesture_classifier_stats);
    if (ret)
        return ret;
    stats->gesture_classifier_stats = &gesture_classifier_stats;

    /* Add null sink for landmark detection */
    ret = add_landmark_nullsink(mp_bg);
    if (ret)
        return ret;

    /* Add display convert element */
    static mpp_stats_t convert_display_stats;
    ret = add_display_convert_element(mp, &convert_display_stats);
    if (ret)
        return ret;
    stats->convert_display_stats = &convert_display_stats;

    /* Add labeled rectangle element */
    static mpp_stats_t labels_stats;
    ret = add_labeled_rectangle_element(mp, user_data, &labels_stats);
    if (ret)
        return ret;
    stats->labels_stats = &labels_stats;

#if !DISPLAY_TEXT
    /* Add display rotate element */
    static mpp_stats_t rotate_stats;
    ret = add_display_rotate_element(mp, &rotate_stats);
    if (ret)
        return ret;
    stats->rotate_stats = &rotate_stats;
#else
    /* Add compose element */
    static mpp_stats_t compose_stats;
    ret = add_compose_element(mp, user_data, txt_info, &compose_stats);
    if (ret)
        return ret;
    stats->compose_stats = &compose_stats;
#endif

    /* Add display element */
    ret = add_display_element(mp, stripe_mode);
    if (ret)
        return ret;

    /* Enable statistics */
    enable_stats();

    /* Start all pipelines */
    ret = start_pipelines(mp, mp_split, mp_bg, mp_split_pr);
    return ret;
}

/*
 * Restart all pipeline branches that were stopped by gesture_recognition_pipeline_stop().
 * Does NOT rebuild or re-initialize anything - only calls mpp_start on each branch.
 */
static int gesture_recognition_pipeline_restart(user_data_t *user_data)
{
    int ret;

    ret = mpp_start(user_data->blaze_detector_mp, 0, false);
    if (ret) {
        MPP_LOGE("Failed to restart blaze detector background pipeline");
        return ret;
    }

    ret = mpp_start(user_data->common_inf_input_convert_mp, 0, false);
    if (ret) {
        MPP_LOGE("Failed to restart blaze detector input pipeline");
        return ret;
    }

    ret = mpp_start(user_data->mp, 0, false);
    if (ret) {
        MPP_LOGE("Failed to restart main pipeline");
        return ret;
    }

    return 0;
}

/*
 * Stop all running pipeline branches.
 * Pipelines remain built in memory and can be restarted cheaply.
 *
 * Order matters: stop the main RC pipeline first so it stops feeding frames
 * to the branches. Only then stop the individual branches. Stopping branches
 * while the RC is still running causes long contention that can starve the
 * shell serial manager and corrupt console state.
 */
static void gesture_recognition_pipeline_stop(user_data_t *user_data)
{
    /* First, stop any secondary branch pipelines that are still running. */
    if (mpp_is_running(user_data->landmark_mp))
        mpp_stop(user_data->landmark_mp);
    if (mpp_is_running(user_data->blaze_detector_mp))
        mpp_stop(user_data->blaze_detector_mp);
    /* This second stop is needed because the landmark_mp and
     * blaze_detectore_mp are starting/stopping each other, so
     * the moment the mmp_is_running check is made, the pipeline
     * might not be yet started by the other pipeline */
    if (mpp_is_running(user_data->landmark_mp))
        mpp_stop(user_data->landmark_mp);
    if (mpp_is_running(user_data->common_inf_input_convert_mp))
        mpp_stop(user_data->common_inf_input_convert_mp);
    /* Now, stop the main pipeline branch */
    mpp_stop(user_data->mp);
}

/*
 * Fully destroy the pipeline and MPP API control tasks.
 * Prints heap usage delta to detect leaks. After this call the pipeline
 * state is IDLE and gesture_recognition_pipeline_start must be called again
 * before the app can run.
 */
static void gesture_recognition_pipeline_deinit(user_data_t *user_data, uint32_t pre_init_free_heap, shell_handle_t shellHandle)
{
    mpp_destroy(user_data->mp);
    mpp_api_ctl_tasks_destroy();
    /* Free the results lock before reading the heap, it was allocated after
     * pre_init_free_heap was taken */
    gesture_results_lock_destroy(user_data);

    uint32_t post_deinit_free_heap = mpp_get_free_heap();
    MPP_LOG("");
    MPP_LOG("=== Heap stats after de-init ===");
    MPP_LOG("Free heap before init : %u bytes", pre_init_free_heap);
    MPP_LOG("Free heap after deinit: %u bytes", post_deinit_free_heap);
    if (post_deinit_free_heap >= pre_init_free_heap) {
        MPP_LOG("All heap freed successfully");
    } else {
        MPP_LOG("WARNING: unfreed heap: %u bytes",
               (uint32_t)(pre_init_free_heap - post_deinit_free_heap));
    }

    /* Reset user_data so the pipeline can be rebuilt on next START */
    memset(user_data, 0, sizeof(user_data_t));
}

#ifdef USE_STATIC_IMAGE
/*
 * Change the image fed by the static image element.
 * The new image is selected by its index in s_static_images[]. The update is
 * applied while the pipeline is running. On error the current image is kept.
 */
static void gesture_static_image_change(user_data_t *user_data, uint32_t index, shell_handle_t shellHandle)
{
    if (index >= STATIC_IMAGE_NUM)
    {
        MPP_LOG("Invalid image index %u, valid range is [0..%u]",
               (unsigned int)index, (unsigned int)(STATIC_IMAGE_NUM - 1));
        return;
    }

    if (index == s_crt_static_image)
    {
        MPP_LOG("Image %u (%s) is already selected",
               (unsigned int)index, s_static_images[index].name);
        return;
    }

    if (user_data->cam_elem == 0)
    {
        /* the pipeline always starts with the largest image, so the image can
         * only be changed once the static image element exists */
        MPP_LOG("Static image element is not available, start the pipeline first");
        return;
    }

    const static_image_desc_t *img = &s_static_images[index];
    mpp_element_params_t img_params;
    memset(&img_params, 0, sizeof(img_params));
    img_params.static_image.img_params.format = img->format;
    img_params.static_image.img_params.width = img->width;
    img_params.static_image.img_params.height = img->height;
    img_params.static_image.img_params.compressed_size =
        (img->format == MPP_PIXEL_JPEG) ? img->size : 0;
    img_params.static_image.img_buffer = (void *)img->data;

    int ret = mpp_element_update(user_data->mp, user_data->cam_elem, &img_params, true);
    if (ret)
    {
        MPP_LOG("Failed to change static image to %u (%s), ret %d",
               (unsigned int)index, img->name, ret);
        return;
    }

    s_crt_static_image = index;
    MPP_LOG("Static image changed to %u (%s)", (unsigned int)index, img->name);
}

void gesture_static_image_list(shell_handle_t shellHandle)
{
    for (uint32_t i = 0; i < STATIC_IMAGE_NUM; i++)
    {
        MPP_LOG("  %u: %s%s", (unsigned int)i, s_static_images[i].name,
               (i == s_crt_static_image) ? " (current)" : "");
    }
}
#endif /* USE_STATIC_IMAGE */

void gesture_recognition_task(void *params)
{
    static user_data_t user_data = {0};
    static stats_collection_t stats = {0};
    int ret;
    gesture_pipeline_state_t pipeline_state = GESTURE_PIPELINE_STATE_IDLE;
    bool logs_enabled = false;
    bool stripe_mode = (APP_STRIPE_MODE > 0) ? true : false;
    const TickType_t print_period = OUTPUT_PRINT_PERIOD_MS / portTICK_PERIOD_MS;
    const TickType_t idle_sleep   = pdMS_TO_TICKS(OUTPUT_PRINT_PERIOD_MS);
    TickType_t last_wake_tick;
    gesture_app_cmd_t cmd;
    /* Heap snapshot taken just before mpp_api_init; used for leak detection on deinit. */
    uint32_t pre_init_free_heap = 0;

    /* text info default configuration */
    static text_info_t txt_info;
    for (int i = 0; i < MAX_PROCESSED_HANDS; i++)
    {
        strcpy(txt_info.hand[i].gesture, "None");
        txt_info.hand[i].hand_confidence = 0.0f;
        txt_info.hand[i].confidence = 0.0f;
        txt_info.hand[i].hand_rotation = 0.0f;
    }
    txt_info.blaze_detector_inference_time = 0;
    txt_info.hand_landmark_inference_time = 0;
    txt_info.gesture_embbeder_inference_time = 0;
    txt_info.gesture_classifier_inference_time = 0;

    /* Queue handle passed via task parameter (created by caller) */
    QueueHandle_t cmd_queue = (QueueHandle_t) params;

    for (;;) {
        /* Non-blocking poll of the command queue */
        if (xQueueReceive(cmd_queue, &cmd, 0) == pdTRUE) {
            switch (cmd.type) {

            case GESTURE_APP_CMD_START:
                if (pipeline_state == GESTURE_PIPELINE_STATE_IDLE) {
                    /* Full init path: record heap, build pipeline, start everything. */
                    print_configuration_info();
                    logs_enabled = cmd.logs_enabled;
                    pre_init_free_heap = mpp_get_free_heap();
                    MPP_LOG("Free heap before init: %u bytes", pre_init_free_heap);
                    ret = gesture_recognition_pipeline_start(&user_data, &stats, &txt_info, stripe_mode);
                    if (ret != 0) {
                        MPP_LOG("Error building application pipeline : ret %d", ret);
                        break;
                    }
                    uint32_t after_init_free_heap = mpp_get_free_heap();
                    MPP_LOG("Free heap after init: %u bytes", after_init_free_heap);
                    MPP_LOG("Heap used by pipeline: %u bytes", pre_init_free_heap - after_init_free_heap);
                    pipeline_state = GESTURE_PIPELINE_STATE_RUNNING;
                    last_wake_tick = xTaskGetTickCount();
                } else if (pipeline_state == GESTURE_PIPELINE_STATE_STOPPED) {
                    /* Cheap restart: pipelines are still built, just call mpp_start. */
                    logs_enabled = cmd.logs_enabled;
                    ret = gesture_recognition_pipeline_restart(&user_data);
                    if (ret != 0) {
                        MPP_LOG("Error restarting pipeline : ret %d", ret);
                        break;
                    }
                    pipeline_state = GESTURE_PIPELINE_STATE_RUNNING;
                    last_wake_tick = xTaskGetTickCount();
                }
                /* If already RUNNING, ignore the command silently. */
                break;

            case GESTURE_APP_CMD_STOP:
                if (pipeline_state == GESTURE_PIPELINE_STATE_RUNNING) {
                    gesture_recognition_pipeline_stop(&user_data);
                    if (cmd.deinit) {
                        gesture_recognition_pipeline_deinit(&user_data, pre_init_free_heap, cmd.shellHandle);
                        pipeline_state = GESTURE_PIPELINE_STATE_IDLE;
                    } else {
                        pipeline_state = GESTURE_PIPELINE_STATE_STOPPED;
                    }
                }
                /* If already stopped or idle, ignore silently. */
                break;

#ifdef USE_STATIC_IMAGE
            case GESTURE_APP_CMD_IMAGE:
                gesture_static_image_change(&user_data, cmd.image_index, cmd.shellHandle);
                break;
#endif /* USE_STATIC_IMAGE */

            default:
                break;
            }
            /* Redraw the shell prompt. gesture_recognition_task runs outside the
             * shell task's call stack, so the shell never redraws the prompt
             * automatically after the logs above -- same pattern as
             * APP_CtrlCmds_OnPing. */
            SHELL_PrintPrompt(cmd.shellHandle);
        }

        if (pipeline_state == GESTURE_PIPELINE_STATE_RUNNING) {
            xTaskDelayUntil(&last_wake_tick, print_period);
            print_inference_stats(&user_data, &stats, &txt_info, logs_enabled);
        } else {
            /* Pipeline not running - sleep briefly before polling the queue again. */
            vTaskDelay(idle_sleep);
        }
    }
}
