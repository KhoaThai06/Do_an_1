/**
 * @file    wifi_bridge.h
 * @brief   Cau hinh Wi-Fi STA, may chu TCP (cong 5000) va UDP Discovery (cong 5001).
 */

#ifndef __WIFI_BRIDGE_H
#define __WIFI_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Dien SSID va mat khau Wi-Fi cua ban truoc khi nap code */
#define WIFI_SSID           "YOUR_WIFI_SSID"
#define WIFI_PASS           "YOUR_WIFI_PASSWORD"

#define WIFI_CONG_TCP       5000
#define WIFI_CONG_UDP       5001

/** @brief Khoi tao NVS, ket noi Wi-Fi STA va tat che do tiet kiem dien (WIFI_PS_NONE). */
void WiFi_KhoiTao(void);

/** @brief Chay vong lap TCP Server, xu ly lenh, gui TELEM/CANDIAG va phat UDP Discovery. */
void WiFi_ChayServer(void);

#ifdef __cplusplus
}
#endif

#endif
