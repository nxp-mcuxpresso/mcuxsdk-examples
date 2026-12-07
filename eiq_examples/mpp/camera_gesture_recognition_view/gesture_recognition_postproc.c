/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

/* FreeRTOS kernel includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* NXP includes. */
#include "hal_log.h"

/* MPP includes */
#include "mpp_api.h"
#include "mpp_config.h"
#include "mpp_api_types_internal.h"
#include "hal_vdec_dev.h"

/* Model info */
#include APP_TFLITE_BLAZE_DETECTOR_PTQ_INFO
#include APP_TFLITE_HAND_LANDMARK_INFO
#include APP_TFLITE_GESTURE_EMBEDDER_INFO
#include APP_TFLITE_GESTURE_CLASSIFIER_INFO

#include "blaze_detector_ptq_output_postproc.h"
#include "hand_landmark_quant_output_postproc.h"
#include "canned_gesture_classifier_output_postproc.h"

#include "draw_text.h"
#include "gesture_recognition_postproc.h"
#include "gesture_recognition_config.h"

/* Copy of the published results taken under lock by the print task */
typedef struct {
    hand_data hand[MAX_PROCESSED_HANDS];
    gesture_data gesture[MAX_PROCESSED_HANDS];
    float rotation[MAX_PROCESSED_HANDS];
    float matrix[MAX_PROCESSED_HANDS][3][3];
    uint32_t count;
    uint32_t blaze_ms, ldmk_ms, emb_ms, cls_ms;
} results_snapshot_t;

/*******************************************************************************
  * Variables
  ******************************************************************************/
/* left column of the detection zone really cropped by the common inference
 * convert, see BOXES_OFFSET_LEFT */
volatile int g_boxes_offset_left = DETECTION_ZONE_RECT_LEFT;

text_position_t text_position = {0};
text_context_t  text_ctx = {0};
AT_NONCACHEABLE_SECTION_ALIGN(uint8_t g_text_img[TEXT_WIDTH*TEXT_HEIGHT*TEXT_BPP] ,64);
#if (DEBUG_PREVIEW_RECOGNITION == 1)
AT_NONCACHEABLE_SECTION_ALIGN(uint8_t g_inf_img[INFPVW_WIDTH*INFPVW_HEIGHT*INFPVW_BPP], 64);
#endif

/*******************************************************************************
  * Code
  ******************************************************************************/
/*!
 * @brief Register a dynamic text field: draw its static label prefix and record
 *        the start x-position, initial stop x-position, and y-coordinate so
 *        draw_text_area can update only the value portion later.
 *
 * @param label      Static prefix string to draw immediately (e.g. "Confidence: ").
 * @param indent     Left x-position for the label.
 * @param y          Vertical centre of the row.
 * @param field      Output: populated with start_x, stop_x and y.
 */
static void init_text_field_color(const char *label, int indent, int y, text_field_t *field,
                                  uint16_t color)
{
    int x = draw_text_line_color(&text_ctx, label, indent, y, color);
    field->start_x = x;
    field->stop_x  = x;
    field->y       = y;
}

static void init_text_field(const char *label, int indent, int y, text_field_t *field)
{
    int x = draw_text_line(&text_ctx, label, indent, y);
    field->start_x = x;
    field->stop_x  = x;
    field->y       = y;
}

/*!
 * @brief Erase the previous dynamic value of a text field and draw the new one.
 *        Updates field->stop_x to the new right edge so the next call erases
 *        exactly the right number of pixels.
 *
 * @param field   Text field whose value area is to be refreshed.
 * @param value   New value string to draw.
 */
static void update_text_field(text_field_t *field, const char *value)
{
    int clear_width = field->stop_x - field->start_x;
    clear_text_line(&text_ctx, field->start_x, field->y, clear_width);
    field->stop_x = draw_text_line(&text_ctx, value, field->start_x, field->y);
}

/*!
 * @brief Draw the full static text layout into buf and record all dynamic field
 *        positions in text_position so draw_text_area can update values cheaply.
 */
void init_text_area(void* buf, uint32_t size, text_info_t* text)
{
    int space4items    = get_font_height() + get_font_height()/2;
    int y              = get_font_height()/2 + 2;
    int row_indentation = 2;

    /* Clear the buffer and bind the drawing context. */
    memset(buf, 0, size);
    init_text_buf(&text_ctx, buf, size, TEXT_WIDTH, TEXT_HEIGHT, TEXT_WIDTH);

    draw_text_line(&text_ctx, "THIS IS A DEMO", row_indentation, y);

    /* Init right hand text fields. The hand title is drawn in the color of
     * its landmarks and carries the hand score. */
    y += space4items;
    init_text_field_color("Right hand: ", row_indentation, y,
                          &text_position.right_hand.hand_confidence, TEXT_COLOR_RIGHT_HAND);

    y += get_font_height();
    init_text_field("   Rotation: ", row_indentation, y, &text_position.right_hand.hand_rotation);

    y += get_font_height();
    init_text_field("   Gesture: ", row_indentation, y, &text_position.right_hand.confidence);
    y += get_font_height();
    init_text_field("      ", row_indentation, y, &text_position.right_hand.gesture);

    /* Init left hand text fields */
    y += space4items;
    init_text_field_color("Left hand: ", row_indentation, y,
                          &text_position.left_hand.hand_confidence, TEXT_COLOR_LEFT_HAND);

    y += get_font_height();
    init_text_field("   Rotation: ", row_indentation, y, &text_position.left_hand.hand_rotation);

    y += get_font_height();
    init_text_field("   Gesture: ", row_indentation, y, &text_position.left_hand.confidence);
    y += get_font_height();
    init_text_field("      ", row_indentation, y, &text_position.left_hand.gesture);

    /* Init inference times section */
    y += space4items;
    draw_text_line(&text_ctx, "Inf times:", row_indentation, y);
    y += get_font_height();
    init_text_field("    detect:",  row_indentation, y, &text_position.blaze_detector);
    y += get_font_height();
    init_text_field("    ldmk:",    row_indentation, y, &text_position.hand_landmark);
    y += get_font_height();
    init_text_field("    embed:",   row_indentation, y, &text_position.gesture_embedder);
    y += get_font_height();
    init_text_field("    clasify:", row_indentation, y, &text_position.gesture_classifier);
}

/*!
 * @brief Refresh only the dynamic value portions of the text area.
 *        Uses the field positions recorded by init_text_area; no y mirroring needed.
 */
