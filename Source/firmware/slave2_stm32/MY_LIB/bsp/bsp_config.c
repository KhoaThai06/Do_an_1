/**
 * @file    bsp_config.c
 * @brief   Cai dat ngoai vi STM32F103 (72 MHz, SysTick 1 kHz, PWM 1 kHz, TIM3 x4, TIM4 50 Hz, CAN 500 kbps).
 */

#include "bsp_config.h"

#define TAN_SO_SYSTICK_HZ       1000
#define TIM2_PSC                71
#define TIM2_ARR                999
#define TIM3_PSC                0
#define TIM3_ARR                0xFFFF
#define TIM3_IC_FILTER          6
#define TIM4_PSC                719
#define TIM4_ARR                1999
#define CAN_PSC_500KBPS         4
#define CAN_LOC_ID_GOC          0x100
#define CAN_LOC_MAT_NA          0x700
#define CAN_LOC_BIT_CHUAN       0x0004
#define CAN_DICH_ID_CHUAN       5

static volatile uint32_t s_he_thong_ms = 0;

/** @brief Khoi tao nhom uu tien ngat NVIC va toan bo ngoai vi tren board. */
void BSP_KhoiTao(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    BSP_KhoiTaoSysTick();
    BSP_KhoiTaoGPIO();
    BSP_KhoiTaoPWM();
    BSP_KhoiTaoEncoder();
    BSP_KhoiTaoTIM4();
    BSP_KhoiTaoCAN();
}

/** @brief Cau hinh SysTick tao nhip thoi gian 1 ms (1 kHz) tu xung loi 72 MHz. */
void BSP_KhoiTaoSysTick(void)
{
    SystemCoreClockUpdate();
    if (SysTick_Config(SystemCoreClock / TAN_SO_SYSTICK_HZ) != 0)
    {
        BSP_BaoLoi();
    }
}

/** @brief Tang bo dem mili-giay he thong trong ngat SysTick. */
void BSP_TangMs(void)
{
    s_he_thong_ms = s_he_thong_ms + 1;
}

/** @brief Doc moc thoi gian he thong hien tai (don vi: ms). */
uint32_t BSP_LayMs(void)
{
    return s_he_thong_ms;
}

/** @brief Tao do tre cho theo mili-giay dua tren SysTick. */
void BSP_TreMs(uint32_t ms)
{
    uint32_t bat_dau = BSP_LayMs();
    while ((BSP_LayMs() - bat_dau) < ms)
    {
    }
}

/** @brief Cau hinh chan dieu khien chieu L298N, giu SWD va khoi tao PB12 theo tung Slave. */
void BSP_KhoiTaoGPIO(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

    GPIO_ResetBits(CONG_IN_A, CHAN_IN_A);
    GPIO_ResetBits(CONG_IN_B, CHAN_IN_B);

    gpio.GPIO_Pin   = CHAN_IN_A | CHAN_IN_B;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &gpio);

#if (NODE_SLAVE == 1)
    GPIO_ResetBits(CONG_LED, CHAN_LED);
    gpio.GPIO_Pin   = CHAN_LED;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(CONG_LED, &gpio);
#else
    gpio.GPIO_Pin   = CHAN_DHT;
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(CONG_DHT, &gpio);
#endif
}

/** @brief Cau hinh TIM2_CH1 (PA0) phat xung PWM 1 kHz voi do phan giai 1000 muc. */
void BSP_KhoiTaoPWM(void)
{
    GPIO_InitTypeDef        gpio;
    TIM_TimeBaseInitTypeDef tb;
    TIM_OCInitTypeDef       oc;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    gpio.GPIO_Pin   = CHAN_PWM;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(CONG_PWM, &gpio);

    TIM_TimeBaseStructInit(&tb);
    tb.TIM_Prescaler     = TIM2_PSC;
    tb.TIM_CounterMode   = TIM_CounterMode_Up;
    tb.TIM_Period        = TIM2_ARR;
    tb.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM2, &tb);

    TIM_OCStructInit(&oc);
    oc.TIM_OCMode      = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse       = 0;
    oc.TIM_OCPolarity  = TIM_OCPolarity_High;
    TIM_OC1Init(TIM2, &oc);

    TIM_OC1PreloadConfig(TIM2, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM2, ENABLE);
    TIM_Cmd(TIM2, ENABLE);
}

