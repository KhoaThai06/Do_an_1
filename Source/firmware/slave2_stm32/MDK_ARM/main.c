/**
 * @file    main.c
 * @brief   Chuong trinh chinh STM32 Slave 2: vong nen CAN va doc DHT11 moi 2000 ms.
 */

#include "main.h"
#include "bsp_config.h"
#include "control_loop.h"
#include "can_bus.h"
#include "dht11.h"

#define TOC_DO_BAN_DAU_RPM  0.0
#define CHU_KY_DHT11_MS     2000

DHT11_t g_dht11;

/** @brief Khoi tao he thong Slave 2, xu ly CAN dinh ky va cap nhat cam bien DHT11. */
int main(void)
{
    uint32_t moc_dht_ms = 0;
    uint32_t nay_ms;

    BSP_KhoiTao();
    VongPID_KhoiTao();
    CAN_KhoiTao();
    DHT11_KhoiTao();
    VongPID_DatTocDo((float)TOC_DO_BAN_DAU_RPM);

    while (1)
    {
        CAN_XuLyDinhKy();

        nay_ms = BSP_LayMs();
        if ((nay_ms - moc_dht_ms) >= CHU_KY_DHT11_MS)
        {
            moc_dht_ms = nay_ms;
            if (DHT11_Doc(&g_dht11) != 0)
            {
                CAN_CapNhatDHT(g_dht11.nhiet_do, g_dht11.do_am);
            }
        }
    }
}
