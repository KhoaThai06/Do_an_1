/**
 * @file    can_bus.c
 * @brief   Xu ly truyen nhan khung CAN 11-bit, phan hoi ACK, Telemetry 20 Hz va Watchdog 2000 ms.
 */

#include "can_bus.h"
#include "bsp_config.h"
#include "control_loop.h"
#include <string.h>

#if (NODE_SLAVE == 1)
  #define CAN_ID_TOC_DO_NODE    CAN_ID_TOC_DO_1
  #define CAN_ID_PID_NODE       CAN_ID_PID_1
#else
  #define CAN_ID_TOC_DO_NODE    CAN_ID_TOC_DO_2
  #define CAN_ID_PID_NODE       CAN_ID_PID_2
#endif

#define CAN_DLC_TOI_DA          8
#define DLC_PING                2
#define DLC_TOC_DO              5
#define DLC_PID                 6
#define DLC_LED                 1
#define DLC_ACK                 3
#define DLC_TELEM_1             7
#define DLC_TELEM_2             8
#define LENH_CON_PING           0x10
#define LENH_CON_LED            0x05
#define HE_SO_KP_KI             100.0
#define HE_SO_KD                1000.0
#define HE_SO_PWM               10.0

static volatile uint32_t s_moc_nhan_ms  = 0;
static volatile uint8_t  s_online       = 0;
static uint32_t          s_moc_telem_ms = 0;

#if (NODE_SLAVE == 1)
static volatile CheDoLED_t s_che_do_led = LED_NHAY;
static uint32_t            s_moc_led_ms = 0;
#else
#define NHIET_DO_MAC_DINH       25
#define DO_AM_MAC_DINH          60
static volatile int8_t     s_nhiet_do   = NHIET_DO_MAC_DINH;
static volatile uint8_t    s_do_am      = DO_AM_MAC_DINH;
#endif

/** @brief Giai ma so nguyen khong dau 16-bit theo thu tu Little-Endian. */
static uint16_t DocU16LE(const uint8_t *p)
{
    return (uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8);
}

/** @brief Dong goi so nguyen co dau 16-bit theo thu tu Little-Endian. */
static void GhiI16LE(uint8_t *p, int16_t val)
{
    p[0] = (uint8_t)(val & 0xFF);
    p[1] = (uint8_t)((val >> 8) & 0xFF);
}

/** @brief Lam moi moc thoi gian nhan tin va danh dau Master dang ket noi. */
static void DanhDauOnline(void)
{
    s_moc_nhan_ms = BSP_LayMs();
    s_online      = 1;
}

/** @brief Dong goi va dua mot khung CAN Standard 11-bit vao hop thu truyen CAN1. */
static uint8_t GuiKhung(uint32_t id, const uint8_t *data, uint8_t dlc)
{
    CanTxMsg tx;

    if (data == 0 && dlc > 0)
    {
        return 0;
    }

    if (dlc > CAN_DLC_TOI_DA)
    {
        dlc = CAN_DLC_TOI_DA;
    }

    tx.StdId = id;
    tx.ExtId = 0;
    tx.IDE   = CAN_Id_Standard;
    tx.RTR   = CAN_RTR_Data;
    tx.DLC   = dlc;

    if (dlc > 0)
    {
        memcpy(tx.Data, data, dlc);
    }

    if (CAN_Transmit(CAN1, &tx) != CAN_TxStatus_NoMailBox)
    {
        return 1;
    }
    return 0;
}

/** @brief Giai ma mot khung lenh CAN nhan tu Master (Ping, Toc do, PID, LED). */
static void XuLyKhung(const CanRxMsg *rx)
{
    if (rx->IDE != CAN_Id_Standard)
    {
        return;
    }

    switch (rx->StdId)
    {
        case CAN_ID_PING:
            if (rx->DLC >= DLC_PING && rx->Data[0] == MA_PING &&
                (rx->Data[1] == 0 || rx->Data[1] == NODE_SLAVE))
            {
                DanhDauOnline();
                CAN_GuiACK(LENH_CON_PING);
            }
            break;

        case CAN_ID_TOC_DO_NODE:
            if (rx->DLC >= DLC_TOC_DO)
            {
                float rpm = (float)0.0;
                memcpy(&rpm, &rx->Data[0], sizeof(float));
                DanhDauOnline();

                if (rx->Data[4] != 0)
                {
                    VongPID_BatTat(1);
                    VongPID_DatTocDo(rpm);
                }
                else
                {
                    VongPID_BatTat(0);
                }
                CAN_GuiACK((uint8_t)(rx->StdId & 0xFF));
            }
            break;

        case CAN_ID_PID_NODE:
            if (rx->DLC >= DLC_PID)
            {
                float kp = (float)DocU16LE(&rx->Data[0]) / (float)HE_SO_KP_KI;
                float ki = (float)DocU16LE(&rx->Data[2]) / (float)HE_SO_KP_KI;
                float kd = (float)DocU16LE(&rx->Data[4]) / (float)HE_SO_KD;

                VongPID_DatHeSo(kp, ki, kd);
                DanhDauOnline();
                CAN_GuiACK((uint8_t)(rx->StdId & 0xFF));
            }
            break;

#if (NODE_SLAVE == 1)
        case CAN_ID_LED_1:
            if (rx->DLC >= DLC_LED)
            {
                DanhDauOnline();
                if (rx->Data[0] == LED_TAT)
                {
                    s_che_do_led = LED_TAT;
                    GPIO_ResetBits(CONG_LED, CHAN_LED);
                }
                else if (rx->Data[0] == LED_BAT)
                {
                    s_che_do_led = LED_BAT;
                    GPIO_SetBits(CONG_LED, CHAN_LED);
                }
                else
                {
                    s_che_do_led = LED_NHAY;
                }
                CAN_GuiACK(LENH_CON_LED);
            }
            break;
#endif

        default:
            break;
    }
}

