/**
 * @file    rgb_led.c
 * @brief   LED RGB pilotee par 3 sorties PWM (TIM1, TIM2, TIM17).
 */
#include "rgb_led.h"
#include "main.h"

/* Rapport cyclique proportionnel a la composante, quelle que soit la periode du timer */
static uint32_t rgb_led_compare(TIM_TypeDef *tim, uint8_t value)
{
    uint32_t period = LL_TIM_GetAutoReload(tim) + 1U;
    return ((uint32_t)value * period) / 255U;
}

/* Mode PWM1 + preload sur une voie (au cas ou CubeMX ne l'a pas configure) */
static void rgb_led_setup_channel(TIM_TypeDef *tim, uint32_t channel)
{
    LL_TIM_OC_SetMode(tim, channel, LL_TIM_OCMODE_PWM1);
    LL_TIM_OC_EnablePreload(tim, channel);
}

void rgb_led_init(void)
{
    /* TIM1 voie 2, PA9 (D5) : vert (timer avance : sorties principales a activer) */
    rgb_led_setup_channel(TIM1, LL_TIM_CHANNEL_CH2);
    LL_TIM_OC_SetCompareCH2(TIM1, 0U);
    LL_TIM_CC_EnableChannel(TIM1, LL_TIM_CHANNEL_CH2);
    LL_TIM_EnableAllOutputs(TIM1);
    LL_TIM_EnableCounter(TIM1);

    /* TIM2 voie 2, PB3 (D13) : rouge */
    rgb_led_setup_channel(TIM2, LL_TIM_CHANNEL_CH2);
    LL_TIM_OC_SetCompareCH2(TIM2, 0U);
    LL_TIM_CC_EnableChannel(TIM2, LL_TIM_CHANNEL_CH2);
    LL_TIM_EnableCounter(TIM2);

    /* TIM17 voie 1 complementaire (sortie CH1N), PB7 (D0) : bleu */
    rgb_led_setup_channel(TIM17, LL_TIM_CHANNEL_CH1);
    LL_TIM_OC_SetCompareCH1(TIM17, 0U);
    LL_TIM_CC_EnableChannel(TIM17, LL_TIM_CHANNEL_CH1N);
    LL_TIM_EnableAllOutputs(TIM17);
    LL_TIM_EnableCounter(TIM17);
}

void rgb_led_set(uint8_t r, uint8_t g, uint8_t b)
{
    /* Cablage : rouge sur D13 (PB3, TIM2_CH2), vert sur D5 (PA9, TIM1_CH2), bleu sur D0 (PB7, TIM17_CH1N) */
    LL_TIM_OC_SetCompareCH2(TIM2, rgb_led_compare(TIM2, r));
    LL_TIM_OC_SetCompareCH2(TIM1, rgb_led_compare(TIM1, g));
    LL_TIM_OC_SetCompareCH1(TIM17, rgb_led_compare(TIM17, b));
}
