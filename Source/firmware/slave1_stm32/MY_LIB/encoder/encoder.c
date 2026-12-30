/**
 * @file    encoder.c
 * @brief   Tinh van toc RPM tu bo dem TIM3 che do x4 (chong tran 16-bit) va loc thong thap EMA.
 */

#include "encoder.h"

#define ALPHA_LOC_RPM           0.35
#define HE_SO_X4                4.0
#define GIAY_MOI_PHUT           60.0
#define XUNG_ROTOR_MAC_DINH     11
#define HOP_SO_MAC_DINH         34.0
#define CHU_KY_MAC_DINH_S       0.02
#define HOP_SO_TOI_THIEU        0.1
#define CHU_KY_TOI_THIEU_S      0.0001

/** @brief Khoi tao thong so Encoder va dat thanh ghi dem TIM3->CNT ve 0. */
void Encoder_KhoiTao(Encoder_t *enc, TIM_TypeDef *timer,
                     uint16_t xung_rotor, float hop_so, float chu_ky_s)
{
    if (enc == 0 || timer == 0)
    {
        return;
    }

    enc->timer = timer;

    if (xung_rotor > 0)
    {
        enc->xung_rotor = xung_rotor;
    }
    else
    {
        enc->xung_rotor = XUNG_ROTOR_MAC_DINH;
    }

    if (hop_so > (float)HOP_SO_TOI_THIEU)
    {
        enc->hop_so = hop_so;
    }
    else
    {
        enc->hop_so = (float)HOP_SO_MAC_DINH;
    }

    if (chu_ky_s > (float)CHU_KY_TOI_THIEU_S)
    {
        enc->chu_ky_s = chu_ky_s;
    }
    else
    {
        enc->chu_ky_s = (float)CHU_KY_MAC_DINH_S;
    }

    enc->cnt_cu     = 0;
    enc->delta_xung = 0;
    enc->tong_xung  = 0;
    enc->rpm_tho    = (float)0.0;
    enc->rpm_loc    = (float)0.0;

    TIM_SetCounter(enc->timer, 0);
}

/** @brief Tinh do lech xung bang phep tru int16_t (chong tran 65535<->0), doi sang RPM va loc EMA. */
float Encoder_TinhRPM(Encoder_t *enc)
{
    int16_t cnt_moi;
    int16_t lech;
    float   xung_moi_vong;
    float   alpha;

    if (enc == 0)
    {
        return (float)0.0;
    }

    cnt_moi = (int16_t)TIM_GetCounter(enc->timer);
    lech    = (int16_t)(cnt_moi - enc->cnt_cu);

    enc->cnt_cu     = cnt_moi;
    enc->delta_xung = (int32_t)lech;
    enc->tong_xung  = enc->tong_xung + enc->delta_xung;

    xung_moi_vong = (float)enc->xung_rotor * (float)HE_SO_X4 * enc->hop_so;
    enc->rpm_tho  = ((float)enc->delta_xung / xung_moi_vong) * ((float)GIAY_MOI_PHUT / enc->chu_ky_s);

    alpha        = (float)ALPHA_LOC_RPM;
    enc->rpm_loc = alpha * enc->rpm_tho + ((float)1.0 - alpha) * enc->rpm_loc;

    return enc->rpm_loc;
}

/** @brief Doc gia tri van toc da loc gan nhat (RPM). */
float Encoder_LayRPM(const Encoder_t *enc)
{
    if (enc == 0)
    {
        return (float)0.0;
    }
    return enc->rpm_loc;
}

/** @brief Xoa bo dem phan cung va dat lai toan bo trang thai van toc ve 0. */
void Encoder_DatLai(Encoder_t *enc)
{
    if (enc == 0)
    {
        return;
    }

    TIM_SetCounter(enc->timer, 0);
    enc->cnt_cu     = 0;
    enc->delta_xung = 0;
    enc->tong_xung  = 0;
    enc->rpm_tho    = (float)0.0;
    enc->rpm_loc    = (float)0.0;
}
