/**
 * @file    ui.h
 * @brief   Interface utilisateur : ecran LCD 16x2 + 4 boutons (pages, menu de reglages, mode manuel).
 *
 *  Bouton      | Pages                         | Menu                | Reglage
 *  AUTO/MANU   | court : AUTO<->MANUEL          | quitter le menu     | annuler
 *              | long  : verrouiller / deverr.  |                     |
 *  MENU        | ouvrir le menu                 | entrer dans reglage | valider -> "Sauvegarder ?"
 *  GAUCHE      | page precedente                | reglage precedent   | - (long : rapide)
 *  DROITE      | page suivante                  | reglage suivant     | + (long : rapide)
 *              | long : arrosage immediat       |                     |
 */
#ifndef UI_H
#define UI_H

#define UI_PERIOD_MS  20U

void ui_init(void);

/* A appeler toutes les UI_PERIOD_MS */
void ui_step(void);

#endif /* UI_H */
