/**
 * @file    analog_in.h
 * @brief   Lecture des entrees analogiques par l'ADC1 (12 bits, conversion unique a la demande).
 *
 * L'ADC est configure par CubeMX (LL). Ce module le calibre, l'active et lit une voie a la fois.
 */
#ifndef ANALOG_IN_H
#define ANALOG_IN_H

#include <stdint.h>

#define ANALOG_VREF_MV    3300U   /* tension de reference (VDDA) */

/* Capteur de luminosite (LDR + 10 kOhm sur PA4) : 0 tant qu'il n'est pas cable.
 * Sans capteur, l'eclairage suit uniquement la plage horaire (RTC) et le potentiometre P1. */
#define ANALOG_LUMI_PRESENT  1
#define ANALOG_FULL_SCALE 4095U   /* 12 bits */

typedef enum
{
    ANALOG_SOIL = 0,     /* PA0 - ADC_IN0 : humidite du sol */
    ANALOG_TEMP,         /* PA1 - ADC_IN1 : TMP235 */
    ANALOG_LUMI,         /* PA4 - ADC_IN4 : luminosite */
    ANALOG_POT_LED,      /* PA6 - ADC_IN6 : potentiometre intensite */
    ANALOG_POT_SPECTRE,  /* PB0 - ADC_IN8 : potentiometre spectre */
    ANALOG_COUNT
} analog_id_t;

/* Calibration et activation de l'ADC. Retourne 0 si OK, -1 si timeout */
int analog_init(void);

/* Lecture brute 0..4095. Retourne 0 si OK, -1 si erreur */
int analog_read_raw(analog_id_t id, uint16_t *raw);

/* Lecture en millivolts. Retourne 0 si OK, -1 si erreur */
int analog_read_mv(analog_id_t id, uint16_t *mv);

#endif /* ANALOG_IN_H */
