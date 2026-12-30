/**
 * @file    can_master.h
 * @brief   Giao thuc CAN Master (ESP32 TWAI 500 kbps) va bang trang thai hai node Slave.
 */

#ifndef __CAN_MASTER_H
#define __CAN_MASTER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "driver/gpio.h"

#define CAN_CHAN_TX             GPIO_NUM_4
#define CAN_CHAN_RX             GPIO_NUM_5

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
#define CHU_KY_PING_MS          500
#define TIMEOUT_NODE_MS         1500

typedef struct {
    float    rpm;
    float    pwm;
    uint8_t  led;
    int8_t   nhiet_do;
    uint8_t  do_am;
    uint8_t  online;
    uint32_t moc_nhan_ms;
    uint32_t dem_ack;
} NodeSlave_t;

typedef struct {
    NodeSlave_t s1;
    NodeSlave_t s2;
} HeThongCAN_t;

/** @brief Cai dat va khoi dong bo dieu khien TWAI 500 kbps voi canh bao loi bus. */
bool CAN_KhoiTao(void);

/** @brief Doc cac khung CAN trong hang doi RX va cap nhat trang thai Slave 1, Slave 2. */
void CAN_DocGoiNhan(uint32_t cho_ms);

/** @brief Tu phuc hoi khi Bus-Off, phat Ping dinh ky (500 ms) va xet timeout node (1500 ms). */
void CAN_XuLyDinhKy(void);

/** @brief Gui lenh dat van toc (RPM) va co cho phep chay toi Slave 1 hoac Slave 2. */
bool CAN_GuiTocDo(uint8_t node, float rpm, uint8_t bat);

/** @brief Gui bo ba he so PID da nen so nguyen toi Slave 1 hoac Slave 2. */
bool CAN_GuiPID(uint8_t node, float kp, float ki, float kd);

/** @brief Gui lenh chon che do LED PB12 (0 = tat, 1 = sang, 2 = nhay) toi Slave 1. */
bool CAN_GuiLED(uint8_t che_do);

/** @brief Gui goi Ping kiem tra ket noi (0 = broadcast ca hai Slave). */
bool CAN_GuiPing(uint8_t node_dich);

/** @brief Tra ve con tro chi doc toi bang trang thai hien tai cua hai Slave. */
const HeThongCAN_t* CAN_LayTrangThai(void);

/** @brief Tao chuoi ASCII chan doan trang thai va bo dem loi TWAI (CANDIAG,...). */
int  CAN_TaoChanDoan(char *buf, size_t size);

#ifdef __cplusplus
}
#endif

#endif
