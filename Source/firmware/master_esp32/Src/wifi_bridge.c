/**
 * @file    wifi_bridge.c
 * @brief   May chu Wi-Fi TCP :5000 (TELEM 50 Hz, CANDIAG 1 Hz, select 5 ms) va UDP :5001 (2 s).
 */

#include "wifi_bridge.h"
#include "uart_bridge.h"
#include "can_master.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "lwip/sockets.h"
#include "lwip/inet.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define US_SANG_MS              1000
#define CHO_WIFI_MS             200
#define CHO_SELECT_US           5000
#define CHU_KY_TELEM_MS         20
#define CHU_KY_DIAG_MS          1000
#define CHU_KY_UDP_MS           2000
#define BO_DEM_NHAN             128
#define BO_DEM_DONG             128
#define BO_DEM_XUAT             160
#define DO_DAI_IP               16
#define DO_DAI_BAO_IP           48
#define DO_DAI_GOI_UDP          64
#define SO_CLIENT_CHO           1

static const char *TAG = "WIFI_BRIDGE";

static volatile bool s_co_ip              = false;
static char          s_ip[DO_DAI_IP]      = "0.0.0.0";

/** @brief Doc thoi gian he thong hien tai tinh bang mili-giay. */
static uint32_t LayMs(void)
{
    return (uint32_t)(esp_timer_get_time() / US_SANG_MS);
}

/** @brief Dong an toan socket TCP cua client va dua descriptor ve -1. */
static void DongClient(int *sock)
{
    if (*sock >= 0)
    {
        close(*sock);
        *sock = -1;
    }
}

/** @brief Xu ly su kien ket noi, mat mang va cap phat IP cua giao dien Wi-Fi STA. */
static void XuLySuKien(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;

    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START)
    {
        esp_wifi_connect();
    }
    else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED)
    {
        s_co_ip = false;
        ESP_LOGW(TAG, "Mat ket noi Wi-Fi, dang thu ket noi lai...");
        esp_wifi_connect();
    }
    else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP)
    {
        ip_event_got_ip_t *ev = (ip_event_got_ip_t *)data;
        char               msg[DO_DAI_BAO_IP];

        snprintf(s_ip, sizeof(s_ip), IPSTR, IP2STR(&ev->ip_info.ip));
        s_co_ip = true;

        ESP_LOGI(TAG, "Da ket noi Wi-Fi '%s' | IP: %s | TCP Port: %d", WIFI_SSID, s_ip, WIFI_CONG_TCP);
        snprintf(msg, sizeof(msg), "WIFI,IP,%s,%d\r\n", s_ip, WIFI_CONG_TCP);
        UART_GuiChuoi(msg);
    }
}

/** @brief Tao va mo socket TCP lang nghe ket noi tai cong 5000. */
static int TaoSocketTCP(void)
{
    struct sockaddr_in addr;
    int                sock;
    int                bat = 1;

    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (sock < 0)
    {
        ESP_LOGE(TAG, "Khong tao duoc socket TCP nghe");
        return -1;
    }

    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &bat, sizeof(bat));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons(WIFI_CONG_TCP);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) != 0 ||
        listen(sock, SO_CLIENT_CHO) != 0)
    {
        ESP_LOGE(TAG, "Loi bind/listen socket TCP cong %d", WIFI_CONG_TCP);
        close(sock);
        return -1;
    }

    return sock;
}

/** @brief Tao socket UDP cho phep phat goi quang ba broadcast tren mang LAN. */
static int TaoSocketUDP(void)
{
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    int bat  = 1;

    if (sock < 0)
    {
        ESP_LOGW(TAG, "Khong tao duoc socket UDP Discovery");
        return -1;
    }

    setsockopt(sock, SOL_SOCKET, SO_BROADCAST, &bat, sizeof(bat));
    return sock;
}

