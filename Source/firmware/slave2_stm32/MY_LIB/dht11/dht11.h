/**
 * @file    dht11.h
 * @brief   Driver cam bien nhiet do va do am DHT11 (PB12) dung TIM1 do phan giai 1 us.
 */

#ifndef __DHT11_H
#define __DHT11_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

typedef struct {
    int8_t  nhiet_do;
    uint8_t do_am;
    uint8_t hop_le;
} DHT11_t;

/** @brief Khoi tao bo dem TIM1 (1 MHz, 1 us/tick) va chan giao tiep DHT11. */
void    DHT11_KhoiTao(void);

/** @brief Doc khung 40-bit tu DHT11 va kiem tra checksum (tra ve 1 neu hop le). */
uint8_t DHT11_Doc(DHT11_t *kq);

#ifdef __cplusplus
}
#endif

#endif
