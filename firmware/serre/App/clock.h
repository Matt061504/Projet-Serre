/**
 * @file    clock.h
 * @brief   Heure du jour (RTC sur quartz LSE 32,768 kHz).
 */
#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

/* Heure actuelle en minutes depuis minuit (0..1439) */
uint16_t clock_get_minutes(void);

/* Regle l'heure (minutes depuis minuit), secondes remises a 0.
 * L'heure est ensuite conservee lors d'un reset (registre de sauvegarde). */
void clock_set_minutes(uint16_t minutes);

#endif /* CLOCK_H */
