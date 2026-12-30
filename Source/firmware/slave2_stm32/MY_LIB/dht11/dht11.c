/**
 * @file    dht11.c
 * @brief   Giao tiep 1-Wire doc 5 byte du lieu DHT11 va xac thuc tong kiem tra checksum.
 */

#include "dht11.h"
#include "bsp_config.h"

#define TIM1_PSC_1MHZ       71
#define TIM1_ARR_MAX        0xFFFF
#define KICH_START_MS       18
#define CHO_PHAN_HOI_US     30
#define LAY_MAU_BIT_US      40
#define TIMEOUT_XUNG_US     120
#define SO_BYTE_DHT11       5
#define SO_BIT_DHT11        40
#define SO_BIT_MOI_BYTE     8

/** @brief Chuyen chan PB12 sang che do Output Push-Pull de phat xung khoi dong. */
static void ChanRa(void)
{
    GPIO_InitTypeDef gpio;

    gpio.GPIO_Pin   = CHAN_DHT;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(CONG_DHT, &gpio);
}

/** @brief Chuyen chan PB12 sang che do Input Pull-Up de nhan du lieu tu cam bien. */
static void ChanVao(void)
{
    GPIO_InitTypeDef gpio;

    gpio.GPIO_Pin   = CHAN_DHT;
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(CONG_DHT, &gpio);
}

/** @brief Tao do tre chinh xac theo micro-giay bang thanh ghi dem TIM1. */
static void TreUs(uint16_t us)
{
    TIM_SetCounter(TIM1, 0);
    while (TIM_GetCounter(TIM1) < us)
    {
    }
}

/** @brief Cho chan PB12 dat muc logic mong muon trong gioi han thoi gian max_us. */
static uint8_t ChoMuc(uint8_t muc, uint16_t max_us)
{
    TIM_SetCounter(TIM1, 0);
    while (GPIO_ReadInputDataBit(CONG_DHT, CHAN_DHT) != muc)
    {
        if (TIM_GetCounter(TIM1) >= max_us)
        {
            return 0;
        }
    }
    return 1;
}

/** @brief Khoi tao bo dem TIM1 (1 MHz, 1 us/tick) va chan giao tiep DHT11. */
void DHT11_KhoiTao(void)
{
    TIM_TimeBaseInitTypeDef tb;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1 | RCC_APB2Periph_GPIOB, ENABLE);

    TIM_TimeBaseStructInit(&tb);
    tb.TIM_Prescaler         = TIM1_PSC_1MHZ;
    tb.TIM_CounterMode       = TIM_CounterMode_Up;
    tb.TIM_Period            = TIM1_ARR_MAX;
    tb.TIM_ClockDivision     = TIM_CKD_DIV1;
    tb.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM1, &tb);

    TIM_Cmd(TIM1, ENABLE);
    ChanVao();
}

/** @brief Gui xung danh thuc 18 ms, doc 40 bit du lieu va kiem tra byte checksum. */
uint8_t DHT11_Doc(DHT11_t *kq)
{
    uint8_t buf[SO_BYTE_DHT11];
    uint8_t i;
    uint8_t chi_so_byte;
    uint8_t vi_tri_bit;
    uint8_t tong_kiem;

    if (kq == 0)
    {
        return 0;
    }

    for (i = 0; i < SO_BYTE_DHT11; i++)
    {
        buf[i] = 0;
    }
    kq->hop_le = 0;

    ChanRa();
    GPIO_ResetBits(CONG_DHT, CHAN_DHT);
    BSP_TreMs(KICH_START_MS);

    GPIO_SetBits(CONG_DHT, CHAN_DHT);
    TreUs(CHO_PHAN_HOI_US);
    ChanVao();

    if (ChoMuc(Bit_RESET, TIMEOUT_XUNG_US) == 0) { return 0; }
    if (ChoMuc(Bit_SET,   TIMEOUT_XUNG_US) == 0) { return 0; }
    if (ChoMuc(Bit_RESET, TIMEOUT_XUNG_US) == 0) { return 0; }

    for (i = 0; i < SO_BIT_DHT11; i++)
    {
        if (ChoMuc(Bit_SET, TIMEOUT_XUNG_US) == 0)
        {
            return 0;
        }

        TreUs(LAY_MAU_BIT_US);

        chi_so_byte = (uint8_t)(i / SO_BIT_MOI_BYTE);
        vi_tri_bit  = (uint8_t)((SO_BIT_MOI_BYTE - 1) - (i % SO_BIT_MOI_BYTE));

        if (GPIO_ReadInputDataBit(CONG_DHT, CHAN_DHT) == Bit_SET)
        {
            buf[chi_so_byte] = (uint8_t)(buf[chi_so_byte] | (uint8_t)(1 << vi_tri_bit));
            if (ChoMuc(Bit_RESET, TIMEOUT_XUNG_US) == 0)
            {
                return 0;
            }
        }
    }

    tong_kiem = (uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]);
    if (tong_kiem == buf[4])
    {
        kq->do_am    = buf[0];
        kq->nhiet_do = (int8_t)buf[2];
        kq->hop_le   = 1;
        return 1;
    }

    return 0;
}
