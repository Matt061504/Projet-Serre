/**
 * @file    serre.h
 * @brief   Logique de la serre : mesures, modes AUTO / MANUEL / DEFAUT, regulation, securites.
 */
#ifndef SERRE_H
#define SERRE_H

#include <stdbool.h>
#include <stdint.h>

#define SERRE_PERIOD_MS      100U     /* periode d'appel de serre_step() */
#define SERRE_POMPE_MAX_MS   30000U   /* securite : duree maximale de marche continue de la pompe */
#define SERRE_SURCHAUFFE_X10 400      /* 40,0 degC : passage en DEFAUT */
#define SERRE_RAMPE_MIN      15U      /* lever / coucher progressif de l'eclairage, minutes */

typedef enum
{
    SERRE_AUTO = 0,
    SERRE_MANUEL,
    SERRE_DEFAUT
} serre_mode_t;

typedef enum
{
    ACT_POMPE = 0,
    ACT_VENTILO,
    ACT_LED,
    ACT_COUNT
} serre_act_t;

void serre_init(void);

/* A appeler toutes les SERRE_PERIOD_MS */
void serre_step(void);

serre_mode_t serre_get_mode(void);

/* Bascule AUTO <-> MANUEL (sans effet en DEFAUT) */
void serre_toggle_mode(void);

/* Arrosage immediat de g_settings.dose_s secondes (sans effet en DEFAUT) */
void serre_dose(void);

/* MANUEL : marche / arret d'un actionneur */
void serre_manual_toggle(serre_act_t act);

/* Etat reel des actionneurs */
bool serre_act_is_on(serre_act_t act);

/* Mesures */
bool serre_temp_valid(void);
int16_t serre_temp_x10(void);          /* dixiemes de degC */
uint8_t serre_humidite(void);          /* % humidite du sol (selon calibration) */
uint16_t serre_sol_mv(void);           /* tension brute du capteur de sol */
bool serre_sol_present(void);          /* false si erreur capteur de sol (debranche ou > 95 %) */

/* true si le defaut en cours vient du capteur de sol (le menu reste accessible pour le calibrer) */
bool serre_defaut_sol(void);

/* Signale que le menu est ouvert : le defaut capteur de sol est alors ignore (calibration dans l'eau) */
void serre_set_menu_actif(bool actif);
int16_t serre_lumiere(void);           /* % luminosite, -1 si LDR absente */
uint8_t serre_led_percent(void);       /* intensite appliquee a l'eclairage */
uint8_t serre_spectre(void);           /* position du potentiometre de couleur (P2), 0..100 */
uint8_t serre_intensite_max(void);     /* luminosite LED reglee dans le menu */

/* Texte du defaut en cours (16 caracteres max), "" si aucun */
const char *serre_defaut_texte(void);

#endif /* SERRE_H */