void draw_text_area(text_info_t* text, uint32_t n_hands)
{
    char tmp[GESTURE_CLASSIFIER_MAX_LABEL_LENGTH];

    /* Update right hand info*/
    snprintf(tmp, sizeof(tmp), "%2d%%", (int)(text->hand[text->right_hand_index].hand_confidence));
    update_text_field(&text_position.right_hand.hand_confidence, tmp);

    snprintf(tmp, sizeof(tmp), "%2d", (int)text->hand[text->right_hand_index].hand_rotation);
    update_text_field(&text_position.right_hand.hand_rotation, tmp);

    snprintf(tmp, sizeof(tmp), "%s", text->hand[text->right_hand_index].gesture);
    update_text_field(&text_position.right_hand.gesture, tmp);

    snprintf(tmp, sizeof(tmp), "%2d%%", (int)(text->hand[text->right_hand_index].confidence));
    update_text_field(&text_position.right_hand.confidence, tmp);

    /* Update left hand info */
    snprintf(tmp, sizeof(tmp), "%2d%%", (int)(text->hand[text->left_hand_index].hand_confidence));
    update_text_field(&text_position.left_hand.hand_confidence, tmp);

    snprintf(tmp, sizeof(tmp), "%2d", (int)text->hand[text->left_hand_index].hand_rotation);
    update_text_field(&text_position.left_hand.hand_rotation, tmp);

    snprintf(tmp, sizeof(tmp), "%s", text->hand[text->left_hand_index].gesture);
    update_text_field(&text_position.left_hand.gesture, tmp);

    snprintf(tmp, sizeof(tmp), "%2d%%", (int)(text->hand[text->left_hand_index].confidence));
    update_text_field(&text_position.left_hand.confidence, tmp);

    /* Update inference times */
    snprintf(tmp, sizeof(tmp), "%dms", text->blaze_detector_inference_time);
    update_text_field(&text_position.blaze_detector, tmp);

    snprintf(tmp, sizeof(tmp), "%dms", text->hand_landmark_inference_time);
    update_text_field(&text_position.hand_landmark, tmp);

    snprintf(tmp, sizeof(tmp), "%dms", text->gesture_embbeder_inference_time);
    update_text_field(&text_position.gesture_embedder, tmp);

    snprintf(tmp, sizeof(tmp), "%dms", text->gesture_classifier_inference_time);
    update_text_field(&text_position.gesture_classifier, tmp);
}

void swap_rows(float matrix[3][3 * 2], int row1, int row2) {
    int N = 3;
    for (int j = 0; j < N * 2; j++) {
        float temp = matrix[row1][j];
        matrix[row1][j] = matrix[row2][j];
        matrix[row2][j] = temp;
    }
}

int inverse_matrix(float (*matrix)[3], float (*inverse)[3]) {
    int N = 3;
    float augmented[3][3 * 2];
    float temp;

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            augmented[i][j] = matrix[i][j];
        }
        for (int j = N; j < N * 2; j++) {
            augmented[i][j] = (i == j - N) ? 1.0f : 0.0f;
        }
    }

    for (int i = 0; i < N; i++) {
        if (fabs(augmented[i][i]) < 1e-6) {
            int swapRow = -1;
            for (int k = i + 1; k < N; k++) {
                if (fabs(augmented[k][i]) > 1e-6) {
                    swapRow = k;
                    break;
                }
            }

            if (swapRow == -1) {
                return -1;
            }

            swap_rows(augmented, i, swapRow);
        }

        temp = augmented[i][i];
        for (int j = 0; j < N * 2; j++) {
            augmented[i][j] /= temp;
        }

        for (int k = 0; k < N; k++) {
            if (k != i && fabs(augmented[k][i]) > 1e-6) {
                temp = augmented[k][i];
                for (int j = 0; j < N * 2; j++) {
                    augmented[k][j] -= augmented[i][j] * temp;
                }
            }
        }
    }

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            inverse[i][j] = augmented[i][j + N];
        }
    }

    return 0;
}

/**
  * Convert landmark coordinates from detection space to view dimensions
  */
void convert_landmark_coordinates(const landmark_convert_params_t* params) {
    /* Set basic landmark properties */
    params->dst_landmark->clear = 0; /* don't clear landmark */
    params->dst_landmark->width = LANDMARK_POINT_SIZE; /* landmark point size */
    params->dst_landmark->stripe = false;

    /* Convert coordinates from detection space to view dimensions */
    params->dst_landmark->x = (params->src_landmark->x * DETECTION_ZONE_RECT_WIDTH / BLAZE_DETECTOR_WIDTH) + BOXES_OFFSET_LEFT;
    params->dst_landmark->y = (params->src_landmark->y * DETECTION_ZONE_RECT_HEIGHT / BLAZE_DETECTOR_HEIGHT) + BOXES_OFFSET_TOP;

    /* Encode hand and landmark index in tag */
    params->dst_landmark->tag = (params->hand_idx << 8) | params->landmark_idx;

    /* Set color based on input param */
    mpp_color_t temp_color = {.rgb = {.R = 0x00, .G = 0xff, .B = 0xff}};
    if ((params->landmark_idx == BLAZE_DETECTOR_WRIST_LANDMARK_IDX) ||
        (params->landmark_idx == BLAZE_DETECTOR_MIDDLE_FINGER_IDX))
        params->dst_landmark->color = temp_color;
    else
        params->dst_landmark->color = *params->color;
}

/**
 * Convert 3D landmark coordinates from detection space to view dimensions
 */
void convert_landmark_coordinates_3d(const landmark_3d_convert_params_t* params) {
    /* Set basic landmark properties */
    params->dst_landmark->clear = 0; /* don't clear landmark */
    params->dst_landmark->width = LANDMARK_POINT_SIZE; /* landmark point size */
    params->dst_landmark->stripe = false;

    /* Convert coordinates from detection space to view dimensions */
    params->dst_landmark->x = (int16_t)(params->src_landmark->x * params->detection_w / HAND_LANDMARK_WIDTH + params->offset_left);
    params->dst_landmark->y = (int16_t)(params->src_landmark->y * params->detection_h / HAND_LANDMARK_HEIGHT + params->offset_top);

    /* Encode hand and landmark index in tag */
    params->dst_landmark->tag = (params->hand_idx << 8) | params->landmark_idx;

    /* Set color based on input param */
    params->dst_landmark->color = *params->color;
}


