/**
 * @file    control_loop.h
 * @brief   Vong dieu khien kin van toc 20 ms (50 Hz): Encoder -> PID -> Motor L298N.
 */

#ifndef __CONTROL_LOOP_H
#define __CONTROL_LOOP_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "motor.h"
#include "encoder.h"
#include "pid.h"

extern Motor_t   g_motor;
extern Encoder_t g_encoder;
extern PID_t     g_pid;

/** @brief Khoi tao Motor, Encoder, PID voi thong so GA25-370 va bat ngat TIM4 (50 Hz). */
void  VongPID_KhoiTao(void);

/** @brief Thuc thi mot chu ky dieu khien: doc RPM, tinh PID va cap nhat xung PWM. */
void  VongPID_ChayMotBuoc(void);

/** @brief Xu ly co ngat tran TIM4 (chu ky 20 ms) va goi buoc dieu khien. */
void  VongPID_NgatTIM4(void);

/** @brief Dat van toc muc tieu (RPM) cho bo PID. */
void  VongPID_DatTocDo(float rpm);

/** @brief Bat (1) hoac tat va phanh khan cap dong co (0). */
void  VongPID_BatTat(uint8_t cho_phep);

/** @brief Cap nhat bo ba he so Kp, Ki, Kd khi he thong dang chay. */
void  VongPID_DatHeSo(float kp, float ki, float kd);

/** @brief Doc van toc thuc te da loc hien tai (RPM). */
float VongPID_LayRPM(void);

/** @brief Doc van toc muc tieu hien tai (RPM). */
float VongPID_LayMucTieu(void);

/** @brief Doc gia tri dau ra PWM hien tai cua bo PID ([-100, +100]%). */
float VongPID_LayPWM(void);

#ifdef __cplusplus
}
#endif

#endif
