/*
	* Copyright 2024 NXP
	*
	* SPDX-License-Identifier: BSD-3-Clause
*/

/*
    * FILE NAME: ../../../examples/_boards/frdmmcxa153/demo_apps/mc_pmsm/pmsm_enc/m2_pmsm_appconfig.h
    * DATE: Mon Dec 07 2026, 10:47:05
*/

/*
{
    "mid": {
        "midInParamINom": 4,
        "midInParamNNom": 3000,
        "midPolePairIAPp": 4,
        "midElParamMeasRs": 0,
        "midElParamMeasLd": 0,
        "midElParamMeasLq": 0,
        "midElParamMeasUdt": 0
    },
    "parameters": {
        "parametersNmax": 4400,
        "parametersImax": 8.25,
        "parametersEmax": 15.1,
        "parametersPp": 2,
        "parametersRs": 0.45,
        "parametersLd": 0.000375,
        "parametersLq": 0.000429,
        "parametersKt": 0.01217,
        "parametersJ": 0.0000016,
        "parametersIphNom": 2,
        "parametersUphNom": 15,
        "parametersNnom": 4000,
        "parametersUdcbMax": 60.8,
        "parametersUdcbTrip": 29,
        "parametersUdcbUnder": 16,
        "parametersUdcbOver": 32,
        "parametersNover": 4300,
        "parametersNmin": 400,
        "parametersEblock": 1.4,
        "parametersEblockPer": 2000,
        "parametersUdcbIIRf0": 100,
        "parametersCalibDuration": 0.2,
        "parametersFaultDuration": 6,
        "parametersFreewheelDuration": 1.5,
        "parametersScalarUqMin": 1,
        "parametersAlignVoltage": 1.5,
        "parametersAlignDuration": 0.4,
        "parametersScalarVHzRatio": 100
    },
    "currentLoop": {
        "currentLoopSampleTime": 0.0000625,
        "currentLoopF0": 288,
        "currentLoopKsi": 1,
        "currentLoopOutputLimit": 90
    },
    "speedLoop": {
        "speedLoopSampleTime": 0.001,
        "speedLoopF0": 5,
        "speedLoopKsi": 1,
        "speedLoopIncUp": 10000,
        "speedLoopIncDown": 10000,
        "speedLoopCutOffFreq": 100,
        "speedLoopUpperLimit": 3,
        "speedLoopLowerLimit": -3,
        "speedLoopSLKp": 0.003,
        "speedLoopSLKi": 0.009,
        "speedLoopManualConstantTunning": false
    },
    "positionLoop": {
        "positionLoopSampleTime": 0.001,
        "positionLoopF0": 5,
        "positionLoopKsi": 1,
        "servo_positionLoopUpperLimit": 3000,
        "servo_positionLoopLowerLimit": -3000,
        "servo_speedLoopUpperLimit": 4,
        "servo_speedLoopLowerLimit": -4
    },
    "sensorless": {
        "sensorlessBemfObsrvF0": 300,
        "sensorlessBemfObsrvKsi": 1,
        "sensorlessTrackObsrvF0": 20,
        "sensorlessTrackObsrvKsi": 1,
        "sensorlessTrackObsrvIIRSpeedCutOff": 400,
        "sensorlessStartupRamp": 3000,
        "sensorlessStartupCurrent": 0.65,
        "sensorlessMergingSpeed": 500,
        "sensorlessMergingCoeff": 150
    }
}
*/

/*
{
    "motorName": "Linix 45ZWN 24-40",
    "motorDescription": "Configuration for LINIX motor."
}
*/

#ifndef __M1_PMSM_APPCONFIG_H 
#define __M1_PMSM_APPCONFIG_H 