/* Translate boxes into labeled rectangles using display characteristics */
void boxes_to_rects(box_data boxes[], uint32_t num_boxes, uint32_t max_boxes, mpp_labeled_rect_t *rects)
{
    uint32_t box_counter = 1;

    /* other rectangles show detected objects */
    for (uint32_t i = 0; i < num_boxes && box_counter < max_boxes; i++) {
        if (boxes[i].area == 0)
            continue;
        /* input tensor preview is scaled and moved to fit on screen, and so its bounding boxes */
        rects[box_counter].left = (int)((boxes[i].left * DETECTION_ZONE_RECT_WIDTH)/ BLAZE_DETECTOR_WIDTH) + BOXES_OFFSET_LEFT;
        rects[box_counter].right = (int)((boxes[i].right * DETECTION_ZONE_RECT_WIDTH)/ BLAZE_DETECTOR_WIDTH) + BOXES_OFFSET_LEFT;
        rects[box_counter].bottom = (int)((boxes[i].bottom * DETECTION_ZONE_RECT_HEIGHT)/BLAZE_DETECTOR_HEIGHT) + BOXES_OFFSET_TOP;
        rects[box_counter].top = (int)((boxes[i].top * DETECTION_ZONE_RECT_HEIGHT)/BLAZE_DETECTOR_HEIGHT) + BOXES_OFFSET_TOP;
        rects[box_counter].line_width = RECT_LINE_WIDTH;
        rects[box_counter].line_color.rgb.B = 0xff;
        uint8_t label_size = sizeof(rects[box_counter].label);
        snprintf((char *) rects[box_counter].label, label_size, "%s_%lu", BLAZE_DETECTION_LABEL, i);
        rects[box_counter].label[label_size-1] = '\0';  /* in case label has been truncated */

        box_counter++;
    }
}

/*******************************************************************************
 * Event Handler Functions
 *
 * Threading model:
 *  - blaze detector callbacks run in the blaze detector pipeline task,
 *  - convert / landmark / embedder / classifier callbacks run in the landmark
 *    pipeline task (one pass per hand, executed in order),
 *  - print_inference_stats runs in the application task.
 * Data shared between tasks (published results, labels, pending detection)
 * is protected by user_data->lock. The per-cycle work data is only touched by
 * the landmark pipeline task. MPP start/stop/update of the landmark pipeline
 * is always done outside the lock.
 ******************************************************************************/
static inline void results_lock(user_data_t *app_priv)
{
    if (app_priv->lock != NULL)
        (void)xSemaphoreTake((SemaphoreHandle_t)app_priv->lock, portMAX_DELAY);
}

static inline void results_unlock(user_data_t *app_priv)
{
    if (app_priv->lock != NULL)
        (void)xSemaphoreGive((SemaphoreHandle_t)app_priv->lock);
}

int gesture_results_lock_create(user_data_t *user_data)
{
    if (user_data->lock == NULL)
        user_data->lock = (void *)xSemaphoreCreateMutex();
    return (user_data->lock != NULL) ? 0 : -1;
}

void gesture_results_lock_destroy(user_data_t *user_data)
{
    if (user_data->lock != NULL) {
        vSemaphoreDelete((SemaphoreHandle_t)user_data->lock);
        user_data->lock = NULL;
    }
}

