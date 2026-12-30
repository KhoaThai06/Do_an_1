/**
 * @file    uart_bridge.c
 * @brief   Giai ma tap lenh ASCII tu PC (SPD, PID, LED, STOP, PING) va xuat chuoi TELEM 12 truong.
 */

#include "uart_bridge.h"
#include "can_master.h"
#include "driver/uart.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define CONG_UART           UART_NUM_0
#define BAUD_UART           115200
#define BO_DEM_DRIVER       256
#define BO_DEM_DONG         128
#define BO_DEM_DOC          64
#define BO_DEM_XUAT         160
#define CHO_DOC_UART_MS     10

static char   s_dong[BO_DEM_DONG];
static size_t s_len_dong = 0;

/** @brief Giai ma lenh ASCII (SPD, PID, LED, STOP, PING) an toan da luong bang strtok_r. */
void UART_XuLyLenh(char *dong)
{
    char *luu = NULL;
    char *lenh;

    if (dong == NULL)
    {
        return;
    }

    lenh = strtok_r(dong, ",", &luu);
    if (lenh == NULL)
    {
        return;
    }

    if (strcmp(lenh, "SPD") == 0)
    {
        char *s_node = strtok_r(NULL, ",", &luu);
        char *s_rpm  = strtok_r(NULL, ",", &luu);
        char *s_bat  = strtok_r(NULL, ",", &luu);

        if (s_node != NULL && s_rpm != NULL)
        {
            uint8_t bat = 1;
            if (s_bat != NULL)
            {
                bat = (uint8_t)atoi(s_bat);
            }
            CAN_GuiTocDo((uint8_t)atoi(s_node), strtof(s_rpm, NULL), bat);
        }
    }
    else if (strcmp(lenh, "PID") == 0)
    {
        char *s_node = strtok_r(NULL, ",", &luu);
        char *s_kp   = strtok_r(NULL, ",", &luu);
        char *s_ki   = strtok_r(NULL, ",", &luu);
        char *s_kd   = strtok_r(NULL, ",", &luu);

        if (s_node != NULL && s_kp != NULL && s_ki != NULL && s_kd != NULL)
        {
            CAN_GuiPID((uint8_t)atoi(s_node),
                       strtof(s_kp, NULL), strtof(s_ki, NULL), strtof(s_kd, NULL));
        }
    }
    else if (strcmp(lenh, "LED") == 0)
    {
        char *s_mode = strtok_r(NULL, ",", &luu);
        if (s_mode != NULL)
        {
            CAN_GuiLED((uint8_t)atoi(s_mode));
        }
    }
    else if (strcmp(lenh, "STOP") == 0)
    {
        CAN_GuiTocDo(1, (float)0.0, 0);
        CAN_GuiTocDo(2, (float)0.0, 0);
    }
    else if (strcmp(lenh, "PING") == 0)
    {
        CAN_GuiPing(0);
    }
}

/** @brief Khoi tao ngoai vi UART0 o toc do 115200 bps (8N1). */
void UART_KhoiTao(void)
{
    uart_config_t cfg = {
        .baud_rate  = BAUD_UART,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    uart_driver_install(CONG_UART, BO_DEM_DRIVER * 2, 0, 0, NULL, 0);
    uart_param_config(CONG_UART, &cfg);
}

/** @brief Doc byte tu UART0, ghep thanh dong va chuyen vao bo giai ma lenh. */
void UART_DocLenh(void)
{
    uint8_t buf[BO_DEM_DOC];
    int     n = uart_read_bytes(CONG_UART, buf, sizeof(buf), pdMS_TO_TICKS(CHO_DOC_UART_MS));
    int     i;

    for (i = 0; i < n; i++)
    {
        char c = (char)buf[i];

        if (c == '\n' || c == '\r')
        {
            if (s_len_dong > 0)
            {
                s_dong[s_len_dong] = '\0';
                UART_XuLyLenh(s_dong);
                s_len_dong = 0;
            }
        }
        else if (s_len_dong < (sizeof(s_dong) - 1))
        {
            s_dong[s_len_dong] = c;
            s_len_dong = s_len_dong + 1;
        }
    }
}

/** @brief Dong goi trang thai hai Slave thanh chuoi TELEM 12 truong. */
int UART_TaoTelemetry(char *buf, size_t size)
{
    const HeThongCAN_t *ht;

    if (buf == NULL || size == 0)
    {
        return -1;
    }

    ht = CAN_LayTrangThai();
    return snprintf(buf, size,
                    "TELEM,S1,%u,%.1f,%.1f,%u,S2,%u,%.1f,%.1f,%d,%u\r\n",
                    ht->s1.online, ht->s1.rpm, ht->s1.pwm, ht->s1.led,
                    ht->s2.online, ht->s2.rpm, ht->s2.pwm, (int)ht->s2.nhiet_do, ht->s2.do_am);
}

/** @brief Xuat mot dong du lieu giam sat TELEM ra cong UART0. */
void UART_GuiTelemetry(void)
{
    char buf[BO_DEM_XUAT];
    int  len = UART_TaoTelemetry(buf, sizeof(buf));

    if (len > 0)
    {
        uart_write_bytes(CONG_UART, buf, len);
    }
}

/** @brief Gui mot chuoi van ban bat ky ra cong UART0. */
void UART_GuiChuoi(const char *chuoi)
{
    if (chuoi == NULL)
    {
        return;
    }
    uart_write_bytes(CONG_UART, chuoi, strlen(chuoi));
}
