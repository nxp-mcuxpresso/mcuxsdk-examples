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
#include "atomic.h"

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

/*******************************************************************************
  * Variables
  ******************************************************************************/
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

    /* Init right hand text fields */
    y += space4items;
    draw_text_line(&text_ctx, "Right hand", row_indentation, y);
    y += get_font_height();
    draw_text_line(&text_ctx, "   Color: blue", row_indentation, y);

    y += get_font_height();
    init_text_field("   Score: ", row_indentation, y, &text_position.right_hand.hand_confidence);

    y += get_font_height();
    init_text_field("   Rotation: ", row_indentation, y, &text_position.right_hand.hand_rotation);

    y += get_font_height();
    draw_text_line(&text_ctx, "   Gesture:", row_indentation, y);
    y += get_font_height();
    init_text_field("      ", row_indentation, y, &text_position.right_hand.gesture);

    y += get_font_height();
    init_text_field("      Score: ", row_indentation, y, &text_position.right_hand.confidence);

    /* Init left hand text fields */
    y += space4items;
    draw_text_line(&text_ctx, "Left hand", row_indentation, y);
    y += get_font_height();
    draw_text_line(&text_ctx, "   Color: green", row_indentation, y);

    y += get_font_height();
    init_text_field("   Score: ", row_indentation, y, &text_position.left_hand.hand_confidence);

    y += get_font_height();
    init_text_field("   Rotation: ", row_indentation, y, &text_position.left_hand.hand_rotation);

    y += get_font_height();
    draw_text_line(&text_ctx, "   Gesture:", row_indentation, y);
    y += get_font_height();
    init_text_field("      ", row_indentation, y, &text_position.left_hand.gesture);

    y += get_font_height();
    init_text_field("      Score: ", row_indentation, y, &text_position.left_hand.confidence);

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
 ******************************************************************************/
/**
 * Update labeled rectangles and landmarks for blaze palm detector
 */
static void update_blaze_palm_labels(user_data_t *app_priv, uint32_t *hand_idxs)
{
#if DISPLAY_BLAZE_PALM_RECTS_LDMKS
    /* update labeled rectangle */
    if ( (app_priv->mp != NULL) && (app_priv->label_rect_elem != 0) ) {
        /* detected_count contains at least the detection zone box */
        app_priv->label_rect_params.labels.detected_rect = app_priv->detected_count + 1;
        app_priv->label_rect_params.labels.max_rect = MAX_LABEL_RECTS;
        app_priv->label_rect_params.labels.rectangles = app_priv->rectangles;

        /* Clear landmarks array */
        memset(&app_priv->landmarks[0], 0, sizeof(app_priv->landmarks));

        /* params init */
        app_priv->label_rect_params.labels.max_landmk = MAX_LABEL_RECTS * MAX_LANDMARKS;
        app_priv->label_rect_params.labels.detected_landmk = 0;
        app_priv->label_rect_params.labels.landmarks = app_priv->landmarks;

        /* Fill landmarks for each detected hand */
        uint32_t landmark_idx = 0;
        mpp_color_t landmark_color = {.rgb = {.R = 0xff, .G = 0x00, .B = 0x00}};
        /* Add all landmarks for this hand */
        for (int i = 0; i < app_priv->detected_count; i++)
        {
            uint32_t hand_idx = hand_idxs[i];
            for (uint32_t lm_idx = 0; lm_idx < MODEL_NUM_LANDMARKS && landmark_idx < (MAX_LABEL_RECTS * MAX_LANDMARKS); lm_idx++) {
                landmark_convert_params_t convert_params = {
                    .src_landmark = &app_priv->boxes[hand_idx].landmarks[lm_idx],
                    .dst_landmark = &app_priv->landmarks[landmark_idx],
                    .hand_idx = hand_idx,
                    .landmark_idx = lm_idx,
                    .color = &landmark_color
                };
                convert_landmark_coordinates(&convert_params);
                landmark_idx++;
                app_priv->label_rect_params.labels.detected_landmk++;
            }
        }
        /* Needed to clear previous landmarks if none detected */
        if (app_priv->label_rect_params.labels.detected_landmk == 0)
        {
            app_priv->label_rect_params.labels.detected_landmk = 1;
            app_priv->landmarks[0].clear = 1;
            if (mpp_element_update(app_priv->mp, app_priv->label_rect_elem, &app_priv->label_rect_params, true) != MPP_SUCCESS)
                MPP_LOGE("Error: Failed to update landmark input convert element");
        }
    }
#else
    /* detected_count contains at least the detection zone box */
    app_priv->label_rect_params.labels.detected_rect = 1;
    app_priv->label_rect_params.labels.max_rect = MAX_LABEL_RECTS;
    app_priv->label_rect_params.labels.rectangles = app_priv->rectangles;
    app_priv->label_rect_params.labels.max_landmk = MAX_LABEL_RECTS * MAX_LANDMARKS;
    app_priv->label_rect_params.labels.detected_landmk = 0;
    app_priv->label_rect_params.labels.landmarks = app_priv->landmarks;
    /* Clear landmarks array */
    memset(&app_priv->landmarks[0], 0, sizeof(app_priv->landmarks));
#endif /* DISPLAY_BLAZE_PALM_RECTS_LDMKS */
}

