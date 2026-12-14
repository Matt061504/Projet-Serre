/**
 * @file    pot.h
 * @brief   Potentiometres de reglage de la lumiere (filtrage + zone morte).
 */
#ifndef POT_H
#define POT_H

#include <stdbool.h>
#include <stdint.h>

#define POT_FILTER_SIZE   8U   /* moyenne glissante sur 8 mesures */
#define POT_DEADBAND_PCT  2U   /* ignore les variations de +/- 2 % */

typedef enum
{
    POT_LED = 0,    /* P1 : intensite de l'eclairage */
    POT_SPECTRE,    /* P2 : spectre bleu -> blanc -> rouge */
    POT_COUNT
} pot_id_t;

void pot_init(void);

/* Nouvelle mesure de tous les potentiometres, a appeler periodiquement */
void pot_update(void);

/* Valeur filtree 0..100 % */
uint8_t pot_get_percent(pot_id_t id);

/* true si la valeur a change depuis le dernier appel (efface l'indicateur) */
bool pot_has_changed(pot_id_t id);

#endif /* POT_H */
