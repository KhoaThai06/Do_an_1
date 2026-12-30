/**
 * @file    can_master.c
 * @brief   Cai dat ESP32 TWAI 500 kbps, co che Ping/ACK, phuc hoi Bus-Off va xuat CANDIAG.
 */

#include "can_master.h"
#include "driver/twai.h"
#include "esp_timer.h"
#include "esp_log.h"
#include <stdio.h>
#include <string.h>

#define HANG_DOI_TX             16
#define HANG_DOI_RX             32
#define CHO_GUI_CAN_MS          10
#define US_SANG_MS              1000
#define NODE_1                  1
#define NODE_2                  2
#define DLC_TELEM_1             7
#define DLC_TELEM_2             8
#define DLC_ACK                 3
#define DLC_TOC_DO              5
#define DLC_PID                 6
#define DLC_LED                 1
#define DLC_PING                2
#define HE_SO_KP_KI             100.0
#define HE_SO_KD                1000.0
#define HE_SO_PWM               10.0

static const char *TAG = "CAN_MASTER";

static HeThongCAN_t s_he_thong    = {0};
static uint32_t     s_moc_ping_ms = 0;
static uint32_t     s_tx_ok       = 0;
static uint32_t     s_tx_err      = 0;
static uint32_t     s_rx_ok       = 0;
static uint32_t     s_id_cuoi     = 0;

/** @brief Doc thoi gian hoat dong cua ESP32 tinh bang mili-giay. */
static uint32_t LayMs(void)
{
    return (uint32_t)(esp_timer_get_time() / US_SANG_MS);
}

/** @brief Tra ve con tro cau truc trang thai cua Slave theo ma node (1 hoac 2). */
static NodeSlave_t* LayNode(uint8_t node)
{
    if (node == NODE_1) { return &s_he_thong.s1; }
    if (node == NODE_2) { return &s_he_thong.s2; }
    return NULL;
}

/** @brief Ghi so nguyen khong dau 16-bit vao mang byte theo thu tu Little-Endian. */
static void GhiU16LE(uint8_t *p, uint16_t val)
{
    p[0] = (uint8_t)(val & 0xFF);
    p[1] = (uint8_t)((val >> 8) & 0xFF);
}

