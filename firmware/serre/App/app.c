/**
 * @file    app.c
 * @brief   Application serre : initialisation et taches periodiques.
 */
#include "app.h"
#include "main.h"
#include "stm32g0xx_ll_cortex.h"
#include "tick.h"
#include "scheduler.h"
#include "uart_log.h"
#include "button.h"
#include "settings.h"
#include "serre.h"
#include "ui.h"
#include "hw_test.h"
#include "ui_test.h"
#include <stdio.h>

/* Programme lance au demarrage :
 *   APP_MODE_SERRE    : application complete (ecran, menu, regulation)
 *   APP_MODE_UI_TEST  : test ecran + boutons
 *   APP_MODE_HW_TEST  : test materiel (actionneurs aux boutons, mesures sur la liaison serie) */
#define APP_MODE_SERRE     0
#define APP_MODE_UI_TEST   1
#define APP_MODE_HW_TEST   2

#define APP_MODE           APP_MODE_SERRE

#define LED_PERIOD_MS        500U
#define HEARTBEAT_PERIOD_MS  2000U

/* Clignotement de la LED utilisateur de la Nucleo (temoin de vie) */
static void task_led(void)
{
    LL_GPIO_TogglePin(LED_USER_GPIO_Port, LED_USER_Pin);
}

/* Etat periodique sur la liaison serie */
static void task_heartbeat(void)
{
#if APP_MODE == APP_MODE_SERRE
    static const char *const modes[] = { "AUTO", "MANUEL", "DEFAUT" };
    int16_t t = serre_temp_x10();
    int16_t ta = (t < 0) ? (int16_t)-t : t;

    printf("[SERRE] %s  T:%s%d.%dC  H:%u%% (%u mV)  Pompe:%s Vent:%s Chauf:%s LED:%u%%\n",
           modes[serre_get_mode()], (t < 0) ? "-" : "", ta / 10, ta % 10,
           serre_humidite(), serre_sol_mv(),
           serre_act_is_on(ACT_POMPE) ? "ON" : "OFF",
           serre_act_is_on(ACT_VENTILO) ? "ON" : "OFF",
           serre_act_is_on(ACT_CHAUFFAGE) ? "ON" : "OFF",
           serre_led_percent());
#else
    printf("Serre OK - uptime %lu s\n", (unsigned long)(tick_get_ms() / 1000U));
#if APP_MODE == APP_MODE_HW_TEST
    hw_test_print_state();
    hw_test_print_sensors();
#endif
#endif
}

void app_init(void)
{
    /* Active l'interruption SysTick (1 ms) pour la base de temps */
    LL_SYSTICK_EnableIT();

    uart_log_init();
    printf("\n=== Serre intelligente - demarrage ===\n");

#if APP_MODE == APP_MODE_SERRE
    settings_init();
    serre_init();
    ui_init();

    scheduler_add(button_update, BUTTON_PERIOD_MS);
    scheduler_add(serre_step, SERRE_PERIOD_MS);
    scheduler_add(ui_step, UI_PERIOD_MS);
#elif APP_MODE == APP_MODE_UI_TEST
    ui_test_init();

    scheduler_add(button_update, BUTTON_PERIOD_MS);
    scheduler_add(ui_test_step, UI_TEST_PERIOD_MS);
#else
    hw_test_init();

    scheduler_add(button_update, BUTTON_PERIOD_MS);
    scheduler_add(hw_test_step, HW_TEST_PERIOD_MS);
    scheduler_add(hw_test_light_step, HW_TEST_LIGHT_PERIOD_MS);
    scheduler_add(hw_test_lcd_update, 500U);
#endif
    scheduler_add(task_led, LED_PERIOD_MS);
    scheduler_add(task_heartbeat, HEARTBEAT_PERIOD_MS);
}

void app_loop(void)
{
    scheduler_run();
}
