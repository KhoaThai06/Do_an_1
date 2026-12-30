/**
 * @file    pid.h
 * @brief   Bo dieu khien PID roi rac (vung chet, Anti-Windup, chong Derivative Kick, loc khau D).
 */

#ifndef __PID_H
#define __PID_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef struct {
    float   kp;
    float   ki;
    float   kd;
    float   chu_ky_s;

    float   min_out;
    float   max_out;
    float   max_i;
    float   vung_chet;
    float   loc_d;

    float   dat;
    float   thuc;
    float   sai_so;
    float   sai_so_cu;
    float   thuc_cu;

    float   p;
    float   i;
    float   d;
    float   out;
    uint8_t bat;
} PID_t;

/** @brief Khoi tao he so PID, gioi han bao hoa va xoa trang thai tich phan/vi phan. */
void  PID_KhoiTao(PID_t *pid, float kp, float ki, float kd,
                  float chu_ky_s, float min_out, float max_out);

/** @brief Cap nhat bo ba he so Kp, Ki, Kd. */
void  PID_DatHeSo(PID_t *pid, float kp, float ki, float kd);

/** @brief Dat van toc muc tieu (RPM). */
void  PID_DatMucTieu(PID_t *pid, float dat_rpm);

/** @brief Dat vung chet sai so (RPM) de chong rung quanh diem dung. */
void  PID_DatVungChet(PID_t *pid, float vung_chet_rpm);

/** @brief Dat he so loc thong thap cho khau vi phan D (0.0 .. 0.95). */
void  PID_DatLocD(PID_t *pid, float he_so);

/** @brief Tinh tin hieu dieu khien PWM ([-100, +100]%) tu van toc thuc te hien tai. */
float PID_Tinh(PID_t *pid, float thuc_rpm);

/** @brief Xoa toan bo sai so va bo nho tich phan/vi phan ve 0. */
void  PID_XoaBoNho(PID_t *pid);

/** @brief Bat (1) hoac tat va xoa bo nho tich phan (0) cho bo PID. */
void  PID_BatTat(PID_t *pid, uint8_t cho_phep);

#ifdef __cplusplus
}
#endif

#endif
