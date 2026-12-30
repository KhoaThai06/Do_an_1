/**
 * @file    pid.c
 * @brief   Cai dat thuat toan PID so roi rac chu ky co dinh cho dieu khien van toc dong co.
 */

#include "pid.h"

#define CHU_KY_MAC_DINH_S       0.02
#define CHU_KY_TOI_THIEU_S      0.0001
#define MAX_I_MAC_DINH          100.0
#define VUNG_CHET_MAC_DINH      0.5
#define LOC_D_MAC_DINH          0.3
#define LOC_D_TOI_DA            0.95

/** @brief Kep mot gia tri so thuc nam trong khoang [thap, cao]. */
static float KepGiaTri(float x, float thap, float cao)
{
    if (x > cao)
    {
        return cao;
    }
    if (x < thap)
    {
        return thap;
    }
    return x;
}

/** @brief Khoi tao he so PID, gioi han bao hoa va xoa trang thai tich phan/vi phan. */
void PID_KhoiTao(PID_t *pid, float kp, float ki, float kd,
                 float chu_ky_s, float min_out, float max_out)
{
    if (pid == 0)
    {
        return;
    }

    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;

    if (chu_ky_s > (float)CHU_KY_TOI_THIEU_S)
    {
        pid->chu_ky_s = chu_ky_s;
    }
    else
    {
        pid->chu_ky_s = (float)CHU_KY_MAC_DINH_S;
    }

    pid->min_out = min_out;
    pid->max_out = max_out;

    if (max_out > (float)0.0)
    {
        pid->max_i = max_out;
    }
    else
    {
        pid->max_i = (float)MAX_I_MAC_DINH;
    }

    pid->vung_chet = (float)VUNG_CHET_MAC_DINH;
    pid->loc_d     = (float)LOC_D_MAC_DINH;

    PID_XoaBoNho(pid);
    pid->dat  = (float)0.0;
    pid->thuc = (float)0.0;
    pid->bat  = 1;
}

/** @brief Cap nhat bo ba he so Kp, Ki, Kd. */
void PID_DatHeSo(PID_t *pid, float kp, float ki, float kd)
{
    if (pid == 0)
    {
        return;
    }

    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
}

/** @brief Dat van toc muc tieu (RPM). */
void PID_DatMucTieu(PID_t *pid, float dat_rpm)
{
    if (pid == 0)
    {
        return;
    }

    pid->dat = dat_rpm;
}

/** @brief Dat vung chet sai so (RPM) de chong rung quanh diem dung. */
void PID_DatVungChet(PID_t *pid, float vung_chet_rpm)
{
    if (pid == 0)
    {
        return;
    }

    if (vung_chet_rpm >= (float)0.0)
    {
        pid->vung_chet = vung_chet_rpm;
    }
    else
    {
        pid->vung_chet = (float)0.0;
    }
}

/** @brief Dat he so loc thong thap cho khau vi phan D (0.0 .. 0.95). */
void PID_DatLocD(PID_t *pid, float he_so)
{
    if (pid == 0)
    {
        return;
    }

    pid->loc_d = KepGiaTri(he_so, (float)0.0, (float)LOC_D_TOI_DA);
}

/** @brief Tinh dau ra PID: xet vung chet, tinh P, cong don I co Anti-Windup, tinh D tren toc do do va kep bao hoa. */
float PID_Tinh(PID_t *pid, float thuc_rpm)
{
    float e;
    float d_tho;

    if (pid == 0)
    {
        return (float)0.0;
    }

    if (pid->bat == 0)
    {
        pid->out = (float)0.0;
        return (float)0.0;
    }

    pid->thuc = thuc_rpm;

    e = pid->dat - thuc_rpm;
    if (e > -pid->vung_chet && e < pid->vung_chet)
    {
        e = (float)0.0;
    }
    pid->sai_so = e;

    pid->p = pid->kp * e;
    pid->i = KepGiaTri(pid->i + (pid->ki * pid->chu_ky_s * e), -pid->max_i, pid->max_i);

    d_tho  = -(pid->kd / pid->chu_ky_s) * (thuc_rpm - pid->thuc_cu);
    pid->d = pid->loc_d * pid->d + ((float)1.0 - pid->loc_d) * d_tho;

    pid->out       = KepGiaTri(pid->p + pid->i + pid->d, pid->min_out, pid->max_out);
    pid->sai_so_cu = e;
    pid->thuc_cu   = thuc_rpm;

    return pid->out;
}

/** @brief Xoa toan bo sai so va bo nho tich phan/vi phan ve 0. */
void PID_XoaBoNho(PID_t *pid)
{
    if (pid == 0)
    {
        return;
    }

    pid->sai_so    = (float)0.0;
    pid->sai_so_cu = (float)0.0;
    pid->thuc_cu   = (float)0.0;
    pid->p         = (float)0.0;
    pid->i         = (float)0.0;
    pid->d         = (float)0.0;
    pid->out       = (float)0.0;
}

/** @brief Bat (1) hoac tat va xoa bo nho tich phan (0) cho bo PID. */
void PID_BatTat(PID_t *pid, uint8_t cho_phep)
{
    uint8_t trang_thai = 0;

    if (pid == 0)
    {
        return;
    }

    if (cho_phep != 0)
    {
        trang_thai = 1;
    }

    if (trang_thai == 0 && pid->bat != 0)
    {
        PID_XoaBoNho(pid);
    }
    pid->bat = trang_thai;
}