/**
 * Update landmark input converter parameters based on detected hand
 */
static void update_landmark_converter_params(user_data_t *app_priv, uint32_t *hand_idxs)
{
    /* Update convert element for landmark detector model inference */
    /* crop box of the hand
    * Use box 1 as the first box is reserved for the detection zone rectangle */
    uint32_t box_start = 1;
    for (uint32_t i = 0; i < app_priv->detected_count; i++) {
        app_priv->landmark_input_convert_params[i].convert.crop.left = app_priv->rectangles[box_start + i].left - BOXES_OFFSET_LEFT;
        app_priv->landmark_input_convert_params[i].convert.crop.right = app_priv->rectangles[box_start + i].right - BOXES_OFFSET_LEFT;
        app_priv->landmark_input_convert_params[i].convert.crop.top = app_priv->rectangles[box_start + i].top - BOXES_OFFSET_TOP;
        app_priv->landmark_input_convert_params[i].convert.crop.bottom = app_priv->rectangles[box_start + i].bottom - BOXES_OFFSET_TOP;

#if DEBUG_FRAME_ID
        _elem_t *elem = (_elem_t *) app_priv->blaze_palm_elem;
        app_priv->blaze_detector_frame_id = elem->io.in_buf[0]->frame_id;
        MPP_LOG("Updated elem convert with params %d %d %d %d form frame id %d",
                        app_priv->rectangles[box_start + i].left,
                        app_priv->rectangles[box_start + i].top,
                        app_priv->rectangles[box_start + i].right,
                        app_priv->rectangles[box_start + i].bottom,
                        app_priv->blaze_detector_frame_id);
#endif /* DEBUG_FRAME_ID */

        uint32_t hand_idx = hand_idxs[i];
        /* then add rotation based on the model output */
        if (app_priv->boxes[hand_idx].rotation != 0.0f)
        {
            app_priv->landmark_input_convert_params[i].convert.angle = ROTATE_CUSTOM;
            app_priv->landmark_input_convert_params[i].convert.custom_angle = -app_priv->boxes[hand_idx].rotation;
        }
        else
        {
            app_priv->landmark_input_convert_params[i].convert.angle = ROTATE_0;
            app_priv->landmark_input_convert_params[i].convert.custom_angle = 0.0f;
        }
        app_priv->landmark_input_convert_params[i].convert.ops |=  MPP_CONVERT_ROTATE;
    }
}

/**
 * Update landmarks for hand landmark detection
 */