static float clampf(float v, float lo, float hi)
{
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

/**
 * Rotation (degrees) applied to the hand crop before the landmark model.
 *
 * The full blaze angle is used (wrist->middle-finger direction, 0 = fingers
 * up, +/-180 = fingers down), so the landmark model always sees an upright
 * hand. The gesture is not lost: fill_embedder_input() rotates the landmarks
 * back to the image orientation, so a thumb-down stays a thumb-down.
 * Exact multiples of 90 degrees are moved by a tiny amount, because the GPU
 * handles them as fixed rotations (no cover mode, rotation reported as 0).
 * Returns 0 when APP_HAND_ROTATION is disabled.
 */
static float hand_crop_rotation(float blaze_rotation)
{
#if APP_HAND_ROTATION
    float r = blaze_rotation;

    if ((r == 90.0f) || (r == -90.0f) || (r == 180.0f) || (r == -180.0f))
        r -= 0.01f;

    return r;
#else
    (void)blaze_rotation;
    return 0.0f;
#endif
}

/**
 * Update landmark input converter parameters based on detected hands
 */
static void update_landmark_converter_params(user_data_t *app_priv, const uint32_t *hand_idxs, uint32_t count)
{
    /* Use box 1 as the first box is reserved for the detection zone rectangle */
    uint32_t box_start = 1;
    for (uint32_t i = 0; i < count; i++) {
        mpp_area_t *crop = &app_priv->landmark_input_convert_params[i].convert.crop;
        int left = app_priv->rectangles[box_start + i].left - BOXES_OFFSET_LEFT;
        int right = app_priv->rectangles[box_start + i].right - BOXES_OFFSET_LEFT;
        int top = app_priv->rectangles[box_start + i].top - BOXES_OFFSET_TOP;
        int bottom = app_priv->rectangles[box_start + i].bottom - BOXES_OFFSET_TOP;

        uint32_t hand_idx = hand_idxs[i];
        float crop_rotation = hand_crop_rotation(app_priv->boxes[hand_idx].rotation);

        float cx = 0.5f * (float)(left + right);
        float cy = 0.5f * (float)(top + bottom);
        float side = (float)MAX(right - left, bottom - top);

        if (crop_rotation != 0.0f) {
            /* MediaPipe-style rotated crop: the hand square (centre cx, cy and
             * side) rotated by the angle is mapped to the full landmark input.
             * The crop is the bounding box of that rotated square, clipped to
             * the detection zone; the square itself is not shrunk or moved,
             * the parts outside the zone are black padding (GPU cover mode). */
            float a = crop_rotation * 3.14159265f / 180.0f;
            float half = 0.5f * side * (fabsf(cosf(a)) + fabsf(sinf(a)));
            left = MAX((int)floorf(cx - half), 0);
            top = MAX((int)floorf(cy - half), 0);
            right = MIN((int)ceilf(cx + half), CROP_SIZE_LEFT - 1);
            bottom = MIN((int)ceilf(cy + half), CROP_SIZE_TOP - 1);
        }
        crop->left = left;
        crop->right = right;
        crop->top = top;
        crop->bottom = bottom;

        if (crop_rotation != 0.0f) {
            app_priv->landmark_input_convert_params[i].convert.angle = ROTATE_CUSTOM;
            app_priv->landmark_input_convert_params[i].convert.custom_angle = -crop_rotation;
            app_priv->landmark_input_convert_params[i].convert.custom_cover.enable = true;
            app_priv->landmark_input_convert_params[i].convert.custom_cover.cx = cx - (float)left;
            app_priv->landmark_input_convert_params[i].convert.custom_cover.cy = cy - (float)top;
            app_priv->landmark_input_convert_params[i].convert.custom_cover.side = side;
        } else {
            app_priv->landmark_input_convert_params[i].convert.custom_cover.enable = false;
            app_priv->landmark_input_convert_params[i].convert.angle = ROTATE_0;
            app_priv->landmark_input_convert_params[i].convert.custom_angle = 0.0f;
        }
        app_priv->landmark_input_convert_params[i].convert.ops |= MPP_CONVERT_ROTATE;
    }
}

/**
 * Convert the 3D landmarks of published hand 'p' to display landmarks
 * starting at index 'start'. Points are clamped to the camera frame instead
 * of rejecting the whole hand. Returns the number of landmarks written.
 */
static uint32_t hand_landmarks_to_display(user_data_t *app_priv, uint32_t p, uint32_t start)
{
    static const mpp_color_t landmark_color[MAX_PROCESSED_HANDS] = {
        {.rgb = {.R = 0x00, .G = 0xff, .B = 0x00}}, /* left: green */
        {.rgb = {.R = 0x00, .G = 0x00, .B = 0xff}}  /* right: blue */
    };
    const uint32_t max_ldmk = MAX_LABEL_RECTS * MAX_LANDMARKS;
    const convert_params_t *crop = &app_priv->last_hand_ldk_crop_params[p];
    const hand_data *hand = &app_priv->hand_data[p];
    uint32_t color_idx = hand->left_hand ? 0 : 1;
    bool rotated = (crop->custom_rotation != 0.0f);
    float inv[3][3];
    uint32_t n = 0;

    if (rotated) {
        float m[3][3];
        memcpy(m, crop->vglite_m, sizeof(m));
        if (inverse_matrix(m, inv) != 0)
            return 0;
    }

    float inp_w = (float)crop->right - (float)crop->left;
    float inp_h = (float)crop->bottom - (float)crop->top;
    const float w = (float)LANDMARK_POINT_SIZE;

    for (uint32_t lm = 0; lm < MODEL_NUM_3D_LANDMARKS && (start + n) < max_ldmk; lm++) {
        float lx = hand->landmarks[lm].x;
        float ly = hand->landmarks[lm].y;
        float x, y;
        if (!rotated) {
            x = lx * inp_w / HAND_LANDMARK_WIDTH;
            y = ly * inp_h / HAND_LANDMARK_HEIGHT;
        } else {
            x = inv[0][0] * lx + inv[0][1] * ly + inv[0][2];
            y = inv[1][0] * lx + inv[1][1] * ly + inv[1][2];
        }
        x += (float)crop->left + BOXES_OFFSET_LEFT;
        y += (float)crop->top + BOXES_OFFSET_TOP;
        x = clampf(x, w, (float)APP_CAMERA_WIDTH - 1.0f - w);
        y = clampf(y, w, (float)APP_CAMERA_HEIGHT - 1.0f - w);

        mpp_landmark_t *dst = &app_priv->landmarks[start + n];
        dst->x = (int16_t)x;
        dst->y = (int16_t)y;
        dst->color = landmark_color[color_idx];
        dst->clear = 0;
        dst->width = LANDMARK_POINT_SIZE;
        dst->stripe = false;
        dst->tag = (p << 8) | lm;
        n++;
    }
    return n;
}

/**
 * Build rectangles and landmarks of the labeled rectangle element from the
 * detector boxes and the published hand results. Must be called with lock.
 */
static void build_labels(user_data_t *app_priv)
{
    uint32_t n = 0;

#if DISPLAY_BLAZE_PALM_RECTS_LDMKS
    app_priv->label_rect_params.labels.detected_rect = app_priv->detected_count + 1;
#else
    app_priv->label_rect_params.labels.detected_rect = 1;
#endif
    app_priv->label_rect_params.labels.max_rect = MAX_LABEL_RECTS;
    app_priv->label_rect_params.labels.rectangles = app_priv->rectangles;

    memset(&app_priv->landmarks[0], 0, sizeof(app_priv->landmarks));

#if DISPLAY_BLAZE_PALM_RECTS_LDMKS
    {
        mpp_color_t palm_color = {.rgb = {.R = 0xff, .G = 0x00, .B = 0x00}};
        uint32_t found = 0;
        for (uint32_t b = 0; b < NUM_BOXES_MAX && found < app_priv->detected_count; b++) {
            if (app_priv->boxes[b].score <= 0)
                continue;
            for (uint32_t lm = 0; lm < MODEL_NUM_LANDMARKS && n < (MAX_LABEL_RECTS * MAX_LANDMARKS); lm++) {
                landmark_convert_params_t cp = {
                    .src_landmark = &app_priv->boxes[b].landmarks[lm],
                    .dst_landmark = &app_priv->landmarks[n],
                    .hand_idx = b,
                    .landmark_idx = lm,
                    .color = &palm_color
                };
                convert_landmark_coordinates(&cp);
                n++;
            }
            found++;
        }
    }
#endif

    for (uint32_t p = 0; p < app_priv->result_count && p < MAX_PROCESSED_HANDS; p++) {
        if (app_priv->hand_data[p].has_hand)
            n += hand_landmarks_to_display(app_priv, p, n);
    }

    if (n == 0) {
        /* one landmark with clear flag erases the previous landmarks */
        n = 1;
        app_priv->landmarks[0].clear = 1;
    }
    app_priv->label_rect_params.labels.max_landmk = MAX_LABEL_RECTS * MAX_LANDMARKS;
    app_priv->label_rect_params.labels.detected_landmk = n;
    app_priv->label_rect_params.labels.landmarks = app_priv->landmarks;

    if ((app_priv->mp != NULL) && (app_priv->label_rect_elem != 0)) {
        if (mpp_element_update(app_priv->mp, app_priv->label_rect_elem, &app_priv->label_rect_params, true) != MPP_SUCCESS)
            MPP_LOGE("Error: Failed to update labeled rectangle element");
    }
}

/**
 * Apply crops to the landmark pipeline. Called only when no landmark cycle is
 * running (pipeline stopped, or right after the last pass of a cycle).
 */
static void apply_landmark_crops(user_data_t *app_priv, mpp_element_params_t *params, uint32_t count)
{
    if (mpp_multipass_element_update(app_priv->landmark_mp,
                                     app_priv->landmark_input_convert_elem,
                                     params, count, true) != MPP_SUCCESS)
        MPP_LOGE("Error: Failed to update landmark input convert element");
    mpp_set_n_passes(app_priv->landmark_mp, count);
    app_priv->applied_count = count;
}

/**
 * Start/stop the detector pipeline after a landmark cycle
 */
static void manage_pipelines_after_landmark(user_data_t *app_priv, bool all_hands_found)
{
#if (!CONTINUOUSLY_RUN_HAND_DETECTOR)
    bool switch_pipeline = !all_hands_found;
#else
    const bool switch_pipeline = true;
    (void)all_hands_found;
#endif

    if (!switch_pipeline) {
        if (mpp_is_running(app_priv->blaze_detector_mp) && mpp_stop(app_priv->blaze_detector_mp) != MPP_SUCCESS)
            MPP_LOGE("Error: Failed to stop blaze palm detector pipeline");
    } else {
        if (!mpp_is_running(app_priv->blaze_detector_mp) && mpp_start(app_priv->blaze_detector_mp, 0, false) != MPP_SUCCESS)
            MPP_LOGE("Error: Failed to start blaze palm detector pipeline");
    }
}

/**
 * Handle blaze detector inference output (blaze detector task).
 * The new crops are not applied while a landmark cycle is running: they are
 * stored as pending and applied at the end of the cycle.
 */
static void handle_blaze_detector_output(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    static mpp_element_params_t apply_params[MAX_PROCESSED_HANDS];
    uint32_t hand_idxs[MAX_PROCESSED_HANDS] = {0};
    uint32_t count = 0;
    bool apply_now = false;
    bool stop_ldmk = false;
    bool ldmk_running = mpp_is_running(app_priv->landmark_mp);

    results_lock(app_priv);

    if (BlazeDetectorPtq_ProcessOutput(inf_output, app_priv->boxes, NUM_BOXES_MAX, false) != kStatus_Success)
        MPP_LOGE("mpp_event_listener: process output error!");
    app_priv->blaze_detect_inference_time_ms = inf_output->inference_time_ms;

    for (uint32_t i = 0; i < NUM_BOXES_MAX && count < MAX_PROCESSED_HANDS; i++) {
        if (app_priv->boxes[i].score > 0)
            hand_idxs[count++] = i;
    }
    app_priv->detected_count = count;

    boxes_to_rects(app_priv->boxes, NUM_BOXES_MAX, MAX_LABEL_RECTS, app_priv->rectangles);

    if (count) {
        update_landmark_converter_params(app_priv, hand_idxs, count);
        if (!ldmk_running) {
            memcpy(apply_params, app_priv->landmark_input_convert_params, sizeof(apply_params));
            app_priv->pending_valid = false;
            apply_now = true;
        } else {
            memcpy(app_priv->pending_convert_params, app_priv->landmark_input_convert_params,
                   sizeof(app_priv->pending_convert_params));
            app_priv->pending_count = count;
            app_priv->pending_valid = true;
        }
    } else {
        /* no hand: drop everything and publish an empty result */
        app_priv->pending_valid = false;
        app_priv->cycle_active = false;
        app_priv->result_count = 0;
        for (uint32_t i = 0; i < MAX_PROCESSED_HANDS; i++)
            app_priv->hand_data[i].has_hand = false;
        app_priv->inference_frame_num++;
        stop_ldmk = ldmk_running;
    }

    build_labels(app_priv);
    results_unlock(app_priv);

    if (apply_now) {
        apply_landmark_crops(app_priv, apply_params, count);
        if (mpp_start(app_priv->landmark_mp, 0, false) != MPP_SUCCESS)
            MPP_LOGE("Error:  Failed to start landmark detection pipeline branch");
    }
    if (stop_ldmk && mpp_stop(app_priv->landmark_mp) != MPP_SUCCESS)
        MPP_LOGE("Error: Failed to stop landmark detection pipeline branch");
}

/**
 * Convert parameters ready (landmark task): pass 0 starts a new cycle.
 */
static void handle_convert_params_ready(user_data_t *app_priv, const mpp_convert_cb_param_t *convert_params)
{
    uint32_t p = convert_params->pass_idx;

    if (convert_params->id == INF_COMMON_CONVERT_ELEM_ID) {
        /* The GPU may start the detection zone crop right of the requested
         * column (source address alignment). Use the column really cropped
         * as offset for boxes and landmarks, and move the drawn detection
         * zone with it. Only done when it changes. */
        int left = (int)convert_params->left;
        if (left != g_boxes_offset_left) {
            results_lock(app_priv);
            g_boxes_offset_left = left;
            app_priv->rectangles[0].left = left;
            app_priv->rectangles[0].right = left + DETECTION_ZONE_RECT_WIDTH;
            results_unlock(app_priv);
            MPP_LOGI("Detection zone left column: requested %d, cropped %d",
                    (int)DETECTION_ZONE_RECT_LEFT, left);
        }
        return;
    }

    if (convert_params->id != HAND_LANDMARK_CONVERT_ELEM_ID)
        return;

    if (p == 0) {
        app_priv->cycle_active = (app_priv->applied_count > 0);
        app_priv->cycle_count = MIN(app_priv->applied_count, MAX_PROCESSED_HANDS);
        memset(app_priv->work_valid, 0, sizeof(app_priv->work_valid));
    }
    if (!app_priv->cycle_active || p >= app_priv->cycle_count)
        return;

#if DEBUG_FRAME_ID
    _elem_t *elem = (_elem_t *) app_priv->landmark_input_convert_elem;
    app_priv->hand_ldmk_frame_id = elem->io.in_buf[0]->frame_id;
    MPP_LOG("Converted frame id %d with params %d %d %d %d", app_priv->hand_ldmk_frame_id,
            convert_params->left, convert_params->top, convert_params->right, convert_params->bottom);
#endif
    app_priv->last_hand_ldk_crop_params[p].left = convert_params->left;
    app_priv->last_hand_ldk_crop_params[p].top = convert_params->top;
    app_priv->last_hand_ldk_crop_params[p].right = convert_params->right;
    app_priv->last_hand_ldk_crop_params[p].bottom = convert_params->bottom;
    app_priv->last_hand_ldk_crop_params[p].custom_rotation = convert_params->rotation;
    memcpy((void *)&app_priv->last_hand_ldk_crop_params[p].vglite_m[0],
           (void *)convert_params->vg_lite_m,
           sizeof(app_priv->last_hand_ldk_crop_params[p].vglite_m));
}

/**
 * Fill the gesture embedder input with the 21 landmarks of pass 'p' in the
 * orientation of the camera image.
 *
 * The landmark model works on the rotated hand crop, so its landmarks are in
 * the rotated frame. The classifier must see the hand as it is in the image
 * (a thumb-down turned upright looks like a thumb-up), so the landmarks are
 * rotated back around the model input centre, in model units. The GPU
 * rotates the crop by custom_angle with [[c,-s],[s,c]]; the inverse is the
 * transpose. The scale stays the one of the landmark model, which with the
 * cover crop is the hand square scale. z is not changed by an in-plane
 * rotation.
 * With APP_HAND_ROTATION_COMPENSATE 0 the landmarks are copied unchanged.
 */
static bool fill_embedder_input(user_data_t *app_priv, uint32_t p, float *gest_emb_inp)
{
    const convert_params_t *crop = &app_priv->last_hand_ldk_crop_params[p];
    const hand_data *hand = &app_priv->work_hand[p];
#if APP_HAND_ROTATION_COMPENSATE
    float a = crop->custom_rotation * 3.14159265f / 180.0f;
    if (!isfinite(a))
        return false;
    float c = cosf(a);
    float s = sinf(a);
    const float hx = 0.5f * (float)HAND_LANDMARK_WIDTH;
    const float hy = 0.5f * (float)HAND_LANDMARK_HEIGHT;

    for (int i = 0; i < MODEL_NUM_3D_LANDMARKS; i++) {
        float dx = hand->landmarks[i].x - hx;
        float dy = hand->landmarks[i].y - hy;
        gest_emb_inp[i * 3]     = c * dx + s * dy + hx;
        gest_emb_inp[i * 3 + 1] = -s * dx + c * dy + hy;
        gest_emb_inp[i * 3 + 2] = hand->landmarks[i].z;
    }
#else
    (void)crop;
    for (int i = 0; i < MODEL_NUM_3D_LANDMARKS; i++) {
        gest_emb_inp[i * 3]     = hand->landmarks[i].x;
        gest_emb_inp[i * 3 + 1] = hand->landmarks[i].y;
        gest_emb_inp[i * 3 + 2] = hand->landmarks[i].z;
    }
#endif
    return true;
}

/**
 * Hand landmark output (landmark task): store per-pass result and prepare
 * the gesture embedder input.
 */
static void handle_hand_landmark_output(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    uint32_t p = inf_output->pass_idx;

    if (!app_priv->cycle_active || p >= app_priv->cycle_count)
        return;

    status_t ret = HandLandmark_ProcessOutput(inf_output, &app_priv->work_hand[p]);
    if (ret != kStatus_Success)
        MPP_LOGE("mpp_event_listener: process output error for hand landmark model!");
    app_priv->work_valid[p] = (ret == kStatus_Success) && app_priv->work_hand[p].has_hand;
    app_priv->hand_ldmk_inference_time_ms = inf_output->inference_time_ms;

    float *gest_emb_inp = (float *) mpp_get_input_buff_address(app_priv->gesture_emb_elem, 0);
    if (gest_emb_inp == NULL) {
        MPP_LOGE("mpp_event_listener: Failed to get gesture embedder input buffer");
        app_priv->work_valid[p] = false;
        return;
    }
    if (!fill_embedder_input(app_priv, p, gest_emb_inp)) {
        MPP_LOGE("mpp_event_listener: cannot map landmarks back to image orientation");
        app_priv->work_valid[p] = false;
    }
}

/**
 * Gesture embedder output (landmark task): feed the classifier.
 */
static void handle_gesture_embedder_output(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    uint32_t p = inf_output->pass_idx;
    if (!app_priv->cycle_active || p >= app_priv->cycle_count)
        return;

    app_priv->gesture_emb_inference_time_ms = inf_output->inference_time_ms;

    float *gest_emb_output = (float *) inf_output->out_tensors[0]->data;
    float *gest_cls_inp = (float *) mpp_get_input_buff_address(app_priv->gesture_cls_elem, 0);
    if (gest_cls_inp == NULL) {
        MPP_LOGE("mpp_event_listener: Failed to get gesture classifier input buffer");
        return;
    }
    memcpy(gest_cls_inp, gest_emb_output, GESTURE_EMBEDDER_OUTPUT_SIZE * sizeof(float));
}

/**
 * End of cycle (landmark task): publish all hands at once, refresh labels and
 * apply the pending detection, if any.
 */
static void finish_landmark_cycle(user_data_t *app_priv)
{
    static mpp_element_params_t apply_params[MAX_PROCESSED_HANDS];
    bool apply = false;
    bool all_found = true;
    uint32_t apply_count = 0;
    uint32_t n = app_priv->cycle_count;

    results_lock(app_priv);
    for (uint32_t p = 0; p < MAX_PROCESSED_HANDS; p++) {
        if (p < n) {
            app_priv->hand_data[p] = app_priv->work_hand[p];
            app_priv->hand_data[p].has_hand = app_priv->work_valid[p];
            if (app_priv->work_valid[p])
                app_priv->gesture_data[p] = app_priv->work_gesture[p];
            else
                memset(&app_priv->gesture_data[p], 0, sizeof(app_priv->gesture_data[p]));
            app_priv->has_hand_rotation[p] = app_priv->last_hand_ldk_crop_params[p].custom_rotation;
            memcpy(app_priv->has_hand_matrix[p], app_priv->last_hand_ldk_crop_params[p].vglite_m,
                   sizeof(app_priv->has_hand_matrix[p]));
            if (!app_priv->work_valid[p])
                all_found = false;
        } else {
            app_priv->hand_data[p].has_hand = false;
        }
    }
    app_priv->result_count = n;
    app_priv->inference_frame_num++;
    app_priv->cycle_active = false;

    if (app_priv->pending_valid) {
        memcpy(apply_params, app_priv->pending_convert_params, sizeof(apply_params));
        apply_count = app_priv->pending_count;
        app_priv->pending_valid = false;
        apply = true;
    }

    build_labels(app_priv);
    results_unlock(app_priv);

    if (apply)
        apply_landmark_crops(app_priv, apply_params, apply_count);

    manage_pipelines_after_landmark(app_priv, all_found);
}

/**
 * Gesture classifier output (landmark task)
 */
static void handle_gesture_classifier_output(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    uint32_t p = inf_output->pass_idx;

    if (!app_priv->cycle_active || p >= app_priv->cycle_count)
        return;

    app_priv->gesture_cls_inference_time_ms = inf_output->inference_time_ms;

    if (app_priv->work_valid[p]) {
        if (GestureClassifier_ProcessOutput(inf_output, &app_priv->work_gesture[p]) != kStatus_Success)
            MPP_LOGE("mpp_event_listener: process output error for gesture classifier model!");
    }

    if (p == app_priv->cycle_count - 1)
        finish_landmark_cycle(app_priv);
}

/**
 * Handle inference output ready event
 */
static void handle_inference_output_ready(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    switch (inf_output->model_id) {
    case BLAZE_DETECTOR_MODEL_ID:
        handle_blaze_detector_output(app_priv, inf_output);
        break;
    case HANDLANDMARK_MODEL_ID:
        handle_hand_landmark_output(app_priv, inf_output);
        break;
    case GESTURE_EMBEDDER_MODEL_ID:
        handle_gesture_embedder_output(app_priv, inf_output);
        break;
    case GESTURE_CLASSIFIER_MODEL_ID:
        handle_gesture_classifier_output(app_priv, inf_output);
        break;
    default:
        MPP_LOG("mpp_event_listener: unknown model_id %d", inf_output->model_id);
        break;
    }
}

int mpp_event_listener(mpp_t mpp, mpp_evt_t evt, void *evt_data, void *user_data)
{
    user_data_t *app_priv = (user_data_t *)user_data;

    switch(evt) {
    case MPP_EVENT_CONVERT_PARAMS_READY:
        handle_convert_params_ready(app_priv, (mpp_convert_cb_param_t *) evt_data);
        break;

    case MPP_EVENT_INFERENCE_OUTPUT_READY:
        handle_inference_output_ready(app_priv, (const mpp_inference_cb_param_t *) evt_data);
        break;

#if (DEBUG_PREVIEW_RECOGNITION == 1)
    case MPP_EVENT_INFERENCE_INPUT_READY:
    {
        const mpp_inference_inp_cb_params *inf_input = (const mpp_inference_inp_cb_params *) evt_data;
        if (inf_input->model_id == HANDLANDMARK_MODEL_ID)
        {
            int imgsize = INFPVW_WIDTH * INFPVW_HEIGHT * INFPVW_BPP;
            if (inf_input->pass_idx == DEBUG_PREVIEW_HAND_IDX)
            {
                if (app_priv->inference_view)
                {
                    memcpy(app_priv->inference_view, (const uint8_t *)(inf_input->in_tensors[0]->data), imgsize);
                }
                app_priv->p_params_compose->compose.image_list[COMPOSE_INFPVW_INDEX].width  = INFPVW_WIDTH;
                app_priv->p_params_compose->compose.image_list[COMPOSE_INFPVW_INDEX].height = INFPVW_HEIGHT;
                app_priv->p_params_compose->compose.image_list[COMPOSE_INFPVW_INDEX].format = MPP_PIXEL_RGB;
                app_priv->p_params_compose->compose.image_list[COMPOSE_INFPVW_INDEX].buffer = app_priv->inference_view;
                mpp_element_update(app_priv->mp, app_priv->compose_elem, app_priv->p_params_compose, true);
            }
        }
        else if (inf_input->model_id == BLAZE_DETECTOR_MODEL_ID)
        {
            memset(app_priv->inference_view, 0, INFPVW_WIDTH * INFPVW_HEIGHT * INFPVW_BPP);
        }
        break;
    }
#endif /* DEBUG_PREVIEW_RECOGNITION */

    case MPP_EVENT_INVALID:
    default:
        break;
    }

    return 0;
}

static void print_inference_results(const results_snapshot_t *s, text_info_t *text_info, bool logs_enabled)
{
#if defined(USE_USB_CAMERA) && PRINT_JPEG_VALIDATION_STATS
    static const uint32_t jpeg_stats_print_freq = 10000 / portTICK_PERIOD_MS;
    static TickType_t jpeg_stats_last_print_time = 0;
    TickType_t tick = 0;
#endif

    if (logs_enabled) {
        MPP_LOG("=======================================================");
        MPP_LOG("inference time blaze palm model: %u ms", s->blaze_ms);
        MPP_LOG("inference time hand landmark model: %u ms", s->ldmk_ms);
        MPP_LOG("inference time gesture embedder model: %u ms", s->emb_ms);
        MPP_LOG("inference time gesture classifier model: %u ms", s->cls_ms);
    }

    text_info->blaze_detector_inference_time = s->blaze_ms;
    text_info->hand_landmark_inference_time = s->ldmk_ms;
    text_info->gesture_embbeder_inference_time = s->emb_ms;
    text_info->gesture_classifier_inference_time = s->cls_ms;

    uint32_t n_left_hands = 0, n_right_hands = 0;
    uint32_t left_hand_idx = UINT32_MAX, right_hand_idx = UINT32_MAX;

    for (uint32_t i = 0; i < MAX_PROCESSED_HANDS; i++)
    {
        if (s->hand[i].has_hand)
        {
            if (logs_enabled) {
                MPP_LOG("=============Hand  %u=============", i);
                MPP_LOG("Detected hand score: %d%%, rotation %f", (uint32_t)(s->hand[i].score * 100.0f), s->rotation[i]);
                MPP_LOG("%s hand", s->hand[i].left_hand ? "Left" : "Right");
                MPP_LOG("Detected gesture: %s (%d%%)", s->gesture[i].gesture,
                    (uint32_t)(s->gesture[i].score * 100.0f));
            }
            strcpy(text_info->hand[i].gesture, s->gesture[i].gesture);
            text_info->hand[i].left_hand = s->hand[i].left_hand;
            if (s->hand[i].left_hand) {
                n_left_hands++;
                if (left_hand_idx == UINT32_MAX)
                    left_hand_idx = i;
            } else {
                n_right_hands++;
                if (right_hand_idx == UINT32_MAX)
                    right_hand_idx = i;
            }
            text_info->hand[i].confidence = s->gesture[i].score * 100.0f;
            text_info->hand[i].hand_confidence = s->hand[i].score * 100.0f;
            text_info->hand[i].hand_rotation = s->rotation[i];
#if DEBUG_VGLITE_MATRIX
            if (logs_enabled) {
                MPP_LOG("vglite_m = {");
                for (uint32_t j = 0; j < 3; j++) {
                    MPP_LOG("   \t%.2f\t%.2f\t%.2f", s->matrix[i][j][0], s->matrix[i][j][1], s->matrix[i][j][2]);
                }
                MPP_LOG("}");
                MPP_LOG("rotation_angle = %f", s->rotation[i]);
            }
#endif
        }
        else
        {
            strcpy(text_info->hand[i].gesture, "NA");
            text_info->hand[i].confidence = 0.0f;
            text_info->hand[i].hand_confidence = 0.0f;
            text_info->hand[i].hand_rotation = 0.0f;
        }
    }
    if (n_left_hands > 1)
        MPP_LOG("Warning: %u left hands detected", n_left_hands);
    else if (n_left_hands == 0)
        left_hand_idx = n_right_hands ? (right_hand_idx ^ 1) : 1;
    if (n_right_hands > 1)
        MPP_LOG("Warning: %u right hands detected", n_right_hands);
    else if (n_right_hands == 0)
        right_hand_idx = n_left_hands ? (left_hand_idx ^ 1) : 0;
    if (left_hand_idx == right_hand_idx)
        MPP_LOG("Warning: left and right hand indices are the same");
    if (left_hand_idx >= MAX_PROCESSED_HANDS || right_hand_idx >= MAX_PROCESSED_HANDS)
    {
        MPP_LOGE("Warning: invalid hand indices - left: %u, right: %u", left_hand_idx, right_hand_idx);
        right_hand_idx = 0;
        left_hand_idx = 1;
    }
    text_info->left_hand_index = left_hand_idx;
    text_info->right_hand_index = right_hand_idx;
    draw_text_area(text_info, s->count);
#if defined(USE_USB_CAMERA) && PRINT_JPEG_VALIDATION_STATS
    if (logs_enabled) {
        tick = xTaskGetTickCount();
        if (tick > jpeg_stats_last_print_time + jpeg_stats_print_freq)
        {
            jpeg_stats_last_print_time = tick;
            HAL_JPEG_PrintValidationStats();
        }
    }
#endif
    if (logs_enabled)
        MPP_LOG("=======================================================");
}

#if PRINT_API_STATS
static void print_api_stats(mpp_stats_t *api_stats)
{
    mpp_stats_disable(MPP_STATS_GRP_API);
    MPP_LOG("=== API Stats ===");
    MPP_LOG("RC cycle: %d ms", api_stats->api.rc_cycle);
    MPP_LOG("RC cycle max: %d ms", api_stats->api.rc_cycle_max);
    MPP_LOG("PR slot: %d ms", api_stats->api.pr_slot);
    MPP_LOG("PR rounds: %d", api_stats->api.pr_rounds);
    MPP_LOG("App slot: %d ms", api_stats->api.app_slot);
    MPP_LOG("CPU load: %d %%", api_stats->api.cpu_load);
    mpp_stats_enable(MPP_STATS_GRP_API);
}
#endif

#if PRINT_MPP_STATS
static void print_mpp_stats(stats_collection_t *stats)
{
    mpp_stats_disable(MPP_STATS_GRP_MPP);
    MPP_LOG("=== MPP Stats ===");
    MPP_LOG("Main pipeline fps: %d", stats->mpp_stats->mpp.fps);
    MPP_LOG("Main pipeline exec_time: %d ms", stats->mpp_stats->mpp.mpp_exec_time);
    MPP_LOG("Split pipeline (inference convert) fps: %d", stats->mpp_split_stats->mpp.fps);
    MPP_LOG("Split pipeline (inference convert) exec_time: %d ms", stats->mpp_split_stats->mpp.mpp_exec_time);
    MPP_LOG("Preempt pipeline (palm detector) fps: %d", stats->mpp_split_stats_pr->mpp.fps);
    MPP_LOG("Preempt pipeline (palm detector) exec_time: %d ms", stats->mpp_split_stats_pr->mpp.mpp_exec_time);
    MPP_LOG("Background pipeline (landmark, gesture) fps: %d", stats->mpp_stats_blaze->mpp.fps);
    MPP_LOG("Background pipeline (landmark, gesture) exec_time: %d ms", stats->mpp_stats_blaze->mpp.mpp_exec_time);
    mpp_stats_enable(MPP_STATS_GRP_MPP);
}
#endif

#if PRINT_ELEM_STATS
static void print_element_stats(stats_collection_t *stats)
{
    mpp_stats_disable(MPP_STATS_GRP_ELEMENT);
    MPP_LOG("=== Element Stats ===");
    MPP_LOG("Decoder exec_time: %d ms", stats->decoder_stats->elem.elem_exec_time);
    MPP_LOG("Convert Blaze exec_time: %d ms", stats->convert_blaze_stats->elem.elem_exec_time);
    MPP_LOG("BlazeDetector exec_time: %d ms", stats->blaze_detector_stats->elem.elem_exec_time);
    MPP_LOG("Convert Hand Landmark exec_time: %d ms", stats->convert_hand_ldmk_stats->elem.elem_exec_time);
    MPP_LOG("Hand Landmark exec_time: %d ms", stats->hand_landmark_stats->elem.elem_exec_time);
    MPP_LOG("Gesture Embedder exec_time: %d ms", stats->gesture_embedder_stats->elem.elem_exec_time);
    MPP_LOG("Gesture Classifier exec_time: %d ms", stats->gesture_classifier_stats->elem.elem_exec_time);
#ifndef APP_SKIP_CONVERT_FOR_DISPLAY
    MPP_LOG("Convert Display exec_time: %d ms", stats->convert_display_stats->elem.elem_exec_time);
#endif
    MPP_LOG("Labels exec_time: %d ms", stats->labels_stats->elem.elem_exec_time);
#ifndef APP_SKIP_CONVERT_FOR_DISPLAY
#if !DISPLAY_TEXT
    MPP_LOG("Rotate exec_time: %d ms", stats->rotate_stats->elem.elem_exec_time);
#endif
#endif
#if DISPLAY_TEXT
    MPP_LOG("Compose exec_time: %d ms", stats->compose_stats->elem.elem_exec_time);
#endif
    mpp_stats_enable(MPP_STATS_GRP_ELEMENT);
}
#endif

/*
 * Update display text and optionally print inference results to the console.
 * Called once per OUTPUT_PRINT_PERIOD_MS from gesture_recognition_task.
 * Display text area is always refreshed; console output is gated by logs_enabled.
 */
void print_inference_stats(user_data_t *user_data, stats_collection_t *stats, text_info_t *text_info, bool logs_enabled)
{
    static uint32_t last_inf_frame_num = 0;
    static results_snapshot_t snap;
    bool updated = false;

    /* take a consistent copy under lock, then log/draw without holding it */
    results_lock(user_data);
    if (last_inf_frame_num != (uint32_t)user_data->inference_frame_num) {
        memcpy(snap.hand, user_data->hand_data, sizeof(snap.hand));
        memcpy(snap.gesture, user_data->gesture_data, sizeof(snap.gesture));
        memcpy(snap.rotation, user_data->has_hand_rotation, sizeof(snap.rotation));
        memcpy(snap.matrix, user_data->has_hand_matrix, sizeof(snap.matrix));
        snap.count = user_data->result_count;
        snap.blaze_ms = user_data->blaze_detect_inference_time_ms;
        snap.ldmk_ms = user_data->hand_ldmk_inference_time_ms;
        snap.emb_ms = user_data->gesture_emb_inference_time_ms;
        snap.cls_ms = user_data->gesture_cls_inference_time_ms;
        last_inf_frame_num = (uint32_t)user_data->inference_frame_num;
        updated = true;
    }
    results_unlock(user_data);

    if (updated)
        print_inference_results(&snap, text_info, logs_enabled);

#if PRINT_API_STATS
    if (logs_enabled)
        print_api_stats(stats->api_stats);
#endif

#if PRINT_MPP_STATS
    if (logs_enabled)
        print_mpp_stats(stats);
#endif

#if PRINT_ELEM_STATS
    if (logs_enabled)
        print_element_stats(stats);
#endif
#if (PRINT_API_STATS || PRINT_MPP_STATS || PRINT_ELEM_STATS)
    if (logs_enabled)
        MPP_LOG("");
#endif
}
