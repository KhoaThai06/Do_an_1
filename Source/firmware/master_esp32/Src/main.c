/**
 * @file    main.c
 * @brief   Chuong trinh chinh ESP32 Master: khoi tao ngoai vi va tao 3 Task FreeRTOS song song.
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "can_master.h"
#include "uart_bridge.h"
#include "wifi_bridge.h"

#define STACK_TASK_CHUAN        4096
#define STACK_TASK_WIFI         6144
#define UU_TIEN_CAN             10
#define UU_TIEN_UART            5
#define UU_TIEN_WIFI            5
#define CHO_DOC_CAN_MS          20
#define CHU_KY_XUAT_UART        2

/** @brief Tac vu uu tien cao (muc 10): doc khung CAN, gui Ping 500 ms va phuc hoi Bus-Off. */
static void Task_CAN(void *arg)
{
    (void)arg;
    while (1)
    {
        CAN_DocGoiNhan(CHO_DOC_CAN_MS);
        CAN_XuLyDinhKy();
    }
}

/** @brief Tac vu cau noi UART0 (muc 5): nhan lenh ASCII va xuat TELEM moi 20 ms (50 Hz). */
static void Task_UART(void *arg)
{
    uint32_t dem = 0;

    (void)arg;
    while (1)
    {
        UART_DocLenh();

        dem = dem + 1;
        if (dem >= CHU_KY_XUAT_UART)
        {
            dem = 0;
            UART_GuiTelemetry();
        }
    }
}

/** @brief Tac vu may chu Wi-Fi (muc 5): quan ly ket noi TCP :5000 va UDP Discovery :5001. */
static void Task_WiFi(void *arg)
{
    (void)arg;
    WiFi_ChayServer();
}

/** @brief Diem vao ung dung ESP-IDF: khoi tao UART0, CAN TWAI, Wi-Fi va bat 3 Task FreeRTOS. */
void app_main(void)
{
    UART_KhoiTao();
    CAN_KhoiTao();
    WiFi_KhoiTao();

    xTaskCreate(Task_CAN,  "task_can",  STACK_TASK_CHUAN, NULL, UU_TIEN_CAN,  NULL);
    xTaskCreate(Task_UART, "task_uart", STACK_TASK_CHUAN, NULL, UU_TIEN_UART, NULL);
    xTaskCreate(Task_WiFi, "task_wifi", STACK_TASK_WIFI,  NULL, UU_TIEN_WIFI, NULL);
}