static void update_hand_landmarks(user_data_t *app_priv, uint32_t hand_idx)
{
    static mpp_color_t landmark_color[MAX_PROCESSED_HANDS] = {
        {.rgb = {.R = 0x00, .G = 0xff, .B = 0x00}},
        {.rgb = {.R = 0x00, .G = 0x00, .B = 0xff}}
    };
    uint32_t color_idx = 0;
    if (app_priv->hand_data[hand_idx].has_hand)
    {
        if (hand_idx == 0)
        {
#if DISPLAY_BLAZE_PALM_RECTS_LDMKS
        app_priv->label_rect_params.labels.detected_landmk = app_priv->detected_count * MODEL_NUM_LANDMARKS;
#else
        app_priv->label_rect_params.labels.detected_landmk = 0;
#endif
        }
        if (app_priv->hand_data[hand_idx].left_hand)
            color_idx = 0;
        else
            color_idx = 1;
        uint32_t landmark_idx = app_priv->label_rect_params.labels.detected_landmk;
#if DEBUG_FRAME_ID
        _elem_t *elem = (_elem_t *) app_priv->hand_ldmk_elem;
        app_priv->hand_ldmk_frame_id = elem->io.in_buf[0]->frame_id;
        MPP_LOG("Converting labels for frame id %d with params %d %d %d %d", app_priv->hand_ldmk_frame_id,
                            app_priv->last_hand_ldk_crop_params[hand_idx].left,
                            app_priv->last_hand_ldk_crop_params[hand_idx].top,
                            app_priv->last_hand_ldk_crop_params[hand_idx].right,
                            app_priv->last_hand_ldk_crop_params[hand_idx].bottom);
#endif
        memcpy(&app_priv->has_hand_matrix[hand_idx][0][0],
               &app_priv->last_hand_ldk_crop_params[hand_idx].vglite_m[0][0],
               sizeof(app_priv->has_hand_matrix[hand_idx]));
        app_priv->has_hand_rotation[hand_idx] = app_priv->last_hand_ldk_crop_params[hand_idx].custom_rotation;

        /* Calculate inverse VGLite matrix once */
        float inv_matrix[3][3];
        if (app_priv->has_hand_rotation[hand_idx] != 0.0f)
            inverse_matrix(app_priv->has_hand_matrix[hand_idx], inv_matrix);

        /* Convert landmark coordinates from model input space to display space */
        for (uint32_t lm_idx = 0; lm_idx < MODEL_NUM_3D_LANDMARKS && landmark_idx < (MAX_LABEL_RECTS * MAX_LANDMARKS); lm_idx++)
        {
            if (app_priv->has_hand_rotation[hand_idx] == 0.0f)
            {
                uint32_t inp_w, inp_h, offset_l, offset_t;
                inp_w = app_priv->last_hand_ldk_crop_params[hand_idx].right - app_priv->last_hand_ldk_crop_params[hand_idx].left;
                inp_h = app_priv->last_hand_ldk_crop_params[hand_idx].bottom - app_priv->last_hand_ldk_crop_params[hand_idx].top;
                offset_l = app_priv->last_hand_ldk_crop_params[hand_idx].left + BOXES_OFFSET_LEFT;
                offset_t = app_priv->last_hand_ldk_crop_params[hand_idx].top + BOXES_OFFSET_TOP;

                landmark_3d_convert_params_t convert_params = {
                    .src_landmark = &app_priv->hand_data[hand_idx].landmarks[lm_idx],
                    .dst_landmark = &app_priv->landmarks[landmark_idx],
                    .hand_idx = hand_idx,
                    .landmark_idx = lm_idx,
                    .detection_w = inp_w,
                    .detection_h = inp_h,
                    .color = &landmark_color[color_idx],
                    .offset_left = offset_l,
                    .offset_top = offset_t
                };
                convert_landmark_coordinates_3d(&convert_params);
            }
            else
            {
                // Get the landmark coordinates from the hand detection crop region
                float lm_x = app_priv->hand_data[hand_idx].landmarks[lm_idx].x;
                float lm_y = app_priv->hand_data[hand_idx].landmarks[lm_idx].y;

                // Apply inverse VGLite matrix to transform back to camera frame coordinates (flipped)
                float camera_x = inv_matrix[0][0] * lm_x + inv_matrix[0][1] * lm_y + inv_matrix[0][2];
                float camera_y = inv_matrix[1][0] * lm_x + inv_matrix[1][1] * lm_y + inv_matrix[1][2];

                /* Reapply the crop offset to get coordinates in camera frame space */
                camera_x += app_priv->last_hand_ldk_crop_params[hand_idx].left + BOXES_OFFSET_LEFT;
                camera_y += app_priv->last_hand_ldk_crop_params[hand_idx].top + BOXES_OFFSET_TOP;

                // Set the converted landmark coordinates
                app_priv->landmarks[landmark_idx].x = (int16_t)camera_x;
                app_priv->landmarks[landmark_idx].y = (int16_t)camera_y;
                app_priv->landmarks[landmark_idx].color = landmark_color[hand_idx];
                /* Set basic landmark properties */
                app_priv->landmarks[landmark_idx].clear = 0; /* don't clear landmark */
                app_priv->landmarks[landmark_idx].width = LANDMARK_POINT_SIZE; /* landmark point size */
                app_priv->landmarks[landmark_idx].stripe = false;
                /* Encode hand and landmark index in tag */
                app_priv->landmarks[landmark_idx].tag = (hand_idx << 8) | lm_idx;
            }

            uint32_t ldk_x = app_priv->landmarks[landmark_idx].x;
            uint32_t ldk_y = app_priv->landmarks[landmark_idx].y;
            uint32_t ldk_width = app_priv->landmarks[landmark_idx].width;
            uint32_t ldk_width_x2 = ldk_width * 2;
            uint32_t ldk_right_limit = APP_CAMERA_WIDTH - ldk_width_x2;
            uint32_t ldk_bottom_limit = APP_CAMERA_HEIGHT - ldk_width_x2;
            if ((ldk_y <= ldk_width) || (ldk_y >= ldk_bottom_limit) || (ldk_x <= ldk_width) || (ldk_x >= ldk_right_limit))
            {
                app_priv->label_rect_params.labels.detected_landmk = 1;
                app_priv->landmarks[0].clear = 1;
                app_priv->hand_data[hand_idx].has_hand = false;
                break;
            }
            landmark_idx++;
            app_priv->label_rect_params.labels.detected_landmk++;
        }
    }
    else
    {
#if !DISPLAY_BLAZE_PALM_RECTS_LDMKS
        /* detected_count contains at least the detection zone box */
        app_priv->label_rect_params.labels.detected_rect = 1;
        app_priv->label_rect_params.labels.max_rect = MAX_LABEL_RECTS;
        app_priv->label_rect_params.labels.rectangles = app_priv->rectangles;

        /* Clear landmarks array */
        memset(&app_priv->landmarks[0], 0, sizeof(app_priv->landmarks));
#endif
        /* params init */
        app_priv->label_rect_params.labels.max_landmk = MAX_LABEL_RECTS * MAX_LANDMARKS;
        app_priv->label_rect_params.labels.detected_landmk = 1;
        app_priv->label_rect_params.labels.landmarks = app_priv->landmarks;

        app_priv->landmarks[0].clear = 1;
    }
}

