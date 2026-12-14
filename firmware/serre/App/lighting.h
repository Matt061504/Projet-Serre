/**
 * @file    lighting.h
 * @brief   Eclairage : intensite + couleur -> LED RGB.
 *
 * Couleur (potentiometre P2, 0..100 %) : tour complet du cercle des couleurs
 *   rouge -> orange -> jaune -> vert -> cyan -> bleu -> violet -> rose -> rouge (0..95 %),
 *   puis blanc en butee (95..100 %).
 */
#ifndef LIGHTING_H
#define LIGHTING_H

#include <stdint.h>

#define LIGHTING_BLANC_PCT  95U   /* au-dela : lumiere blanche */

void lighting_init(void);

/* intensity : 0..100 %   couleur : 0..100 % (position du potentiometre) */
void lighting_set(uint8_t intensity, uint8_t couleur);

/* Couleur directe (LED d'etat / defaut), composantes 0..255 */
void lighting_set_rgb(uint8_t r, uint8_t g, uint8_t b);

/* Nom de la couleur pour l'ecran (ROUGE, ORANGE, JAUNE, VERT, CYAN, BLEU, VIOLET, ROSE, BLANC) */
const char *lighting_nom_couleur(uint8_t couleur);

#endif /* LIGHTING_H */