/** @brief Phat goi UDP broadcast thong bao dia chi IP va cong TCP cua ESP32 len cong 5001. */
static void PhatUDP(int sock_udp)
{
    struct sockaddr_in dst;
    char               goi[DO_DAI_GOI_UDP];
    int                len;

    if (sock_udp < 0)
    {
        return;
    }

    len = snprintf(goi, sizeof(goi), "ESP32_DOAN1,%s,%d", s_ip, WIFI_CONG_TCP);
    if (len <= 0)
    {
        return;
    }

    memset(&dst, 0, sizeof(dst));
    dst.sin_family      = AF_INET;
    dst.sin_port        = htons(WIFI_CONG_UDP);
    dst.sin_addr.s_addr = htonl(INADDR_BROADCAST);

    sendto(sock_udp, goi, (size_t)len, 0, (struct sockaddr *)&dst, sizeof(dst));
}

/** @brief Chap nhan ket noi TCP tu PC Dashboard va bat TCP_NODELAY giam do tre. */
static void NhanClientMoi(int sock_nghe, int *sock_khach, size_t *len_dong)
{
    struct sockaddr_in addr;
    socklen_t          addr_len = sizeof(addr);
    int                moi      = accept(sock_nghe, (struct sockaddr *)&addr, &addr_len);

    if (moi >= 0)
    {
        int nodelay = 1;

        DongClient(sock_khach);
        *sock_khach = moi;
        *len_dong   = 0;

        setsockopt(*sock_khach, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof(nodelay));
        ESP_LOGI(TAG, "PC Dashboard da ket noi qua Wi-Fi");
    }
}

/** @brief Nhan du lieu TCP tu PC, tach tung dong lenh va chuyen vao bo giai ma chung. */
static bool NhanDuLieuTCP(int sock_khach, char *buf_dong, size_t *len_dong)
{
    char rx[BO_DEM_NHAN];
    int  n = recv(sock_khach, rx, sizeof(rx), 0);
    int  i;

    if (n <= 0)
    {
        return false;
    }

    for (i = 0; i < n; i++)
    {
        char c = rx[i];

        if (c == '\n' || c == '\r')
        {
            if (*len_dong > 0)
            {
                buf_dong[*len_dong] = '\0';
                UART_XuLyLenh(buf_dong);
                *len_dong = 0;
            }
        }
        else if (*len_dong < (BO_DEM_DONG - 1))
        {
            buf_dong[*len_dong] = c;
            *len_dong = *len_dong + 1;
        }
    }

    return true;
}

/** @brief Gui mot dong du lieu giam sat TELEM qua socket TCP toi PC Dashboard. */
static bool GuiTelemetryTCP(int sock_khach)
{
    char buf[BO_DEM_XUAT];
    int  len = UART_TaoTelemetry(buf, sizeof(buf));

    if (len <= 0)
    {
        return true;
    }
    return (send(sock_khach, buf, (size_t)len, 0) >= 0);
}

/** @brief Gui mot dong chan doan CAN (CANDIAG) qua TCP va dong client neu gui loi. */
static void GuiChanDoanTCP(int *sock_khach)
{
    char buf[BO_DEM_XUAT];
    int  len = CAN_TaoChanDoan(buf, sizeof(buf));

    if (len > 0 && send(*sock_khach, buf, (size_t)len, 0) < 0)
    {
        DongClient(sock_khach);
    }
}

/** @brief Dieu phoi gui dinh ky khong chan: TELEM (20 ms), CANDIAG (1000 ms) va UDP (2000 ms). */
static void XuLyGuiDinhKy(int *sock_khach, int sock_udp,
                          uint32_t *moc_telem, uint32_t *moc_diag, uint32_t *moc_udp)
{
    uint32_t nay_ms = LayMs();

    if (*sock_khach >= 0 && ((nay_ms - *moc_telem) >= CHU_KY_TELEM_MS))
    {
        if ((nay_ms - *moc_telem) > (CHU_KY_TELEM_MS * 5))
        {
            *moc_telem = nay_ms;
        }
        else
        {
            *moc_telem = *moc_telem + CHU_KY_TELEM_MS;
        }

        if (GuiTelemetryTCP(*sock_khach) == false)
        {
            DongClient(sock_khach);
        }
    }

    if (*sock_khach >= 0 && ((nay_ms - *moc_diag) >= CHU_KY_DIAG_MS))
    {
        *moc_diag = nay_ms;
        GuiChanDoanTCP(sock_khach);
    }

    if ((nay_ms - *moc_udp) >= CHU_KY_UDP_MS)
    {
        *moc_udp = nay_ms;
        PhatUDP(sock_udp);
    }
}

