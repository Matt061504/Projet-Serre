/**
 * @file    rgb_led.h
 * @brief   LED RGB a cathode commune (module KY-016) pilotee par 3 sorties PWM.
 *
 *   Rouge : PA9 - TIM1_CH2
 *   Vert  : PB3 - TIM2_CH2
 *   Bleu  : PB7 - TIM17_CH1N
 *
 * Utilisee pour la simulation de l'eclairage avant l'arrivee des WS2812B.
 */
#ifndef RGB_LED_H
#define RGB_LED_H

#include <stdint.h>

/* Configure les 3 voies PWM et demarre les timers, LED eteinte */
void rgb_led_init(void);

/* Couleur, chaque composante de 0 (eteint) a 255 (plein) */
void rgb_led_set(uint8_t r, uint8_t g, uint8_t b);

#endif /* RGB_LED_H */
