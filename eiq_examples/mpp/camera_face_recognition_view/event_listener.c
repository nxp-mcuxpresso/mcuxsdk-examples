/*
 * Copyright 2025-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "stdio.h"

#include "FreeRTOS.h"
#include "atomic.h"

#include "fsl_common.h"
#include "hal_log.h"

#include "mpp_api.h"
#include "mpp_config.h"
#include "mpp_api_types_internal.h"

#include "face_box_utils.h"
#include "app_constants.h"
#include "app_types.h"

#include "mobilefacenet_output_postproc_quantized.h"
#include "scrfd_kps_output_postproc.h"
#include "antispoofing_output_postproc_quantized.h"

#include APP_TFLITE_MOBILEFACENET_INFO
#include APP_TFLITE_SCRFD_KPS_INFO
#include APP_TFLITE_ANTISPOOFING_INFO

extern int user_data_access(user_data_t *user_data, uint32_t timeout);
extern void user_data_release(user_data_t *user_data);

extern float face_reco_threshold;

static int g_detect_id = 0;
static int g_reco_id = 0;

/**
 * Set face landmark color based on landmark type
 * @param landmark: Pointer to landmark structure to set color for
 * @param landmark_type: Type of landmark (0=left eye, 1=right eye, 2=nose, etc.)
 */
void set_face_landmark_color(mpp_landmark_t* landmark, uint32_t landmark_type) {
    switch (landmark_type) {
        case 0: /* left eye */
            landmark->color.rgb.R = 0x00;
            landmark->color.rgb.G = 0xff;
            landmark->color.rgb.B = 0x00;
            break;
        case 1: /* right eye */
            landmark->color.rgb.R = 0x00;
            landmark->color.rgb.G = 0xff;
            landmark->color.rgb.B = 0x00;
            break;
        case 2: /* nose */
            landmark->color.rgb.R = 0xff;
            landmark->color.rgb.G = 0xff;
            landmark->color.rgb.B = 0x00;
            break;
        case 3: /* mouth left */
            landmark->color.rgb.R = 0xff;
            landmark->color.rgb.G = 0x00;
            landmark->color.rgb.B = 0xff;
            break;
        case 4: /* mouth right */
            landmark->color.rgb.R = 0xff;
            landmark->color.rgb.G = 0x00;
            landmark->color.rgb.B = 0xff;
            break;
        default: /* other landmarks */
            landmark->color.rgb.R = 0x00;
            landmark->color.rgb.G = 0x00;
            landmark->color.rgb.B = 0xff;
            break;
    }
}

/**
 * Convert landmark coordinates from detection space to view dimensions
 * @param src_landmark: Source landmark coordinates from detection
 * @param dst_landmark: Destination landmark structure for display
 * @param face_idx: Index of the face this landmark belongs to
 * @param landmark_idx: Index of the landmark within the face
 */
static void convert_landmark_coordinates(const coord_t* src_landmark, mpp_landmark_t* dst_landmark,
                                uint32_t face_idx, uint32_t landmark_idx) {
    /* Set basic landmark properties */
    dst_landmark->clear = 0; /* don't clear landmark */
    dst_landmark->width = LANDMARK_POINT_SIZE; /* landmark point size */
    dst_landmark->stripe = false;

    /* Convert coordinates from detection space to view dimensions */
    dst_landmark->x = (src_landmark->x * CROP_SIZE_LEFT / SCRFD_KPS_WIDTH) + CROP_LEFT;
    dst_landmark->y = (src_landmark->y * CROP_SIZE_TOP / SCRFD_KPS_HEIGHT) + CROP_TOP;

    /* Encode face and landmark index in tag */
    dst_landmark->tag = (face_idx << 8) | landmark_idx;

    /* Set color based on landmark type */
    set_face_landmark_color(dst_landmark, landmark_idx);
}

