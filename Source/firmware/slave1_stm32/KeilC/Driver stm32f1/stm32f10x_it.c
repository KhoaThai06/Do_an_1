/**
 * @file    stm32f10x_it.c
 * @brief   Trinh phuc vu ngat Cortex-M3 va ngoai vi STM32 (SysTick, CAN1 RX0, TIM4).
 */

#include "stm32f10x_it.h"
#include "bsp_config.h"
#include "can_bus.h"
#include "control_loop.h"

/** @brief Xu ly ngat khong che chan NMI. */
void NMI_Handler(void)
{
}

/** @brief Dung an toan khi xay ra loi phan cung HardFault. */
void HardFault_Handler(void)
{
    while (1)
    {
    }
}

/** @brief Dung an toan khi xay ra loi truy cap bo nho MemManage. */
void MemManage_Handler(void)
{
    while (1)
    {
    }
}

/** @brief Dung an toan khi xay ra loi truyen bus BusFault. */
void BusFault_Handler(void)
{
    while (1)
    {
    }
}

/** @brief Dung an toan khi xay ra loi tap lenh UsageFault. */
void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

/** @brief Xu ly loi goi he thong SVC. */
void SVC_Handler(void)
{
}

/** @brief Xu ly ngat giam sat go loi DebugMon. */
void DebugMon_Handler(void)
{
}

/** @brief Xu ly ngat chuyen ngu canh PendSV. */
void PendSV_Handler(void)
{
}

/** @brief Ngat nhip he thong 1 ms cap nhat dong ho thoi gian thuc. */
void SysTick_Handler(void)
{
    BSP_TangMs();
}

/** @brief Ngat nhan khung lenh CAN1 tren hang doi FIFO0 (uu tien muc 1). */
void USB_LP_CAN1_RX0_IRQHandler(void)
{
    CAN_NgatNhan();
}

/** @brief Ngat dinh thoi TIM4 chu ky 20 ms (50 Hz) thuc thi vong kin PID (uu tien muc 2). */
void TIM4_IRQHandler(void)
{
    VongPID_NgatTIM4();
}
