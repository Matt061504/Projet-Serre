/**
 * @file    settings.h
 * @brief   Reglages de la serre (consignes), sauvegardes dans la derniere page de flash.
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdint.h>

typedef struct
{
    int16_t temp_cible_x10;   /* temperature cible en dixiemes de degC (150..350) */
    int16_t seuil_hum;        /* seuil d'arrosage, % d'humidite du sol */
    int16_t duree_arrosage_s; /* duree d'un arrosage automatique */
    int16_t attente_s;        /* attente d'absorption avant nouvelle mesure */
    int16_t dose_s;           /* duree de l'arrosage manuel (appui long sur DROITE) */
    int16_t seuil_lum;        /* seuil de luminosite (si LDR presente), % */
    int16_t debut_h;          /* debut du jour (eclairage), heure 0..23 */
    int16_t fin_h;            /* fin du jour, heure 0..23 */
    int16_t calib_sec_mv;     /* tension du capteur de sol dans un sol sec */
    int16_t calib_hum_mv;     /* tension du capteur de sol dans un sol detrempe */
    int16_t led_intensite;    /* luminosite de la LED, % (plafond en AUTO, valeur directe en MANUEL) */
} settings_t;

/* Reglages en cours (lus et modifies par le menu) */
extern settings_t g_settings;

/* Charge les reglages depuis la flash, ou les valeurs par defaut si la flash est vide / invalide */
void settings_init(void);

/* Ecrit les reglages en flash. Retourne 0 si OK, -1 si erreur */
int settings_save(void);

#endif /* SETTINGS_H */
