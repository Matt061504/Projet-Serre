/**
 * @file    hw_test.h
 * @brief   Mode test materiel (phase 2) : pilotage direct des actionneurs aux boutons.
 *
 *   DROITE  : pompe marche / arret (arret auto apres HW_TEST_PUMP_MAX_MS)
 *   GAUCHE  : ventilateur marche / arret
 *   MENU    : chauffage marche / arret
 *   MODE    : tout arreter
 *   ARROSAGE : affichage de l'evenement (test du bouton)
 *   P1 / P2  : intensite / spectre de la LED RGB
 */
#ifndef HW_TEST_H
#define HW_TEST_H

#define HW_TEST_PERIOD_MS    20U
#define HW_TEST_PUMP_MAX_MS  30000U   /* securite : la pompe ne reste jamais allumee */
#define HW_TEST_LIGHT_PERIOD_MS 50U

void hw_test_init(void);

/* A appeler toutes les HW_TEST_PERIOD_MS */
void hw_test_step(void);

/* Lecture des potentiometres et mise a jour de l'eclairage, toutes les HW_TEST_LIGHT_PERIOD_MS */
void hw_test_light_step(void);

/* Affiche l'etat des actionneurs sur la liaison serie */
void hw_test_print_state(void);

/* Affiche les mesures des capteurs (mV et valeurs converties) */
void hw_test_print_sensors(void);

/* Affiche temperature et etat pompe / ventilo sur le LCD */
void hw_test_lcd_update(void);

#endif /* HW_TEST_H */