/**
 * Start/stop pipelines based on hand detection
 */
static void manage_pipelines_on_detection(user_data_t *app_priv)
{
    if (app_priv->detected_count)
    {
        /* Stop the detector pipeline and start landmark pipeline */
        if (!mpp_is_running(app_priv->landmark_mp) && (mpp_start(app_priv->landmark_mp, 0, false) != MPP_SUCCESS))
            MPP_LOGE("Error:  Failed to start landmark detection pipeline branch");
    }
    else
    {
        for (uint32_t i = 0; i < MAX_PROCESSED_HANDS; i++)
            app_priv->hand_data[i].has_hand = false;
        if (mpp_is_running(app_priv->landmark_mp) && mpp_stop(app_priv->landmark_mp) != MPP_SUCCESS)
            MPP_LOGE("Error: Failed to stop landmark detection pipeline branch");
    }
}

/**
 * Manage pipelines after hand landmark detection
 */
static void manage_pipelines_after_landmark(user_data_t *app_priv)
{
#if (!CONTINUOUSLY_RUN_HAND_DETECTOR)
    bool switch_pipeline = false;
    for (uint32_t hand_idx = 0; hand_idx < app_priv->detected_count; hand_idx++)
    {
        if (!app_priv->hand_data[hand_idx].has_hand)
        {
            switch_pipeline = true;
            break;
        }
    }
#else
    const bool switch_pipeline = true;
#endif

    if (!switch_pipeline)
    {
        if (mpp_is_running(app_priv->blaze_detector_mp) && mpp_stop(app_priv->blaze_detector_mp) != MPP_SUCCESS)
            MPP_LOGE("Error: Failed to stop blaze palm detector pipeline");
    }
    else
    {
        if (!mpp_is_running(app_priv->blaze_detector_mp) && mpp_start(app_priv->blaze_detector_mp, 0, false) != MPP_SUCCESS)
            MPP_LOGE("Error: Failed to start blaze palm detector pipeline");
    }
}

/**
 * Handle blaze detector inference output
 */
