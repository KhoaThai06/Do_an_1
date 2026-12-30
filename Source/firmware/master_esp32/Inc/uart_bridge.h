/**
 * @file    uart_bridge.h
 * @brief   Bo giai ma lenh ASCII dung chung va cau noi UART0 (115200 bps).
 */

#ifndef __UART_BRIDGE_H
#define __UART_BRIDGE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Khoi tao ngoai vi UART0 o toc do 115200 bps (8N1). */
void UART_KhoiTao(void);

/** @brief Doc byte tu UART0, ghep thanh dong va chuyen vao bo giai ma lenh. */
void UART_DocLenh(void);

/** @brief Xuat mot dong du lieu giam sat TELEM ra cong UART0. */
void UART_GuiTelemetry(void);

/** @brief Giai ma lenh ASCII (SPD, PID, LED, STOP, PING) an toan da luong bang strtok_r. */
void UART_XuLyLenh(char *dong);

/** @brief Dong goi trang thai hai Slave thanh chuoi TELEM 12 truong. */
int  UART_TaoTelemetry(char *buf, size_t size);

/** @brief Gui mot chuoi van ban bat ky ra cong UART0. */
void UART_GuiChuoi(const char *chuoi);

#ifdef __cplusplus
}
#endif

#endif
