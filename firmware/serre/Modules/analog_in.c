/**
 * @file    analog_in.c
 * @brief   Lecture des entrees analogiques (ADC1).
 */
#include "analog_in.h"
#include "main.h"

#define ANALOG_TIMEOUT_LOOPS  100000UL

/* Correspondance entree -> voie ADC */
static const uint32_t analog_channel[ANALOG_COUNT] =
{
    [ANALOG_SOIL]        = LL_ADC_CHANNEL_0,
    [ANALOG_TEMP]        = LL_ADC_CHANNEL_1,
    [ANALOG_LUMI]        = LL_ADC_CHANNEL_4,
    [ANALOG_POT_LED]     = LL_ADC_CHANNEL_6,
    [ANALOG_POT_SPECTRE] = LL_ADC_CHANNEL_8,
};

static uint8_t analog_ready = 0U;

/* Attente active courte (quelques microsecondes a 64 MHz) */
static void analog_short_delay(uint32_t loops)
{
    volatile uint32_t i;
    for (i = 0; i < loops; i++)
    {
    }
}

int analog_init(void)
{
    uint32_t timeout;

    /* Calibration : ADC desactive (etat apres MX_ADC1_Init) */
    if (LL_ADC_IsEnabled(ADC1) == 0U)
    {
        LL_ADC_StartCalibration(ADC1);
        timeout = ANALOG_TIMEOUT_LOOPS;
        while (LL_ADC_IsCalibrationOnGoing(ADC1) != 0U)
        {
            if (--timeout == 0U)
            {
                return -1;
            }
        }
        /* delai impose entre fin de calibration et activation */
        analog_short_delay(100U);
    }

    /* Activation de l'ADC */
    LL_ADC_ClearFlag_ADRDY(ADC1);
    LL_ADC_Enable(ADC1);
    timeout = ANALOG_TIMEOUT_LOOPS;
    while (LL_ADC_IsActiveFlag_ADRDY(ADC1) == 0U)
    {
        if (--timeout == 0U)
        {
            return -1;
        }
    }

    analog_ready = 1U;
    return 0;
}

int analog_read_raw(analog_id_t id, uint16_t *raw)
{
    uint32_t timeout;

    if ((analog_ready == 0U) || (id >= ANALOG_COUNT) || (raw == 0))
    {
        return -1;
    }

    /* Selection d'une seule voie puis attente de la prise en compte */
    LL_ADC_ClearFlag_CCRDY(ADC1);
    LL_ADC_REG_SetSequencerChannels(ADC1, analog_channel[id]);
    timeout = ANALOG_TIMEOUT_LOOPS;
    while (LL_ADC_IsActiveFlag_CCRDY(ADC1) == 0U)
    {
        if (--timeout == 0U)
        {
            return -1;
        }
    }

    /* Conversion unique */
    LL_ADC_ClearFlag_EOC(ADC1);
    LL_ADC_REG_StartConversion(ADC1);
    timeout = ANALOG_TIMEOUT_LOOPS;
    while (LL_ADC_IsActiveFlag_EOC(ADC1) == 0U)
    {
        if (--timeout == 0U)
        {
            return -1;
        }
    }

    *raw = LL_ADC_REG_ReadConversionData12(ADC1);
    return 0;
}

int analog_read_mv(analog_id_t id, uint16_t *mv)
{
    uint16_t raw;

    if ((mv == 0) || (analog_read_raw(id, &raw) != 0))
    {
        return -1;
    }
    *mv = (uint16_t)(((uint32_t)raw * ANALOG_VREF_MV) / ANALOG_FULL_SCALE);
    return 0;
}