static void handle_blaze_detector_output(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    status_t ret;
    static uint32_t hand_idxs[MAX_PROCESSED_HANDS] = {0};

    ret = BlazeDetectorPtq_ProcessOutput(
            inf_output,
            app_priv->boxes,
            NUM_BOXES_MAX,
            false);
    if (ret != kStatus_Success)
        MPP_LOGE("mpp_event_listener: process output error!");

    app_priv->detected_count = 0;
    app_priv->active_hand_idx = 0;
    app_priv->hand_idx_valid = false;
    app_priv->blaze_detect_inference_time_ms = inf_output->inference_time_ms;

    /* count valid results */
    for (uint32_t i = 0; i < NUM_BOXES_MAX; i++)
    {
        if (app_priv->boxes[i].score > 0)
        {
            hand_idxs[app_priv->detected_count++] = i;
            if (app_priv->detected_count >= MAX_PROCESSED_HANDS)
                break;
        }
    }

    if (app_priv->detected_count > MAX_PROCESSED_HANDS)
    {
        MPP_LOGE("Error: Multiple detections found (%d), expected max %d hands", app_priv->detected_count, MAX_PROCESSED_HANDS);
        return;
    }

    boxes_to_rects(app_priv->boxes, NUM_BOXES_MAX, MAX_LABEL_RECTS, app_priv->rectangles);

    update_blaze_palm_labels(app_priv, hand_idxs);

    if (app_priv->detected_count)
    {
        update_landmark_converter_params(app_priv, hand_idxs);

        /* Update convert element for landmark detector model inference */
        if (mpp_multipass_element_update(app_priv->landmark_mp,
                               app_priv->landmark_input_convert_elem,
                               &app_priv->landmark_input_convert_params[0],
                               app_priv->detected_count, true) != MPP_SUCCESS)
            MPP_LOGE("Error: Failed to update landmark input convert element");
        mpp_set_n_passes(app_priv->landmark_mp, app_priv->detected_count);
    }

    manage_pipelines_on_detection(app_priv);
    app_priv->inference_frame_num++;
}

/**
 * Handle hand landmark inference output
 */
static void handle_hand_landmark_output(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    status_t ret;
    uint32_t hand_idx = inf_output->pass_idx;

    if (!app_priv->hand_idx_valid ||
        hand_idx != app_priv->active_hand_idx) {
        return;
    }

    ret = HandLandmark_ProcessOutput(inf_output, &app_priv->hand_data[hand_idx]);
    if (ret != kStatus_Success)
        MPP_LOGE("mpp_event_listener: process output error for hand landmark model!");

    app_priv->hand_ldmk_inference_time_ms = inf_output->inference_time_ms;

    /* Update labeled rectangle element with detected faces and landmarks */
    if (app_priv->label_rect_elem != 0) {
        update_hand_landmarks(app_priv, hand_idx);

        /* prepare the output for the next model */
        float *gest_emb_inp = (float *) mpp_get_input_buff_address(app_priv->gesture_emb_elem, 0);
        if (gest_emb_inp == NULL)
        {
            MPP_LOGE("mpp_event_listener: Failed to get gesture embedder input buffer");
            return;
        }
        for (int i = 0; i < MODEL_NUM_3D_LANDMARKS; i++) {
            gest_emb_inp[i * 3] = app_priv->hand_data[hand_idx].landmarks[i].x;
            gest_emb_inp[i * 3 + 1] = app_priv->hand_data[hand_idx].landmarks[i].y;
            gest_emb_inp[i * 3 + 2] = app_priv->hand_data[hand_idx].landmarks[i].z;
        }

        /* Do a single update for both hands */
        if (app_priv->detected_count != 0 && hand_idx >= app_priv->detected_count - 1)
        {
            /* Update the element with both rectangles and landmarks */
            mpp_element_update(app_priv->mp, app_priv->label_rect_elem, &app_priv->label_rect_params, true);

            manage_pipelines_after_landmark(app_priv);

            app_priv->inference_frame_num++;
        }
    }
}

/**
 * Handle gesture embedder inference output
 */
static void handle_gesture_embedder_output(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    uint32_t hand_idx = inf_output->pass_idx;
    if (!app_priv->hand_idx_valid ||
        hand_idx != app_priv->active_hand_idx ||
        !app_priv->hand_data[hand_idx].has_hand) {
        return;
    }

    app_priv->gesture_emb_inference_time_ms = inf_output->inference_time_ms;

    /* Prepare gesture embedder output for gesture classifier input */
    float *gest_emb_output = (float *) inf_output->out_tensors[0]->data;
    float *gest_cls_inp = (float *) mpp_get_input_buff_address(app_priv->gesture_cls_elem, 0);
    if (gest_cls_inp == NULL) {
        MPP_LOGE("mpp_event_listener: Failed to get gesture classifier input buffer");
        return;
    }

    for (int i = 0; i < GESTURE_EMBEDDER_OUTPUT_SIZE; i++) {
        gest_cls_inp[i] = gest_emb_output[i];
    }
}

