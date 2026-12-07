/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _GESTURE_RECOGNITION_POSTPROC_H_
#define _GESTURE_RECOGNITION_POSTPROC_H_

#include <stdint.h>
#include <stdbool.h>
#include "mpp_api.h"
#include "draw_text.h"
#include "gesture_recognition_config.h"

extern uint8_t g_text_img[TEXT_WIDTH*TEXT_HEIGHT*TEXT_BPP];
#if (DEBUG_PREVIEW_RECOGNITION == 1)
extern uint8_t g_inf_img[INFPVW_WIDTH*INFPVW_HEIGHT*INFPVW_BPP];
#endif

void swap_rows(float matrix[3][3 * 2], int row1, int row2);
int inverse_matrix(float (*matrix)[3], float (*inverse)[3]);
void convert_landmark_coordinates(const landmark_convert_params_t* params);
void convert_landmark_coordinates_3d(const landmark_3d_convert_params_t* params);
void boxes_to_rects(box_data boxes[], uint32_t num_boxes, uint32_t max_boxes, mpp_labeled_rect_t *rects);
int mpp_event_listener(mpp_t mpp, mpp_evt_t evt, void *evt_data, void *user_data);
void init_text_area(void* buf, uint32_t size, text_info_t* text);
void draw_text_area(text_info_t* text, uint32_t n_hands);
int gesture_results_lock_create(user_data_t *user_data);
void gesture_results_lock_destroy(user_data_t *user_data);
void print_inference_stats(user_data_t *user_data, stats_collection_t *stats, text_info_t *text_info, bool logs_enabled);

#endif /* _GESTURE_RECOGNITION_POSTPROC_H_ */