/** @brief Cau hinh TIM3 (PA6/PA7) doc Encoder che do x4 (TI12) voi loc nhieu so ICFilter = 6. */
void BSP_KhoiTaoEncoder(void)
{
    GPIO_InitTypeDef        gpio;
    TIM_TimeBaseInitTypeDef tb;
    TIM_ICInitTypeDef       ic;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    gpio.GPIO_Pin  = CHAN_ENC_A | CHAN_ENC_B;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CONG_ENC, &gpio);

    TIM_TimeBaseStructInit(&tb);
    tb.TIM_Prescaler     = TIM3_PSC;
    tb.TIM_CounterMode   = TIM_CounterMode_Up;
    tb.TIM_Period        = TIM3_ARR;
    tb.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM3, &tb);

    TIM_EncoderInterfaceConfig(TIM3, TIM_EncoderMode_TI12, TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);

    TIM_ICStructInit(&ic);
    ic.TIM_ICFilter = TIM3_IC_FILTER;
    ic.TIM_Channel  = TIM_Channel_1;
    TIM_ICInit(TIM3, &ic);

    ic.TIM_Channel  = TIM_Channel_2;
    TIM_ICInit(TIM3, &ic);

    TIM_SetCounter(TIM3, 0);
    TIM_Cmd(TIM3, ENABLE);
}

/** @brief Cau hinh TIM4 tao ngat chu ky 20 ms (50 Hz) o muc uu tien NVIC = 2. */
void BSP_KhoiTaoTIM4(void)
{
    TIM_TimeBaseInitTypeDef tb;
    NVIC_InitTypeDef        nvic;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);

    TIM_TimeBaseStructInit(&tb);
    tb.TIM_Prescaler     = TIM4_PSC;
    tb.TIM_CounterMode   = TIM_CounterMode_Up;
    tb.TIM_Period        = TIM4_ARR;
    tb.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInit(TIM4, &tb);

    TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
    TIM_ITConfig(TIM4, TIM_IT_Update, ENABLE);

    nvic.NVIC_IRQChannel                   = TIM4_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 2;
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
}

/** @brief Cau hinh CAN1 500 kbps (diem mau 72.2%), tu hoi Bus-Off va loc ID 0x100..0x1FF. */
void BSP_KhoiTaoCAN(void)
{
    GPIO_InitTypeDef      gpio;
    CAN_InitTypeDef       can;
    CAN_FilterInitTypeDef loc;
    NVIC_InitTypeDef      nvic;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    gpio.GPIO_Pin  = CHAN_CAN_RX;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CONG_CAN, &gpio);

    gpio.GPIO_Pin   = CHAN_CAN_TX;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(CONG_CAN, &gpio);

    CAN_DeInit(CAN1);
    CAN_StructInit(&can);
    can.CAN_TTCM      = DISABLE;
    can.CAN_ABOM      = ENABLE;
    can.CAN_AWUM      = DISABLE;
    can.CAN_NART      = DISABLE;
    can.CAN_RFLM      = DISABLE;
    can.CAN_TXFP      = DISABLE;
    can.CAN_Mode      = CAN_Mode_Normal;
    can.CAN_SJW       = CAN_SJW_1tq;
    can.CAN_BS1       = CAN_BS1_12tq;
    can.CAN_BS2       = CAN_BS2_5tq;
    can.CAN_Prescaler = CAN_PSC_500KBPS;

    if (CAN_Init(CAN1, &can) != CAN_InitStatus_Success)
    {
        BSP_BaoLoi();
    }

    loc.CAN_FilterNumber         = 0;
    loc.CAN_FilterMode           = CAN_FilterMode_IdMask;
    loc.CAN_FilterScale          = CAN_FilterScale_32bit;
    loc.CAN_FilterIdHigh         = (uint16_t)(CAN_LOC_ID_GOC << CAN_DICH_ID_CHUAN);
    loc.CAN_FilterIdLow          = 0;
    loc.CAN_FilterMaskIdHigh     = (uint16_t)(CAN_LOC_MAT_NA << CAN_DICH_ID_CHUAN);
    loc.CAN_FilterMaskIdLow      = CAN_LOC_BIT_CHUAN;
    loc.CAN_FilterFIFOAssignment = CAN_Filter_FIFO0;
    loc.CAN_FilterActivation     = ENABLE;
    CAN_FilterInit(&loc);

    nvic.NVIC_IRQChannel                   = USB_LP_CAN1_RX0_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
}

/** @brief Khoa toan bo ngat va dung CPU khi khoi tao phan cung that bai. */
void BSP_BaoLoi(void)
{
    __disable_irq();
    while (1)
    {
    }
}
