/**
 * @file    motor.c
 * @brief   Cai dat dieu khien chieu quay va cap nhat thanh ghi PWM cho L298N.
 */

#include "motor.h"

#define ARR_MAC_DINH        999
#define DUTY_TOI_DA         100
#define DUTY_TOI_DA_F       100.0
#define NGUONG_DUNG_PWM     0.05

/** @brief Ghi gia tri so sanh CCR vao kenh Timer PWM tuong ung. */
static void GhiCCR(TIM_TypeDef *timer, uint16_t kenh, uint16_t ccr)
{
    switch (kenh)
    {
        case TIM_Channel_1: TIM_SetCompare1(timer, ccr); break;
        case TIM_Channel_2: TIM_SetCompare2(timer, ccr); break;
        case TIM_Channel_3: TIM_SetCompare3(timer, ccr); break;
        case TIM_Channel_4: TIM_SetCompare4(timer, ccr); break;
        default: break;
    }
}

/** @brief Gioi han bien do PWM duong trong [0, 100] va chuyen sang so nguyen 8-bit. */
static uint8_t TinhDuty(float bien_do)
{
    if (bien_do > (float)DUTY_TOI_DA_F)
    {
        return DUTY_TOI_DA;
    }
    return (uint8_t)bien_do;
}

/** @brief Gan Timer PWM, hai chan chieu L298N va dua dong co ve trang thai phanh. */
void Motor_KhoiTao(Motor_t *m, TIM_TypeDef *timer, uint16_t kenh,
                   GPIO_TypeDef *cong_a, uint16_t chan_a,
                   GPIO_TypeDef *cong_b, uint16_t chan_b,
                   uint32_t arr)
{
    if (m == 0 || timer == 0)
    {
        return;
    }

    m->timer  = timer;
    m->kenh   = kenh;
    m->cong_a = cong_a;
    m->chan_a = chan_a;
    m->cong_b = cong_b;
    m->chan_b = chan_b;
    m->chieu  = CHIEU_PHANH;
    m->duty   = 0;

    if (arr > 0)
    {
        m->arr = arr;
    }
    else
    {
        m->arr = ARR_MAC_DINH;
    }

    GhiCCR(m->timer, m->kenh, 0);
    Motor_Phanh(m);
}

/** @brief Dat chieu quay (phanh/thuan/nghich) va phan tram duty PWM (0..100%). */
void Motor_DatTrangThai(Motor_t *m, ChieuQuay_t chieu, uint8_t duty)
{
    uint16_t ccr;

    if (m == 0)
    {
        return;
    }

    if (duty > DUTY_TOI_DA)
    {
        duty = DUTY_TOI_DA;
    }

    m->duty  = duty;
    m->chieu = chieu;
    ccr      = (uint16_t)(((uint32_t)duty * m->arr) / DUTY_TOI_DA);

    switch (chieu)
    {
        case CHIEU_THUAN:
            GPIO_SetBits(m->cong_a, m->chan_a);
            GPIO_ResetBits(m->cong_b, m->chan_b);
            GhiCCR(m->timer, m->kenh, ccr);
            break;

        case CHIEU_NGHICH:
            GPIO_ResetBits(m->cong_a, m->chan_a);
            GPIO_SetBits(m->cong_b, m->chan_b);
            GhiCCR(m->timer, m->kenh, ccr);
            break;

        case CHIEU_PHANH:
        default:
            Motor_Phanh(m);
            break;
    }
}

/** @brief Dieu khien dong co tu tin hieu PWM co dau trong khoang [-100, +100]%. */
void Motor_DatPWM(Motor_t *m, float pwm_co_dau)
{
    if (m == 0)
    {
        return;
    }

    if (pwm_co_dau > (float)NGUONG_DUNG_PWM)
    {
        Motor_DatTrangThai(m, CHIEU_THUAN, TinhDuty(pwm_co_dau));
    }
    else if (pwm_co_dau < (float)(-NGUONG_DUNG_PWM))
    {
        Motor_DatTrangThai(m, CHIEU_NGHICH, TinhDuty(-pwm_co_dau));
    }
    else
    {
        Motor_Phanh(m);
    }
}

/** @brief Ngat xung PWM ve 0% va keo hai chan dieu khien ve muc thap de phanh. */
void Motor_Phanh(Motor_t *m)
{
    if (m == 0)
    {
        return;
    }

    m->duty  = 0;
    m->chieu = CHIEU_PHANH;

    GhiCCR(m->timer, m->kenh, 0);
    GPIO_ResetBits(m->cong_a, m->chan_a);
    GPIO_ResetBits(m->cong_b, m->chan_b);
}
