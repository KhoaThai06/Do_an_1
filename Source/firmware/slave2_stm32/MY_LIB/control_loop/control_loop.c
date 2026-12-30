/**
 * @file    control_loop.c
 * @brief   Dieu phoi chu trinh dieu khien kin 50 Hz cho dong co GA25-370 (11 PPR, hop so 1:34).
 */

#include "control_loop.h"

#define XUNG_ENCODER_GA25       11
#define HOP_SO_GA25             34.0
#define CHU_KY_PID_S            0.02
#define TIM2_ARR_PWM            999

#define KP_MAC_DINH             1.0
#define KI_MAC_DINH             3.5
#define KD_MAC_DINH             0.02
#define PWM_TOI_THIEU           -100.0
#define PWM_TOI_DA              100.0

Motor_t   g_motor;
Encoder_t g_encoder;
PID_t     g_pid;

/** @brief Khoi tao Motor, Encoder, PID voi thong so GA25-370 va bat ngat TIM4 (50 Hz). */
void VongPID_KhoiTao(void)
{
    Motor_KhoiTao(&g_motor, TIM2, TIM_Channel_1,
                  CONG_IN_A, CHAN_IN_A, CONG_IN_B, CHAN_IN_B, TIM2_ARR_PWM);

    Encoder_KhoiTao(&g_encoder, TIM3, XUNG_ENCODER_GA25,
                    (float)HOP_SO_GA25, (float)CHU_KY_PID_S);

    PID_KhoiTao(&g_pid, (float)KP_MAC_DINH, (float)KI_MAC_DINH, (float)KD_MAC_DINH,
                (float)CHU_KY_PID_S, (float)PWM_TOI_THIEU, (float)PWM_TOI_DA);

    TIM_Cmd(TIM4, ENABLE);
}

/** @brief Thuc thi mot chu ky dieu khien: doc RPM, tinh PID va cap nhat xung PWM. */
void VongPID_ChayMotBuoc(void)
{
    float rpm = Encoder_TinhRPM(&g_encoder);
    float pwm = PID_Tinh(&g_pid, rpm);
    Motor_DatPWM(&g_motor, pwm);
}

/** @brief Xu ly co ngat tran TIM4 (chu ky 20 ms) va goi buoc dieu khien. */
void VongPID_NgatTIM4(void)
{
    if (TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET)
    {
        TIM_ClearITPendingBit(TIM4, TIM_IT_Update);
        VongPID_ChayMotBuoc();
    }
}

/** @brief Dat van toc muc tieu (RPM) cho bo PID. */
void VongPID_DatTocDo(float rpm)
{
    PID_DatMucTieu(&g_pid, rpm);
}

/** @brief Bat (1) hoac tat va phanh khan cap dong co (0). */
void VongPID_BatTat(uint8_t cho_phep)
{
    PID_BatTat(&g_pid, cho_phep);
    if (cho_phep == 0)
    {
        PID_DatMucTieu(&g_pid, (float)0.0);
        Motor_Phanh(&g_motor);
    }
}

/** @brief Cap nhat bo ba he so Kp, Ki, Kd khi he thong dang chay. */
void VongPID_DatHeSo(float kp, float ki, float kd)
{
    PID_DatHeSo(&g_pid, kp, ki, kd);
}

/** @brief Doc van toc thuc te da loc hien tai (RPM). */
float VongPID_LayRPM(void)
{
    return Encoder_LayRPM(&g_encoder);
}

/** @brief Doc van toc muc tieu hien tai (RPM). */
float VongPID_LayMucTieu(void)
{
    return g_pid.dat;
}

/** @brief Doc gia tri dau ra PWM hien tai cua bo PID ([-100, +100]%). */
float VongPID_LayPWM(void)
{
    return g_pid.out;
}
