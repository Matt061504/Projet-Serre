/**
 * @file    heater.c
 * @brief   Commande de l'element chauffant PTC.
 */
#include "heater.h"
#include "main.h"

static bool heater_on = false;

void heater_init(void)
{
    heater_set(false);
}

void heater_set(bool on)
{
    if (on)
    {
        LL_GPIO_SetOutputPin(HEATER_GPIO_Port, HEATER_Pin);
    }
    else
    {
        LL_GPIO_ResetOutputPin(HEATER_GPIO_Port, HEATER_Pin);
    }
    heater_on = on;
}

bool heater_is_on(void)
{
    return heater_on;
}
