/**
 * @file    button.h
 * @brief   Gestion des 4 boutons poussoirs : anti-rebond, appui court, appui long, repetition.
 *
 * Modules Grove double bouton : sortie a 3,3 V au repos, 0 V quand on appuie (actif a l'etat bas,
 * verifie sur la carte le 28/10). button_init() active un pull-up interne : un fil debranche est
 * lu comme "non appuye".
 * button_update() doit etre appelee toutes les BUTTON_PERIOD_MS.
 */
#ifndef BUTTON_H
#define BUTTON_H

#include <stdbool.h>
#include <stdint.h>

#define BUTTON_ACTIVE_HIGH   0      /* 1 : appuye = niveau haut ; 0 : appuye = niveau bas (nos modules Grove) */
#define BUTTON_PERIOD_MS     10U    /* periode d'appel de button_update() */
#define BUTTON_DEBOUNCE_MS   30U    /* duree de stabilite pour valider un changement */
#define BUTTON_LONG_MS       1000U  /* seuil d'appui long */
#define BUTTON_REPEAT_MS     200U   /* periode de repetition apres un appui long */

typedef enum
{
    BTN_ID_MODE = 0,   /* AUTO / MANU              - PA15 (D2) */
    BTN_ID_MENU,       /* MENU / RETOUR / ON-OFF   - PA11 (A5) */
    BTN_ID_GAUCHE,     /* fleche gauche, ou -      - PB1  (D3) */
    BTN_ID_DROITE,     /* fleche droite, ou +      - PA10 (D4) */
    BTN_COUNT
} button_id_t;

typedef enum
{
    BUTTON_EVENT_NONE = 0,
    BUTTON_EVENT_SHORT,    /* relache avant le seuil d'appui long */
    BUTTON_EVENT_LONG,     /* seuil d'appui long atteint (emis une seule fois) */
    BUTTON_EVENT_REPEAT    /* emis periodiquement tant que l'appui long continue */
} button_event_t;

/* Configure le tirage des entrees et remet les etats a zero */
void button_init(void);

/* Lecture et anti-rebond, a appeler toutes les BUTTON_PERIOD_MS */
void button_update(void);

/* Retourne le dernier evenement du bouton et l'efface */
button_event_t button_get_event(button_id_t id);

/* Etat stable (apres anti-rebond) : true si le bouton est enfonce */
bool button_is_pressed(button_id_t id);

#endif /* BUTTON_H */