/** @brief Khoi tao NVS, ket noi Wi-Fi STA va tat che do tiet kiem dien (WIFI_PS_NONE). */
void WiFi_KhoiTao(void)
{
    esp_err_t          err;
    wifi_init_config_t init_cfg = WIFI_INIT_CONFIG_DEFAULT();
    wifi_config_t      wifi_cfg;

    err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    ESP_ERROR_CHECK(esp_wifi_init(&init_cfg));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &XuLySuKien, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &XuLySuKien, NULL, NULL));

    memset(&wifi_cfg, 0, sizeof(wifi_cfg));
    strncpy((char *)wifi_cfg.sta.ssid, WIFI_SSID, sizeof(wifi_cfg.sta.ssid) - 1);
    strncpy((char *)wifi_cfg.sta.password, WIFI_PASS, sizeof(wifi_cfg.sta.password) - 1);
    wifi_cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi_cfg.sta.pmf_cfg.capable    = true;
    wifi_cfg.sta.pmf_cfg.required   = false;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_cfg));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
}

/** @brief Chay vong lap TCP Server voi select() 5 ms, nhan lenh va phat du lieu dinh ky. */
void WiFi_ChayServer(void)
{
    while (1)
    {
        int      sock_nghe;
        int      sock_udp;
        int      sock_khach = -1;
        char     buf_dong[BO_DEM_DONG];
        size_t   len_dong = 0;
        uint32_t moc_telem;
        uint32_t moc_diag;
        uint32_t moc_udp;

        while (s_co_ip == false)
        {
            vTaskDelay(pdMS_TO_TICKS(CHO_WIFI_MS));
        }

        sock_nghe = TaoSocketTCP();
        if (sock_nghe < 0)
        {
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        sock_udp = TaoSocketUDP();
        PhatUDP(sock_udp);

        moc_telem = LayMs();
        moc_diag  = moc_telem;
        moc_udp   = moc_telem;

        ESP_LOGI(TAG, "TCP Server san sang tai %s:%d", s_ip, WIFI_CONG_TCP);

        while (s_co_ip)
        {
            fd_set         tap_doc;
            struct timeval tv;
            int            max_fd = sock_nghe;
            int            kq;

            FD_ZERO(&tap_doc);
            FD_SET(sock_nghe, &tap_doc);
            if (sock_khach >= 0)
            {
                FD_SET(sock_khach, &tap_doc);
                if (sock_khach > max_fd)
                {
                    max_fd = sock_khach;
                }
            }

            tv.tv_sec  = 0;
            tv.tv_usec = CHO_SELECT_US;
            kq = select(max_fd + 1, &tap_doc, NULL, NULL, &tv);

            if (kq > 0 && FD_ISSET(sock_nghe, &tap_doc))
            {
                NhanClientMoi(sock_nghe, &sock_khach, &len_dong);
            }

            if (sock_khach >= 0 && kq > 0 && FD_ISSET(sock_khach, &tap_doc))
            {
                if (NhanDuLieuTCP(sock_khach, buf_dong, &len_dong) == false)
                {
                    ESP_LOGI(TAG, "PC Dashboard da ngat ket noi Wi-Fi");
                    DongClient(&sock_khach);
                }
            }

            XuLyGuiDinhKy(&sock_khach, sock_udp, &moc_telem, &moc_diag, &moc_udp);
        }

        DongClient(&sock_khach);
        close(sock_nghe);
        if (sock_udp >= 0)
        {
            close(sock_udp);
        }
    }
}
