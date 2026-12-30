/**
 * @file    main.c
 * @brief   Chuong trinh chinh STM32 Slave 1: khoi tao ngoai vi va chay vong nen CAN khong chan.
 */

#include "main.h"
#include "bsp_config.h"
#include "control_loop.h"
#include "can_bus.h"

#define TOC_DO_BAN_DAU_RPM  0.0

/** @brief Khoi tao he thong Slave 1 va thuc thi vong lap nen CAN + Watchdog + LED. */
int main(void)
{
    BSP_KhoiTao();
    VongPID_KhoiTao();
    CAN_KhoiTao();
    VongPID_DatTocDo((float)TOC_DO_BAN_DAU_RPM);

    while (1)
    {
        CAN_XuLyDinhKy();
    }
}