/** @brief Doc so nguyen co dau 16-bit tu mang byte theo thu tu Little-Endian. */
static int16_t DocI16LE(const uint8_t *p)
{
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

/** @brief Nhan he so thuc duong voi ty le va chuyen thanh so nguyen 16-bit. */
static uint16_t MaHoaHeSo(float val, float ty_le)
{
    if (val > (float)0.0)
    {
        return (uint16_t)(val * ty_le);
    }
    return 0;
}

/** @brief Giai ma phan du lieu chung (RPM, PWM %, co online) cua khung 0x201 va 0x202. */
static void CapNhatChung(NodeSlave_t *n, const uint8_t *data, uint32_t nay_ms)
{
    float rpm = (float)0.0;
    memcpy(&rpm, &data[0], sizeof(float));

    n->rpm         = rpm;
    n->pwm         = (float)DocI16LE(&data[4]) / (float)HE_SO_PWM;
    n->online      = 1;
    n->moc_nhan_ms = nay_ms;
}

/** @brief Chuyen trang thai node ve offline neu qua 1500 ms khong nhan duoc phan hoi. */
static void KiemTraTimeout(NodeSlave_t *n, const char *ten, uint32_t nay_ms)
{
    if (n->online != 0 && ((nay_ms - n->moc_nhan_ms) > TIMEOUT_NODE_MS))
    {
        n->online = 0;
        ESP_LOGW(TAG, "%s mat ket noi (offline)", ten);
    }
}

/** @brief Truyen mot khung CAN Standard 11-bit qua driver TWAI va cap nhat bo dem thong ke. */
static bool GuiKhung(uint32_t id, const uint8_t *data, uint8_t dlc)
{
    twai_message_t tx;

    memset(&tx, 0, sizeof(tx));
    tx.identifier       = id;
    tx.data_length_code = dlc;

    if (data != NULL && dlc > 0)
    {
        memcpy(tx.data, data, dlc);
    }

    if (twai_transmit(&tx, pdMS_TO_TICKS(CHO_GUI_CAN_MS)) == ESP_OK)
    {
        s_tx_ok = s_tx_ok + 1;
        return true;
    }
    s_tx_err = s_tx_err + 1;
    return false;
}

/** @brief Cai dat va khoi dong bo dieu khien TWAI 500 kbps voi canh bao loi bus. */
bool CAN_KhoiTao(void)
{
    twai_general_config_t chung  = TWAI_GENERAL_CONFIG_DEFAULT(CAN_CHAN_TX, CAN_CHAN_RX, TWAI_MODE_NORMAL);
    twai_timing_config_t  toc_do = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t  bo_loc = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    chung.tx_queue_len   = HANG_DOI_TX;
    chung.rx_queue_len   = HANG_DOI_RX;
    chung.alerts_enabled = TWAI_ALERT_BUS_OFF | TWAI_ALERT_BUS_RECOVERED | TWAI_ALERT_ERR_PASS;

    if (twai_driver_install(&chung, &toc_do, &bo_loc) != ESP_OK)
    {
        ESP_LOGE(TAG, "Loi cai dat driver TWAI");
        return false;
    }
    if (twai_start() != ESP_OK)
    {
        ESP_LOGE(TAG, "Loi khoi dong TWAI");
        return false;
    }

    ESP_LOGI(TAG, "TWAI Master da chay @ 500 kbps (TX=GPIO4, RX=GPIO5)");
    return true;
}

/** @brief Gui lenh dat van toc (RPM) va co cho phep chay toi Slave 1 hoac Slave 2. */
bool CAN_GuiTocDo(uint8_t node, float rpm, uint8_t bat)
{
    uint32_t id = 0;
    uint8_t  goi[DLC_TOC_DO];

    if (node == NODE_1) { id = CAN_ID_TOC_DO_1; }
    else if (node == NODE_2) { id = CAN_ID_TOC_DO_2; }
    else { return false; }

    memcpy(&goi[0], &rpm, sizeof(float));
    goi[4] = (bat != 0) ? 1 : 0;

    return GuiKhung(id, goi, DLC_TOC_DO);
}

/** @brief Gui bo ba he so PID da nen so nguyen toi Slave 1 hoac Slave 2. */
bool CAN_GuiPID(uint8_t node, float kp, float ki, float kd)
{
    uint32_t id = 0;
    uint8_t  goi[DLC_PID];

    if (node == NODE_1) { id = CAN_ID_PID_1; }
    else if (node == NODE_2) { id = CAN_ID_PID_2; }
    else { return false; }

    GhiU16LE(&goi[0], MaHoaHeSo(kp, (float)HE_SO_KP_KI));
    GhiU16LE(&goi[2], MaHoaHeSo(ki, (float)HE_SO_KP_KI));
    GhiU16LE(&goi[4], MaHoaHeSo(kd, (float)HE_SO_KD));

    return GuiKhung(id, goi, DLC_PID);
}

/** @brief Gui lenh chon che do LED PB12 (0 = tat, 1 = sang, 2 = nhay) toi Slave 1. */
bool CAN_GuiLED(uint8_t che_do)
{
    uint8_t goi[DLC_LED];
    goi[0] = che_do;
    return GuiKhung(CAN_ID_LED_1, goi, DLC_LED);
}

/** @brief Gui goi Ping kiem tra ket noi (0 = broadcast ca hai Slave). */
bool CAN_GuiPing(uint8_t node_dich)
{
    uint8_t goi[DLC_PING];
    goi[0] = MA_PING;
    goi[1] = node_dich;
    return GuiKhung(CAN_ID_PING, goi, DLC_PING);
}

/** @brief Doc cac khung CAN trong hang doi RX va cap nhat trang thai Slave 1, Slave 2. */
void CAN_DocGoiNhan(uint32_t cho_ms)
{
    twai_message_t rx;
    uint32_t       nay_ms;

    while (twai_receive(&rx, pdMS_TO_TICKS(cho_ms)) == ESP_OK)
    {
        if (rx.extd != 0 || rx.rtr != 0)
        {
            continue;
        }

        nay_ms    = LayMs();
        s_rx_ok   = s_rx_ok + 1;
        s_id_cuoi = rx.identifier;

        switch (rx.identifier)
        {
            case CAN_ID_TELEM_1:
                if (rx.data_length_code >= DLC_TELEM_1)
                {
                    CapNhatChung(&s_he_thong.s1, rx.data, nay_ms);
                    s_he_thong.s1.led = rx.data[6];
                }
                break;

            case CAN_ID_TELEM_2:
                if (rx.data_length_code >= DLC_TELEM_2)
                {
                    CapNhatChung(&s_he_thong.s2, rx.data, nay_ms);
                    s_he_thong.s2.nhiet_do = (int8_t)rx.data[6];
                    s_he_thong.s2.do_am    = rx.data[7];
                }
                break;

            case CAN_ID_ACK:
                if (rx.data_length_code >= DLC_ACK && rx.data[1] == MA_ACK)
                {
                    NodeSlave_t *n = LayNode(rx.data[0]);
                    if (n != NULL)
                    {
                        n->online      = 1;
                        n->moc_nhan_ms = nay_ms;
                        n->dem_ack     = n->dem_ack + 1;
                    }
                }
                break;

            default:
                break;
        }
    }
}

/** @brief Tu phuc hoi khi Bus-Off, phat Ping dinh ky (500 ms) va xet timeout node (1500 ms). */
void CAN_XuLyDinhKy(void)
{
    uint32_t nay_ms   = LayMs();
    uint32_t canh_bao = 0;

    if (twai_read_alerts(&canh_bao, 0) == ESP_OK)
    {
        if ((canh_bao & TWAI_ALERT_BUS_OFF) != 0)
        {
            ESP_LOGW(TAG, "Phat hien Bus-Off, dang khoi phuc duong truyen");
            twai_initiate_recovery();
        }
        else if ((canh_bao & TWAI_ALERT_BUS_RECOVERED) != 0)
        {
            twai_start();
            ESP_LOGI(TAG, "Da khoi phuc CAN Bus thanh cong");
        }
    }

    if ((nay_ms - s_moc_ping_ms) >= CHU_KY_PING_MS)
    {
        s_moc_ping_ms = nay_ms;
        CAN_GuiPing(0);
    }

    KiemTraTimeout(&s_he_thong.s1, "Slave 1", nay_ms);
    KiemTraTimeout(&s_he_thong.s2, "Slave 2", nay_ms);
}

/** @brief Tra ve con tro chi doc toi bang trang thai hien tai cua hai Slave. */
const HeThongCAN_t* CAN_LayTrangThai(void)
{
    return &s_he_thong;
}

/** @brief Tao chuoi ASCII chan doan trang thai va bo dem loi TWAI (CANDIAG,...). */
int CAN_TaoChanDoan(char *buf, size_t size)
{
    twai_status_info_t st;
    const char        *ten_st = "UNK";

    if (buf == NULL || size == 0)
    {
        return -1;
    }

    memset(&st, 0, sizeof(st));
    if (twai_get_status_info(&st) != ESP_OK)
    {
        return snprintf(buf, size, "CANDIAG,state=NO_DRV\r\n");
    }

    if (st.state == TWAI_STATE_STOPPED)         { ten_st = "STOP"; }
    else if (st.state == TWAI_STATE_RUNNING)    { ten_st = "RUN"; }
    else if (st.state == TWAI_STATE_BUS_OFF)    { ten_st = "BUS_OFF"; }
    else if (st.state == TWAI_STATE_RECOVERING) { ten_st = "RECOV"; }

    return snprintf(
        buf, size,
        "CANDIAG,state=%s,tec=%lu,rec=%lu,berr=%lu,tx_fail=%lu,tx_ok=%lu,tx_err=%lu,rx=%lu,last=0x%lX\r\n",
        ten_st,
        (unsigned long)st.tx_error_counter,
        (unsigned long)st.rx_error_counter,
        (unsigned long)st.bus_error_count,
        (unsigned long)st.tx_failed_count,
        (unsigned long)s_tx_ok,
        (unsigned long)s_tx_err,
        (unsigned long)s_rx_ok,
        (unsigned long)s_id_cuoi
    );
}
