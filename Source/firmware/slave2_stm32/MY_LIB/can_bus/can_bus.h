/**
 * @file    can_bus.h
 * @brief   Giao thuc CAN Bus 500 kbps, Telemetry dinh ky va Watchdog an toan cho STM32 Slave.
 */

#ifndef __CAN_BUS_H
#define __CAN_BUS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include <stdint.h>

#define CAN_ID_TOC_DO_1         0x101
#define CAN_ID_TOC_DO_2         0x102
#define CAN_ID_PID_1            0x103
#define CAN_ID_PID_2            0x104
#define CAN_ID_LED_1            0x105
#define CAN_ID_PING             0x110

#define CAN_ID_TELEM_1          0x201
#define CAN_ID_TELEM_2          0x202
#define CAN_ID_ACK              0x210

#define MA_PING                 0xAA
#define MA_ACK                  0x55
#define CHU_KY_TELEM_MS         50
#define TIMEOUT_MASTER_MS       2000
#define CHU_KY_NHAY_LED_MS      500

typedef enum {
    LED_TAT  = 0,
    LED_BAT  = 1,
    LED_NHAY = 2
} CheDoLED_t;

/** @brief Kich hoat ngat nhan khung tin CAN1 tren hang doi FIFO0. */
void    CAN_KhoiTao(void);

/** @brief Chay nen khong chan: gui Telemetry (50 ms), Watchdog (2000 ms) va nhay LED (500 ms). */
void    CAN_XuLyDinhKy(void);

/** @brief Rut het khung tin trong FIFO0 va giai ma lenh (goi trong ISR CAN1 RX0). */
void    CAN_NgatNhan(void);

/** @brief Dong goi va gui ban tin Telemetry cua Slave (0x201 hoac 0x202). */
uint8_t CAN_GuiTelemetry(void);

/** @brief Gui khung ACK (0x210) xac nhan da nhan va thuc thi lenh tu Master. */
uint8_t CAN_GuiACK(uint8_t ma_lenh);

/** @brief Kiem tra trang thai ket noi voi Master (1 = online, 0 = offline). */
uint8_t CAN_DangOnline(void);

#if (NODE_SLAVE == 2)
/** @brief Cap nhat gia tri nhiet do va do am DHT11 cho ban tin Telemetry 0x202. */
void    CAN_CapNhatDHT(int8_t nhiet_do, uint8_t do_am);
#endif

#ifdef __cplusplus
}
#endif

#endif