int mpp_event_listener(mpp_t mpp, mpp_evt_t evt, void *evt_data, void *user_data)
{
    status_t ret = 0;
    const mpp_inference_cb_param_t *inf_output;
    const img_quality_metrics_t *img_quality_metrics;
    const mpp_convert_cb_param_t *conv_param;
    recognition_result result;
    antispoofing_result liveness;
#ifdef DEBUG_PREVIEW_RECOGNITION
    const mpp_inference_inp_cb_params *inf_input;
    int imgsize = 0;
    int model_width = 0;
    int model_height = 0;
    mpp_pixel_format_t model_format = MPP_PIXEL_RGB;
    int bpp = 3; /* RGB88 */
#endif

    /* user_data handle contains application private data */
    user_data_t *app_priv = (user_data_t *)user_data;

    switch(evt) {
    case MPP_EVENT_CONVERT_PARAMS_READY:
        conv_param = (const mpp_convert_cb_param_t *) evt_data;
        if (conv_param->id == SCRFD_CONV_ELEM_ID)
        {
            /* Stop mp_split pipeline in advance in case a face is detected */
            if (app_priv->mp_split != mpp)
                mpp_stop(app_priv->mp_split);
            else
                MPP_LOG("mp_split and inference branches are the same.Skipe calling mpp_stop");
        }
        break;
    case MPP_EVENT_INFERENCE_INPUT_READY:
#ifdef DEBUG_PREVIEW_RECOGNITION
        inf_input = (const mpp_inference_inp_cb_params *) evt_data;
        /* copy inference input view data */
        if (app_priv->cur_model == MODEL_MOBILEFACENET)
        {
            model_height = MOBILEFACENET_HEIGHT;
            model_width = MOBILEFACENET_WIDTH;
            model_format = MPP_PIXEL_BGR;
            bpp = 3;
        }
        else if (app_priv->cur_model == MODEL_ANTISPOOFING)
        {
            model_height = ANTISPOOFING_HEIGHT;
            model_width = ANTISPOOFING_WIDTH;
            model_format = MPP_PIXEL_GRAY;
            bpp = 1;
        }
        else    /* SCRFD do not preview */
            break;

        /* store face image */
        imgsize = model_width * model_height * bpp;  /* RGB888 */
        if (app_priv->inference_view)
        {
            memcpy(app_priv->inference_view, (uint8_t *)(inf_input->in_tensors[0]->data), imgsize);
        }
        /* show detected face preview */
        app_priv->p_params_compose->compose.image_list[COMPOSE_INFPVW_INDEX].width = model_width;
        app_priv->p_params_compose->compose.image_list[COMPOSE_INFPVW_INDEX].height = model_height;
        app_priv->p_params_compose->compose.image_list[COMPOSE_INFPVW_INDEX].format = model_format;
        app_priv->p_params_compose->compose.image_list[COMPOSE_INFPVW_INDEX].buffer = app_priv->inference_view;
        mpp_element_update(app_priv->mp, app_priv->compose_elem, app_priv->p_params_compose, true);
#endif
        break;

    case MPP_EVENT_INFERENCE_OUTPUT_READY:
        /* cast evt_data pointer to correct structure matching the event */
        inf_output = (const mpp_inference_cb_param_t *) evt_data;

        if (user_data_access(app_priv, 0))
        {
            switch(inf_output->model_id)
            {
                case SCRFD_INF_ELEM_ID:
                {
                    _elem_t *elem = (_elem_t *) app_priv->scrfd_elem;
                    g_detect_id = elem->io.in_buf[0]->frame_id;
                    ret = SCRFDKPS_ProcessOutput(
                            inf_output,
                            app_priv->final_boxes,
                            NUM_BOXES_MAX,
                            true); // return only the face with the largest area

                    app_priv->last_model = MODEL_SCRFD_KPS;

#ifdef DEBUG
                    if (g_reco_id == g_detect_id)
                        MPP_LOG("Warning: Running detection on the same frame (%d) as last recognition", g_detect_id);
#endif

                    if (ret != kStatus_Success)
                    {
                        MPP_LOGE("mpp_event_listener: SCRFD process output error!");
                    }
                    else
                    {
                        /* count valid results */
                        app_priv->detected_count = 0;
                        for (uint32_t i = 0; i < NUM_BOXES_MAX; i++)
                        {
                            if (app_priv->final_boxes[i].score > 0)
                                app_priv->detected_count++;
                        }
                    }

                    /* update labeled rectangle */
                    memset(&app_priv->label_rect_params, 0, sizeof(app_priv->label_rect_params));
                    /* detected_count contains at least the detection zone box */
                    app_priv->label_rect_params.labels.detected_rect = app_priv->detected_count + 1;
                    app_priv->label_rect_params.labels.max_rect = MAX_LABEL_RECTS;
                    app_priv->label_rect_params.labels.rectangles = app_priv->labels;
                    app_priv->label_rect_params.labels.max_landmk = MAX_LABEL_RECTS * SCRFD_NUM_LANDMARKS;
                    app_priv->label_rect_params.labels.detected_landmk = 0;
                    app_priv->label_rect_params.labels.landmarks = app_priv->landmarks;
                    bool face_ok = boxes_to_rects(app_priv->final_boxes, NUM_BOXES_MAX, MAX_LABEL_RECTS, app_priv->label_rect_params.labels.rectangles);
#ifdef DEBUG_PRINT_SCRFD_LANDMARKS
                    /* Fill landmarks for each detected face */
                    /* Use final box 0 for landmarks as SCRFD returns only largest face */
                    uint32_t landmark_idx = 0;
                    if (face_ok && app_priv->detected_count)
                    {
                        /* Add all landmarks for this face */
                        for (uint32_t lm_idx = 0; lm_idx < SCRFD_NUM_LANDMARKS && landmark_idx < (NUM_BOXES_MAX * SCRFD_NUM_LANDMARKS); lm_idx++)
                        {
                            convert_landmark_coordinates(&app_priv->final_boxes[0].landmarks[lm_idx],
                                                         &app_priv->label_rect_params.labels.landmarks[landmark_idx],
                                                         0, lm_idx);
                            landmark_idx++;
                            app_priv->label_rect_params.labels.detected_landmk++;
                        }
                    }
                    else
                    {
                        app_priv->label_rect_params.labels.detected_landmk = 1;
                        app_priv->label_rect_params.labels.landmarks[0].clear = 1;
                    }
#endif

                    if ( (app_priv->state == STATE_DETECTING) && (face_ok) )
                    {
                        app_priv->state = STATE_DETECTED;
                    }
                    else
                    {
                        /*restart mp_split for next face detection */
                        mpp_start(app_priv->mp_split, 0, false);
                    }

                    if ( (app_priv->labrect_elem != 0) && ( app_priv->mp != NULL ) )
                        mpp_element_update(app_priv->mp, app_priv->labrect_elem, &app_priv->label_rect_params, true);

                    app_priv->detection_inference_time = inf_output->inference_time_ms;
                }
                break;

                case MOBILEFACENET_INF_ELEM_ID:
                {
                    _elem_t *elem = (_elem_t *) app_priv->mobilefacenet_elem;
                    g_reco_id = elem->io.in_buf[0]->frame_id;
                    MOBILEFACENET_ProcessOutput(
                            inf_output,
                            app_priv->db,
                            app_priv->db_max,
                            &result,
                            face_reco_threshold);

                    /* copy recognition results */
                    memcpy(&app_priv->result, &result, sizeof(result));
                    app_priv->last_model = MODEL_MOBILEFACENET;
#ifdef DEBUG
                    if (g_reco_id != g_detect_id)
                        MPP_LOG("Warning: Recognize frame id=%d, detected on frame id=%d", g_reco_id, g_detect_id);
#endif
                    /* manage recognition vs registration */
                    if (app_priv->result.similarity_percentage > 0 && app_priv->image_brightness_ok && app_priv->image_contrast_ok)
                    {
                        MPP_LOG("*** Recognized %s ***", app_priv->result.recognized_name);

                        if (app_priv->state == STATE_RECOGNIZING)
                            app_priv->state = STATE_RECOGNIZED;
                    }
                    else
                    {
                        /* *** Face not recognized! *** */
                        if (app_priv->state == STATE_RECOGNIZING)
                            app_priv->state = STATE_NOT_RECOGNIZED;
                    }
                    app_priv->recognition_inference_time = inf_output->inference_time_ms;
                }
                break;

                case ANTISPOOFING_INF_ELEM_ID:
                {
                    ANTISPOOFING_ProcessOutput(
                            inf_output,
                            &liveness);
                    memcpy(&app_priv->liveness, &liveness, sizeof(liveness));

                    app_priv->last_model = MODEL_ANTISPOOFING;

                    /* Check whether the face is real or fake, if it's real proceed with recognition else stop the pipeline. */
                    if ((app_priv->state == STATE_CHECKING_ANTISPOOFING) && (app_priv->liveness.result[1] > SPOOFING_THRESHOLD))
                        app_priv->state = STATE_REAL;
                    else
                        app_priv->state = STATE_SPOOF;
                    app_priv->antispoofing_inference_time = inf_output->inference_time_ms;
                }
                break;

                default:
                    MPP_LOGE("mpp_event_listener: unknown model_id %d", inf_output->model_id);
                    break;
            }

            app_priv->inference_frame_num++;

            /* end of modification of user data */
            user_data_release(app_priv);
        }
        else
        {
            /* In case there is an user data access conflict, force the update of the pipeline only when
             * current model is MOBILEFACENET or ANTISPOOFING to ensure the pipeline is ran again on the
             * same frame */
            if (inf_output->model_id == MOBILEFACENET_INF_ELEM_ID || inf_output->model_id == ANTISPOOFING_INF_ELEM_ID)
            {
                mpp_force_update(mpp);
            }
            else if (inf_output->model_id == SCRFD_INF_ELEM_ID)
            {
                /* mp_split was stopped on MPP_EVENT_CONVERT_PARAMS_READY and is normally
                 * restarted when the SCRFD result is processed. This result is dropped
                 * because user data is busy, so restart mp_split here. Otherwise no new
                 * frame reaches the detection branch and detection stops for good. */
                mpp_start(app_priv->mp_split, 0, false);
            }
        }
        break;

    case MPP_EVENT_QUALITY_CHECK_READY:
        /* cast evt_data pointer to correct structure matching the event */
        img_quality_metrics = (const img_quality_metrics_t *) evt_data;
        if (img_quality_metrics == NULL)
            return 0;
        if (app_priv->cur_model == MODEL_MOBILEFACENET)
        {
             /* store quality check result for later use */
            if (user_data_access(app_priv, 0))
            {
                /* determine image quality based on brightness and contrast thresholds */
                app_priv->image_brightness_ok = (img_quality_metrics->brightness >= MIN_BRIGHTNESS_THRESHOLD && 
                                    img_quality_metrics->brightness <= MAX_BRIGHTNESS_THRESHOLD);
                app_priv->image_contrast_ok = (img_quality_metrics->contrast >= MIN_CONTRAST_THRESHOLD &&
                                    img_quality_metrics->contrast <= MAX_CONTRAST_THRESHOLD);

                user_data_release(app_priv);
            }
        }
        break;
    case MPP_EVENT_INVALID:
    default:
        /* nothing to do */
        break;
    }

    return 0;
}