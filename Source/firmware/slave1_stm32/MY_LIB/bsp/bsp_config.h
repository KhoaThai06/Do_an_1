/**
 * @file    bsp_config.h
 * @brief   Khoi tao ngoai vi STM32F103 (SysTick, GPIO, TIM2/3/4, CAN1) bang SPL V3.6.0.
 */

#ifndef __BSP_CONFIG_H
#define __BSP_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/** @brief Khoi tao nhom uu tien ngat NVIC va toan bo ngoai vi tren board. */
void     BSP_KhoiTao(void);

/** @brief Cau hinh SysTick tao nhip thoi gian 1 ms (1 kHz). */
void     BSP_KhoiTaoSysTick(void);

/** @brief Tang bo dem mili-giay he thong trong ngat SysTick. */
void     BSP_TangMs(void);

/** @brief Doc moc thoi gian he thong hien tai (don vi: ms). */
uint32_t BSP_LayMs(void);

/** @brief Tao do tre cho theo mili-giay dua tren SysTick. */
void     BSP_TreMs(uint32_t ms);

/** @brief Cau hinh chan dieu khien chieu L298N va ngoai vi rieng PB12. */
void     BSP_KhoiTaoGPIO(void);

/** @brief Cau hinh TIM2_CH1 (PA0) phat xung PWM 1 kHz (ARR = 999). */
void     BSP_KhoiTaoPWM(void);

/** @brief Cau hinh TIM3 (PA6/PA7) doc Encoder che do x4 voi bo loc ICFilter = 6. */
void     BSP_KhoiTaoEncoder(void);

/** @brief Cau hinh TIM4 tao ngat chu ky 20 ms (50 Hz) cho vong dieu khien PID. */
void     BSP_KhoiTaoTIM4(void);

/** @brief Cau hinh CAN1 500 kbps (PA11/PA12), tu hoi Bus-Off va loc ID 0x100..0x1FF. */
void     BSP_KhoiTaoCAN(void);

/** @brief Khoa toan bo ngat va dung CPU khi khoi tao phan cung that bai. */
void     BSP_BaoLoi(void);

#ifdef __cplusplus
}
#endif

#endif