/**
 * Handle gesture classifier inference output
 */
static void handle_gesture_classifier_output(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    status_t ret;
    uint32_t hand_idx = inf_output->pass_idx;

    if (!app_priv->hand_idx_valid ||
        hand_idx != app_priv->active_hand_idx ||
        !app_priv->hand_data[hand_idx].has_hand) {
        return;
    }

    app_priv->gesture_cls_inference_time_ms = inf_output->inference_time_ms;

    /* Process gesture classifier output */
    ret = GestureClassifier_ProcessOutput(inf_output, &app_priv->gesture_data[hand_idx]);
    if (ret != kStatus_Success)
        MPP_LOGE("mpp_event_listener: process output error for gesture classifier model!");
}

/**
 * Handle convert parameters ready event for hand landmark conversion
 */
static void handle_convert_params_ready(user_data_t *app_priv, const mpp_convert_cb_param_t *convert_params)
{
    uint32_t hand_idx = convert_params->pass_idx;

    switch (convert_params->id) {
    case HAND_LANDMARK_CONVERT_ELEM_ID:
        if (hand_idx >= app_priv->detected_count) {
            MPP_LOG("mpp_event_listener: convert_params_ready pass_idx %lu out of range (detected_count %lu), discarding",
                (unsigned long)hand_idx, (unsigned long)app_priv->detected_count);
            app_priv->hand_idx_valid = false;
            return;
        }
        app_priv->active_hand_idx = hand_idx;
        app_priv->hand_idx_valid = true;
#if DEBUG_FRAME_ID
        _elem_t *elem = (_elem_t *) app_priv->landmark_input_convert_elem;
        app_priv->hand_ldmk_frame_id = elem->io.in_buf[0]->frame_id;
        MPP_LOG("Converted frame id %d with params %d %d %d %d", app_priv->hand_ldmk_frame_id,
                            convert_params->left,
                            convert_params->top,
                            convert_params->right,
                            convert_params->bottom);
#endif
        app_priv->last_hand_ldk_crop_params[hand_idx].left = convert_params->left;
        app_priv->last_hand_ldk_crop_params[hand_idx].top = convert_params->top;
        app_priv->last_hand_ldk_crop_params[hand_idx].right = convert_params->right;
        app_priv->last_hand_ldk_crop_params[hand_idx].bottom = convert_params->bottom;
        app_priv->last_hand_ldk_crop_params[hand_idx].custom_rotation = convert_params->rotation;
        memcpy((void *)&app_priv->last_hand_ldk_crop_params[hand_idx].vglite_m[0],
               (void *)convert_params->vg_lite_m,
                sizeof(app_priv->last_hand_ldk_crop_params[hand_idx].vglite_m));
        break;

    default:
        /* nothing to do */
        break;
    }
}

/**
 * Handle inference output ready event
 */
static void handle_inference_output_ready(user_data_t *app_priv, const mpp_inference_cb_param_t *inf_output)
{
    switch (inf_output->model_id) {
    case BLAZE_DETECTOR_MODEL_ID:
        /* check that we can modify the user data (not accessed by other task) */
        if (Atomic_CompareAndSwap_u32(&app_priv->accessing, 1, 0) == ATOMIC_COMPARE_AND_SWAP_SUCCESS) {
            handle_blaze_detector_output(app_priv, inf_output);
            /* end of modification of user data */
            __atomic_store_n(&app_priv->accessing, 0, __ATOMIC_SEQ_CST);
        }
        break;

    case HANDLANDMARK_MODEL_ID:
        /* process new hand data from inference */
        if (Atomic_CompareAndSwap_u32(&app_priv->accessing, 1, 0) == ATOMIC_COMPARE_AND_SWAP_SUCCESS) {
            handle_hand_landmark_output(app_priv, inf_output);
            /* end of modification of user data */
            __atomic_store_n(&app_priv->accessing, 0, __ATOMIC_SEQ_CST);
        }
        break;

    case GESTURE_EMBEDDER_MODEL_ID:
        if (Atomic_CompareAndSwap_u32(&app_priv->accessing, 1, 0) == ATOMIC_COMPARE_AND_SWAP_SUCCESS) {
            handle_gesture_embedder_output(app_priv, inf_output);
            /* end of modification of user data */
            __atomic_store_n(&app_priv->accessing, 0, __ATOMIC_SEQ_CST);
        }
        break;

    case GESTURE_CLASSIFIER_MODEL_ID:
        if (Atomic_CompareAndSwap_u32(&app_priv->accessing, 1, 0) == ATOMIC_COMPARE_AND_SWAP_SUCCESS) {
            handle_gesture_classifier_output(app_priv, inf_output);
            /* end of modification of user data */
            __atomic_store_n(&app_priv->accessing, 0, __ATOMIC_SEQ_CST);
        }
        break;

    default:
        MPP_LOG("mpp_event_listener: unknown model_id %d", inf_output->model_id);
        break;
    }
}

