/**
 * @file    main.h
 * @brief   Dinh danh Node 2 va anh xa chan GPIO cho STM32 Slave 2 (Kenh B P3: PA2=IN3, PA1=IN4).
 */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f10x.h"
#include <stdint.h>

#define NODE_SLAVE      2

#define CONG_PWM        GPIOA
#define CHAN_PWM        GPIO_Pin_0
#define CONG_IN_A       GPIOA
#define CHAN_IN_A       GPIO_Pin_2
#define CONG_IN_B       GPIOA
#define CHAN_IN_B       GPIO_Pin_1

#define CONG_ENC        GPIOA
#define CHAN_ENC_A      GPIO_Pin_6
#define CHAN_ENC_B      GPIO_Pin_7

#define CONG_CAN        GPIOA
#define CHAN_CAN_RX     GPIO_Pin_11
#define CHAN_CAN_TX     GPIO_Pin_12

#define CONG_DHT        GPIOB
#define CHAN_DHT        GPIO_Pin_12

#ifdef __cplusplus
}
#endif

#endif
