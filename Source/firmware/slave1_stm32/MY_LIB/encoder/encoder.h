/**
 * @file    encoder.h
 * @brief   Driver doc xung Encoder che do x4 tren TIM3 va tinh van toc RPM.
 */

#ifndef __ENCODER_H
#define __ENCODER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

typedef struct {
    TIM_TypeDef *timer;
    uint16_t     xung_rotor;
    float        hop_so;
    float        chu_ky_s;
    int16_t      cnt_cu;
    int32_t      delta_xung;
    int64_t      tong_xung;
    float        rpm_tho;
    float        rpm_loc;
} Encoder_t;

/** @brief Khoi tao thong so Encoder va dat thanh ghi dem TIM3->CNT ve 0. */
void  Encoder_KhoiTao(Encoder_t *enc, TIM_TypeDef *timer,
                      uint16_t xung_rotor, float hop_so, float chu_ky_s);

/** @brief Tinh do lech xung (tu xu ly tran 16-bit), quy doi RPM va loc EMA (alpha = 0.35). */
float Encoder_TinhRPM(Encoder_t *enc);

/** @brief Doc gia tri van toc da loc gan nhat (RPM). */
float Encoder_LayRPM(const Encoder_t *enc);

/** @brief Xoa bo dem phan cung va dat lai toan bo trang thai van toc ve 0. */
void  Encoder_DatLai(Encoder_t *enc);

#ifdef __cplusplus
}
#endif

#endif