int mpp_event_listener(mpp_t mpp, mpp_evt_t evt, void *evt_data, void *user_data)
{
    /* user_data handle contains application private data */
    user_data_t *app_priv = (user_data_t *)user_data;

    switch(evt) {
    case MPP_EVENT_CONVERT_PARAMS_READY:
        /* cast evt_data pointer to correct structure matching the event */
        handle_convert_params_ready(app_priv, (mpp_convert_cb_param_t *) evt_data);
        break;

    case MPP_EVENT_INFERENCE_OUTPUT_READY:
        /* cast evt_data pointer to correct structure matching the event */
        handle_inference_output_ready(app_priv, (const mpp_inference_cb_param_t *) evt_data);
        break;

#if (DEBUG_PREVIEW_RECOGNITION == 1)
    case MPP_EVENT_INFERENCE_INPUT_READY:
    {
        const mpp_inference_inp_cb_params *inf_input = (const mpp_inference_inp_cb_params *) evt_data;
        /* only preview the Blaze detector input (the hand crop fed to the model) */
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
        /* nothing to do */
        break;
    }

    return 0;
}

static void print_inference_results(user_data_t *user_data, text_info_t *text_info, bool logs_enabled)
{
#if defined(USE_USB_CAMERA) && PRINT_JPEG_VALIDATION_STATS
    static const uint32_t jpeg_stats_print_freq = 10000 / portTICK_PERIOD_MS;
    static TickType_t jpeg_stats_last_print_time = 0;
    TickType_t tick = 0;
#endif

    if (logs_enabled) {
        MPP_LOG("=======================================================");
        MPP_LOG("inference time blaze palm model: %u ms", user_data->blaze_detect_inference_time_ms);
        MPP_LOG("inference time hand landmark model: %u ms", user_data->hand_ldmk_inference_time_ms);
        MPP_LOG("inference time gesture embedder model: %u ms", user_data->gesture_emb_inference_time_ms);
        MPP_LOG("inference time gesture classifier model: %u ms", user_data->gesture_cls_inference_time_ms);
    }

    /* Always update text_info so the display is refreshed regardless of logs setting. */
    text_info->blaze_detector_inference_time = user_data->blaze_detect_inference_time_ms;
    text_info->hand_landmark_inference_time =  user_data->hand_ldmk_inference_time_ms;
    text_info->gesture_embbeder_inference_time = user_data->gesture_emb_inference_time_ms;
    text_info->gesture_classifier_inference_time = user_data->gesture_cls_inference_time_ms;

    uint32_t n_left_hands = 0, n_right_hands = 0;
    uint32_t left_hand_idx = UINT32_MAX, right_hand_idx = UINT32_MAX;

    for (uint32_t i = 0; i < MAX_PROCESSED_HANDS; i++)
    {
        if (user_data->hand_data[i].has_hand)
        {
            if (logs_enabled) {
                MPP_LOG("=============Hand  %u=============", i);
                MPP_LOG("Detected hand score: %d%%", (uint32_t)(user_data->hand_data[i].score * 100.0f));
                MPP_LOG("%s hand", user_data->hand_data[i].left_hand ? "Left" : "Right");
                MPP_LOG("Detected gesture: %s (%d%%)", user_data->gesture_data[i].gesture,
                    (uint32_t)(user_data->gesture_data[i].score * 100.0f));
            }
            strcpy(text_info->hand[i].gesture, user_data->gesture_data[i].gesture);
            text_info->hand[i].left_hand = user_data->hand_data[i].left_hand;
            if (user_data->hand_data[i].left_hand) 
            {
                n_left_hands++;
                if (left_hand_idx == UINT32_MAX)
                    left_hand_idx = i;
            } else 
            {
                if (right_hand_idx == UINT32_MAX)
                    right_hand_idx = i;
                n_right_hands++;
            }
            text_info->hand[i].confidence = user_data->gesture_data[i].score * 100.0f;
            text_info->hand[i].hand_confidence = user_data->hand_data[i].score * 100.0f;
            text_info->hand[i].hand_rotation = user_data->has_hand_rotation[i];
#if DEBUG_VGLITE_MATRIX
            if (logs_enabled) {
                MPP_LOG("vglite_m = {");
                /* one log call per row: each log call prints its own header */
                for (uint32_t i = 0; i < 3; i++) {
                    MPP_LOG("   \t%.2f\t%.2f\t%.2f",
                           user_data->has_hand_matrix[i][i][0],
                           user_data->has_hand_matrix[i][i][1],
                           user_data->has_hand_matrix[i][i][2]);
                }
                MPP_LOG("}");
                MPP_LOG("rotation_angle = %s%f", user_data->has_hand_rotation[i] < 0 ? "-":"", user_data->has_hand_rotation[i]);
                float inverse_m[3][3];
                inverse_matrix(user_data->has_hand_matrix[i], inverse_m);
                MPP_LOG("inverse_m = {");
                for (uint32_t i = 0; i < 3; i++) {
                    MPP_LOG("   \t%.2f\t%.2f\t%.2f",
                           inverse_m[i][0], inverse_m[i][1], inverse_m[i][2]);
                }
                MPP_LOG("}");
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
    {
        MPP_LOG("Warning: %u left hands detected", n_left_hands);
    }
    else if (n_left_hands == 0)
    {
        if (n_right_hands)
            left_hand_idx = right_hand_idx ^ 1;
        else
            left_hand_idx = 1;
    }
    if (n_right_hands > 1)
    {
        MPP_LOG("Warning: %u right hands detected", n_right_hands);
    }
    else if (n_right_hands == 0)
    {
        if (n_left_hands)
            right_hand_idx = left_hand_idx ^ 1; 
        else
            right_hand_idx = 0;
    }
    if (left_hand_idx == right_hand_idx)
    {
        MPP_LOG("Warning: left and right hand indices are the same");
    }
    if (left_hand_idx >= MAX_PROCESSED_HANDS || right_hand_idx >= MAX_PROCESSED_HANDS)
    {
        MPP_LOGE("Warning: invalid hand indices - left: %u, right: %u", left_hand_idx, right_hand_idx);
        MPP_LOG("Using default values: 0 for right hand, 1 for left hand");
        right_hand_idx = 0;
        left_hand_idx = 1;
    }
    /* Always refresh the display text area. */
    text_info->left_hand_index = left_hand_idx;
    text_info->right_hand_index = right_hand_idx;
    draw_text_area(text_info, user_data->detected_count);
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
    if (logs_enabled) {
        MPP_LOG("=======================================================");
    }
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
    MPP_LOG("Split pipeline 0 fps: %d", stats->mpp_split_stats[0].mpp.fps);
    MPP_LOG("Split pipeline 0 exec_time: %d ms", stats->mpp_split_stats[0].mpp.mpp_exec_time);
    MPP_LOG("Split pipeline 1 fps: %d", stats->mpp_split_stats[1].mpp.fps);
    MPP_LOG("Split pipeline 1 exec_time: %d ms", stats->mpp_split_stats[1].mpp.mpp_exec_time);
    MPP_LOG("Background blaze detector pipeline fps: %d", stats->mpp_stats_blaze->mpp.fps);
    MPP_LOG("Background blaze detector pipeline exec_time: %d ms", stats->mpp_stats_blaze->mpp.mpp_exec_time);
    MPP_LOG("Background landmark pipeline fps: %d", stats->mpp_stats_bg_ldmk->mpp.fps);
    MPP_LOG("Background landmark pipeline exec_time: %d ms", stats->mpp_stats_bg_ldmk->mpp.mpp_exec_time);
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

    if (Atomic_CompareAndSwap_u32(&user_data->accessing, 1, 0)) {
        if (last_inf_frame_num != user_data->inference_frame_num) {
            print_inference_results(user_data, text_info, logs_enabled);
            last_inf_frame_num = user_data->inference_frame_num;
        }
        __atomic_store_n(&user_data->accessing, 0, __ATOMIC_SEQ_CST);
    }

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
