/**
 * @file    ui_test.c
 * @brief   Test ecran LCD + boutons.
 *
 * Ligne 1 : nom du dernier bouton et type d'appui (COURT / LONG / REPET)
 * Ligne 2 : compteur d'appuis + etat instantane des 5 boutons (M N G D, lettre = enfonce)
 */
#include "ui_test.h"
#include "button.h"
#include "lcd_hd44780.h"
#include <stdio.h>

static const char *const btn_name[BTN_COUNT] =
{
    [BTN_ID_MODE]     = "AUTO/MANU",
    [BTN_ID_MENU]     = "MENU",
    [BTN_ID_GAUCHE]   = "GAUCHE",
    [BTN_ID_DROITE]   = "DROITE",
};

static const char btn_letter[BTN_COUNT] = { 'M', 'N', 'G', 'D' };

static uint16_t press_count;
static uint8_t last_mask = 0xFFU;   /* force le premier affichage */

static const char *event_name(button_event_t ev)
{
    switch (ev)
    {
    case BUTTON_EVENT_SHORT:  return "COURT";
    case BUTTON_EVENT_LONG:   return "LONG";
    case BUTTON_EVENT_REPEAT: return "REPET";
    default:                  return "";
    }
}

static void ui_test_draw_line2(uint8_t mask)
{
    char line[17];
    char st[BTN_COUNT + 1];

    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; i++)
    {
        st[i] = (mask & (1U << i)) ? btn_letter[i] : '.';
    }
    st[BTN_COUNT] = '\0';

    snprintf(line, sizeof(line), "N:%-4u    %s", (unsigned)press_count, st);
    lcd_write_line(1U, line);
}

void ui_test_init(void)
{
    button_init();
    lcd_init();

    lcd_write_line(0U, "Serre OK");
    lcd_write_line(1U, "Test boutons");
    printf("Test LCD + boutons : appuyez sur un bouton\n");
}

void ui_test_step(void)
{
    /* Evenements : affichage sur la ligne 1 et le terminal */
    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; i++)
    {
        button_event_t ev = button_get_event((button_id_t)i);
        if (ev != BUTTON_EVENT_NONE)
        {
            char line[17];
            if (ev != BUTTON_EVENT_REPEAT)
            {
                press_count++;
            }
            snprintf(line, sizeof(line), "%s %s", btn_name[i], event_name(ev));
            lcd_write_line(0U, line);
            printf("Bouton %s : %s\n", btn_name[i], event_name(ev));
            last_mask = 0xFFU;   /* rafraichit aussi le compteur */
        }
    }

    /* Etat instantane : ligne 2 redessinee seulement si quelque chose change */
    uint8_t mask = 0U;
    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; i++)
    {
        if (button_is_pressed((button_id_t)i))
        {
            mask |= (uint8_t)(1U << i);
        }
    }
    if (mask != last_mask)
    {
        last_mask = mask;
        ui_test_draw_line2(mask);
    }
}