/* MID*/
/* PARAMETERS*/
#define M1_N_MAX (921.534F)
#define M1_FREQ_MAX (146.667F)
#define M1_N_ANGULAR_MAX (4400.0F)
#define M1_I_MAX (8.25F)
#define M1_U_MAX (35.1029F)
#define M1_E_MAX (15.1F)
#define M1_MOTOR_PP (2)
#define M1_I_PH_NOM FRAC16(0.242424)
#define M1_N_NOM FRAC16(0.909091)
#define M1_U_DCB_MAX (60.8F)
#define M1_U_DCB_TRIP FRAC16(0.476974)
#define M1_U_DCB_UNDERVOLTAGE FRAC16(0.263158)
#define M1_U_DCB_OVERVOLTAGE FRAC16(0.526316)
#define M1_N_OVERSPEED FRAC16(0.977273)
#define M1_N_MIN FRAC16(0.0909091)
#define M1_E_BLOCK_TRH FRAC16(0.0927152)
#define M1_E_BLOCK_PER (2000)
#define M1_CALIB_DURATION (200)
#define M1_FAULT_DURATION (6000)
#define M1_FREEWHEEL_DURATION (1500)
#define M1_SCALAR_UQ_MIN FRAC16(0.0284877)
#define M1_ALIGN_VOLTAGE FRAC16(0.0427315)
#define M1_ALIGN_DURATION (6400)
#define M1_UDCB_IIR_B0 FRAC32(0.00962842)
#define M1_UDCB_IIR_B1 FRAC32(0.00962842)
#define M1_UDCB_IIR_A1 FRAC32(0.480743)
#define M1_SCALAR_VHZ_FACTOR_GAIN FRAC16(0.470046)
#define M1_SCALAR_VHZ_FACTOR_SHIFT (0)
#define M1_SCALAR_INTEG_GAIN ACC32(0.0183333)
#define M1_SCALAR_RAMP_UP FRAC32(0.000142045)
#define M1_SCALAR_RAMP_DOWN FRAC32(0.000142045)
/* CURRENTLOOP*/
#define M1_D_KP_GAIN ACC32(0.213206)
#define M1_D_KI_GAIN ACC32(0.0180371)
#define M1_Q_KP_GAIN ACC32(0.259137)
#define M1_Q_KI_GAIN ACC32(0.0206344)
#define M1_Q_IIR_ZC_B0 FRAC32(0.0368774)
#define M1_Q_IIR_ZC_B1 FRAC32(0.0368774)
#define M1_Q_IIR_ZC_A1 FRAC32(0.426245)
#define M1_CLOOP_LIMIT FRAC16(0.9)
/* SPEEDLOOP*/
#define M1_SPEED_RAMP_UP FRAC32(0.00227273)
#define M1_SPEED_RAMP_DOWN FRAC32(0.00227273)
#define M1_SPEED_LOOP_HIGH_LIMIT FRAC16(0.363636)
#define M1_SPEED_LOOP_LOW_LIMIT FRAC16(-0.363636)
#define M1_SPEED_PI_PROP_GAIN ACC32(0.461356)
#define M1_SPEED_PI_INTEG_GAIN ACC32(0.00724697)
#define M1_SPEED_IIR_B0 FRAC32(0.119529)
#define M1_SPEED_IIR_B1 FRAC32(0.119529)
#define M1_SPEED_IIR_A1 FRAC32(0.260943)
#define M1_SPEED_IIR_ZC_B0 FRAC32(0.00773252)
#define M1_SPEED_IIR_ZC_B1 FRAC32(0.00773252)
#define M1_SPEED_IIR_ZC_A1 FRAC32(0.484535)
/* POSITIONLOOP*/
#define M1_SERVO_POSITION_P_HIGH_LIMIT FRAC32(0.681818)
#define M1_SERVO_POSITION_P_LOW_LIMIT FRAC32(-0.681818)
#define M1_SERVO_SPEED_PI_HIGH_LIMIT FRAC16(0.484848)
#define M1_SERVO_SPEED_PI_LOW_LIMIT FRAC16(-0.484848)
#define M1_SERVO_POSITION_P_PROP_GAIN ACC32(9358.52)
#define M1_SERVO_FEED_FRWD_K1 ACC32(595.782)
#define M1_SERVO_FEED_FRWD_K2 ACC32(9.48216)
#define M1_SERVO_IIR_ZC_B0 FRAC32(0.00773252)
#define M1_SERVO_IIR_ZC_B1 FRAC32(0.00773252)
#define M1_SERVO_IIR_ZC_A1 FRAC32(0.484535)
#define M1_SERVO_SPEED_PI_PROP_GAIN ACC32(0.692035)
#define M1_SERVO_SPEED_PI_INTEG_GAIN ACC32(0.0217409)
/* SENSORLESS*/
#define M1_OL_START_RAMP_INC FRAC32(0.0000426136)
#define M1_OL_START_I FRAC16(0.0787879)
#define M1_MERG_SPEED_TRH FRAC16(0.113636)
#define M1_MERG_COEFF FRAC16(0.00156250)
#define M1_I_SCALE ACC32(0.930233)
#define M1_U_SCALE ACC32(0.659674)
#define M1_E_SCALE ACC32(0.283768)
#define M1_WI_SCALE ACC32(0.0612927)
#define M1_BEMF_DQ_KP_GAIN ACC32(0.526534)
#define M1_BEMF_DQ_KI_GAIN ACC32(0.0454978)
#define M1_TO_KP_SHIFT (-1)
#define M1_TO_KP_GAIN FRAC16(0.545455)
#define M1_TO_KI_SHIFT (-9)
#define M1_TO_KI_GAIN FRAC16(0.548351)
#define M1_TO_THETA_SHIFT (-5)
#define M1_TO_THETA_GAIN FRAC16(0.586667)
#define M1_TO_SPEED_IIR_B0 FRAC32(0.0364103)
#define M1_TO_SPEED_IIR_B1 FRAC32(0.0364103)
#define M1_TO_SPEED_IIR_A1 FRAC32(0.427179)
/* USER INPUT START */
#define AA 1
#define BB 3
#define CC 4
#define DD 2
/* USER INPUT END */
#endif /* __M1_PMSM_APPCONFIG_H */
