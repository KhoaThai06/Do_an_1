/**
 * @file    motor.h
 * @brief   Driver dieu khien chieu quay va xung PWM cho mach cau H L298N.
 */

#ifndef __MOTOR_H
#define __MOTOR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

typedef enum {
    CHIEU_PHANH  = 0,
    CHIEU_THUAN  = 1,
    CHIEU_NGHICH = 2
} ChieuQuay_t;

typedef struct {
    TIM_TypeDef  *timer;
    uint16_t      kenh;
    GPIO_TypeDef *cong_a;
    uint16_t      chan_a;
    GPIO_TypeDef *cong_b;
    uint16_t      chan_b;
    uint32_t      arr;
    ChieuQuay_t   chieu;
    uint8_t       duty;
} Motor_t;

/** @brief Gan Timer PWM, hai chan chieu L298N va dua dong co ve trang thai phanh. */
void Motor_KhoiTao(Motor_t *m, TIM_TypeDef *timer, uint16_t kenh,
                   GPIO_TypeDef *cong_a, uint16_t chan_a,
                   GPIO_TypeDef *cong_b, uint16_t chan_b,
                   uint32_t arr);

/** @brief Dat chieu quay (phanh/thuan/nghich) va phan tram duty PWM (0..100%). */
void Motor_DatTrangThai(Motor_t *m, ChieuQuay_t chieu, uint8_t duty);

/** @brief Dieu khien dong co tu tin hieu PWM co dau trong khoang [-100, +100]%. */
void Motor_DatPWM(Motor_t *m, float pwm_co_dau);

/** @brief Ngat xung PWM ve 0% va keo hai chan dieu khien ve muc thap de phanh. */
void Motor_Phanh(Motor_t *m);

#ifdef __cplusplus
}
#endif

#endif
