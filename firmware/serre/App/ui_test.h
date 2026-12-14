/**
 * @file    ui_test.h
 * @brief   Test ecran LCD + boutons : chaque appui est affiche sur le LCD et la liaison serie.
 */
#ifndef UI_TEST_H
#define UI_TEST_H

#define UI_TEST_PERIOD_MS  20U

void ui_test_init(void);

/* A appeler toutes les UI_TEST_PERIOD_MS */
void ui_test_step(void);

#endif /* UI_TEST_H */
