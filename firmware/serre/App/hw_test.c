/**
 * @file    hw_test.c
 * @brief   Mode test materiel (phase 2).
 */
#include "hw_test.h"
#include "button.h"
#include "motodriver.h"
#include "heater.h"
#include "tick.h"
#include "analog_in.h"
#include "pot.h"
#include "lighting.h"
#include "lcd_hd44780.h"
#include <stdio.h>

static uint32_t pump_start_ms = 0U;

static const char *button_names[BTN_COUNT] =
{
    "MODE", "MENU", "GAUCHE", "DROITE"
};

static const char *event_names[] =
{
    "", "court", "long", "repet"
};

static const char *on_off(bool on)
{
    return on ? "ON " : "OFF";
}

void hw_test_print_state(void)
{
    printf("[TEST] Pompe:%s  Ventilo:%s  Chauffage:%s\n",
           on_off(motodriver_is_on(MOTOR_PUMP)),
           on_off(motodriver_is_on(MOTOR_FAN)),
           on_off(heater_is_on()));
}

void hw_test_print_sensors(void)
{
    uint16_t soil = 0U, temp = 0U;

    (void)analog_read_mv(ANALOG_SOIL, &soil);
    (void)analog_read_mv(ANALOG_TEMP, &temp);

    /* TMP235 : 500 mV a 0 degC, 10 mV par degC -> dixiemes de degre = mV - 500 */
    int32_t t_tenths = (int32_t)temp - 500;
    int32_t t_abs = (t_tenths < 0) ? -t_tenths : t_tenths;

    printf("[CAPT] Sol:%u mV  Temp:%u mV (%s%ld.%ld C)  ",
           soil, temp, (t_tenths < 0) ? "-" : "", (long)(t_abs / 10), (long)(t_abs % 10));

#if ANALOG_LUMI_PRESENT
    uint16_t lumi = 0U;
    (void)analog_read_mv(ANALOG_LUMI, &lumi);
    printf("Lumi:%u mV  ", lumi);
#else
    printf("Lumi:absent  ");
#endif

    printf("P1:%u%%  P2:%u%%\n", pot_get_percent(POT_LED), pot_get_percent(POT_SPECTRE));
}

/* Affichage LCD : ligne 1 temperature, ligne 2 etat pompe / ventilo */
void hw_test_lcd_update(void)
{
    char line[17];
    uint16_t temp = 0U;

    (void)analog_read_mv(ANALOG_TEMP, &temp);
    int32_t t_tenths = (int32_t)temp - 500;
    int32_t t_abs = (t_tenths < 0) ? -t_tenths : t_tenths;

    snprintf(line, sizeof(line), "T:%s%ld.%ldC", (t_tenths < 0) ? "-" : "",
             (long)(t_abs / 10), (long)(t_abs % 10));
    lcd_write_line(0U, line);

    snprintf(line, sizeof(line), "POMPE:%s  V:%s",
             on_off(motodriver_is_on(MOTOR_PUMP)), on_off(motodriver_is_on(MOTOR_FAN)));
    lcd_write_line(1U, line);
}

void hw_test_light_step(void)
{
    pot_update();

    bool c1 = pot_has_changed(POT_LED);
    bool c2 = pot_has_changed(POT_SPECTRE);
    if (c1 || c2)
    {
        uint8_t intensity = pot_get_percent(POT_LED);
        uint8_t spectrum = pot_get_percent(POT_SPECTRE);
        lighting_set(intensity, spectrum);
        printf("[LUM] Intensite:%u%%  Spectre:%u%% (%s)\n", intensity, spectrum,
               lighting_nom_couleur(spectrum));
    }
}

void hw_test_init(void)
{
    motodriver_init();
    heater_init();
    button_init();
    if (analog_init() != 0)
    {
        printf("[TEST] ERREUR initialisation ADC\n");
    }
    pot_init();
    lighting_init();
    lcd_init();
    lcd_write_line(0U, "Test materiel");

    printf("[TEST] Mode test materiel\n");
    printf("[TEST] DROITE pompe | GAUCHE ventilo | MENU chauffage | MODE tout arreter\n");
    printf("[TEST] P1 intensite | P2 spectre de la LED RGB\n");
    hw_test_print_state();
}

void hw_test_step(void)
{
    bool changed = false;
    button_event_t ev[BTN_COUNT];

    /* Lecture de tous les evenements (chaque lecture les efface) */
    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; i++)
    {
        ev[i] = button_get_event((button_id_t)i);
        if (ev[i] != BUTTON_EVENT_NONE)
        {
            printf("[BTN] %s %s\n", button_names[i], event_names[ev[i]]);
        }
    }

    if (ev[BTN_ID_DROITE] == BUTTON_EVENT_SHORT)
    {
        bool on = !motodriver_is_on(MOTOR_PUMP);
        (void)motodriver_set(MOTOR_PUMP, on);
        pump_start_ms = tick_get_ms();
        changed = true;
    }

    if (ev[BTN_ID_GAUCHE] == BUTTON_EVENT_SHORT)
    {
        (void)motodriver_set(MOTOR_FAN, !motodriver_is_on(MOTOR_FAN));
        changed = true;
    }

    if (ev[BTN_ID_MENU] == BUTTON_EVENT_SHORT)
    {
        heater_set(!heater_is_on());
        changed = true;
    }

    if (ev[BTN_ID_MODE] == BUTTON_EVENT_SHORT)
    {
        motodriver_stop_all();
        heater_set(false);
        changed = true;
    }

    /* Securite : arret automatique de la pompe */
    if (motodriver_is_on(MOTOR_PUMP) && (tick_elapsed(pump_start_ms) >= HW_TEST_PUMP_MAX_MS))
    {
        (void)motodriver_set(MOTOR_PUMP, false);
        printf("[TEST] Arret securite pompe (30 s)\n");
        changed = true;
    }

    if (changed)
    {
        hw_test_print_state();
    }
}
