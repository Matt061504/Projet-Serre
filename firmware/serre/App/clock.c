/**
 * @file    clock.c
 * @brief   Heure du jour (RTC).
 */
#include "clock.h"
#include "main.h"

#define CLOCK_BKP_MAGIC  0x32F2U   /* meme valeur que dans rtc.c (USER CODE RTC_Init 1) */

uint16_t clock_get_minutes(void)
{
    /* Lire TR verrouille les registres d'ombre jusqu'a la lecture de DR */
    uint32_t t = LL_RTC_TIME_Get(RTC);
    (void)LL_RTC_DATE_Get(RTC);

    uint8_t h = __LL_RTC_CONVERT_BCD2BIN((uint8_t)__LL_RTC_GET_HOUR(t));
    uint8_t m = __LL_RTC_CONVERT_BCD2BIN((uint8_t)__LL_RTC_GET_MINUTE(t));
    return (uint16_t)((h * 60U) + m);
}

void clock_set_minutes(uint16_t minutes)
{
    uint8_t h = (uint8_t)((minutes / 60U) % 24U);
    uint8_t m = (uint8_t)(minutes % 60U);

    /* Acces en ecriture au domaine de sauvegarde (RTC + registres de sauvegarde) */
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
    LL_PWR_EnableBkUpAccess();

    LL_RTC_DisableWriteProtection(RTC);
    if (LL_RTC_EnterInitMode(RTC) != ERROR)
    {
        LL_RTC_TIME_Config(RTC, LL_RTC_TIME_FORMAT_AM_OR_24,
                           __LL_RTC_CONVERT_BIN2BCD(h), __LL_RTC_CONVERT_BIN2BCD(m), 0U);
        (void)LL_RTC_ExitInitMode(RTC);
    }
    LL_RTC_EnableWriteProtection(RTC);

    LL_RTC_BKP_SetRegister(TAMP, LL_RTC_BKP_DR0, CLOCK_BKP_MAGIC);
}