#if (NODE_SLAVE == 1)
/** @brief Dao trang thai chan LED PB12 moi 500 ms khi dang o che do nhap nhay. */
static void XuLyNhayLED(uint32_t nay_ms)
{
    if (s_che_do_led != LED_NHAY)
    {
        return;
    }

    if ((nay_ms - s_moc_led_ms) >= CHU_KY_NHAY_LED_MS)
    {
        s_moc_led_ms = nay_ms;
        if (GPIO_ReadOutputDataBit(CONG_LED, CHAN_LED) == 0)
        {
            GPIO_SetBits(CONG_LED, CHAN_LED);
        }
        else
        {
            GPIO_ResetBits(CONG_LED, CHAN_LED);
        }
    }
}
#endif

/** @brief Kich hoat ngat nhan khung tin CAN1 tren hang doi FIFO0. */
void CAN_KhoiTao(void)
{
    CAN_ITConfig(CAN1, CAN_IT_FMP0, ENABLE);
}

/** @brief Rut het khung tin trong FIFO0 va giai ma lenh (goi trong ISR CAN1 RX0). */
void CAN_NgatNhan(void)
{
    CanRxMsg rx;

    while (CAN_MessagePending(CAN1, CAN_FIFO0) > 0)
    {
        CAN_Receive(CAN1, CAN_FIFO0, &rx);
        XuLyKhung(&rx);
    }
}

/** @brief Gui khung ACK (0x210) xac nhan da nhan va thuc thi lenh tu Master. */
uint8_t CAN_GuiACK(uint8_t ma_lenh)
{
    uint8_t goi[DLC_ACK];

    goi[0] = (uint8_t)NODE_SLAVE;
    goi[1] = MA_ACK;
    goi[2] = ma_lenh;

    return GuiKhung(CAN_ID_ACK, goi, DLC_ACK);
}

/** @brief Dong goi va gui ban tin Telemetry cua Slave (0x201 hoac 0x202). */
uint8_t CAN_GuiTelemetry(void)
{
    float   rpm    = VongPID_LayRPM();
    int16_t pwm_10 = (int16_t)(VongPID_LayPWM() * (float)HE_SO_PWM);

#if (NODE_SLAVE == 1)
    {
        uint8_t goi[DLC_TELEM_1];
        memcpy(&goi[0], &rpm, sizeof(float));
        GhiI16LE(&goi[4], pwm_10);
        goi[6] = GPIO_ReadOutputDataBit(CONG_LED, CHAN_LED);
        return GuiKhung(CAN_ID_TELEM_1, goi, DLC_TELEM_1);
    }
#else
    {
        uint8_t goi[DLC_TELEM_2];
        memcpy(&goi[0], &rpm, sizeof(float));
        GhiI16LE(&goi[4], pwm_10);
        goi[6] = (uint8_t)s_nhiet_do;
        goi[7] = s_do_am;
        return GuiKhung(CAN_ID_TELEM_2, goi, DLC_TELEM_2);
    }
#endif
}

/** @brief Chay nen khong chan: gui Telemetry (50 ms), Watchdog (2000 ms) va nhay LED (500 ms). */
void CAN_XuLyDinhKy(void)
{
    uint32_t nay_ms = BSP_LayMs();

    if ((nay_ms - s_moc_telem_ms) >= CHU_KY_TELEM_MS)
    {
        s_moc_telem_ms = nay_ms;
        CAN_GuiTelemetry();
    }

    if (s_online != 0 && ((nay_ms - s_moc_nhan_ms) > TIMEOUT_MASTER_MS))
    {
        s_online = 0;
        VongPID_BatTat(0);
    }

#if (NODE_SLAVE == 1)
    XuLyNhayLED(nay_ms);
#endif
}

/** @brief Kiem tra trang thai ket noi voi Master (1 = online, 0 = offline). */
uint8_t CAN_DangOnline(void)
{
    return s_online;
}

#if (NODE_SLAVE == 2)
/** @brief Cap nhat gia tri nhiet do va do am DHT11 cho ban tin Telemetry 0x202. */
void CAN_CapNhatDHT(int8_t nhiet_do, uint8_t do_am)
{
    s_nhiet_do = nhiet_do;
    s_do_am    = do_am;
}
#endif
