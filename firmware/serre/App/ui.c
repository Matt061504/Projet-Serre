/**
 * @file    ui.c
 * @brief   Interface utilisateur : ecran LCD 16x2 + 4 boutons.
 */
#include "ui.h"
#include "serre.h"
#include "settings.h"
#include "clock.h"
#include "button.h"
#include "lcd_hd44780.h"
#include "tick.h"
#include "lighting.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define UI_REFRESH_MS        250U
#define UI_PAGE_TIMEOUT_MS   30000U   /* retour a la page 1 */
#define UI_MENU_TIMEOUT_MS   60000U   /* sortie du menu sans sauvegarder */
#define UI_MESSAGE_MS        1500U
#define UI_PAGE_COUNT        4U

typedef enum
{
    UI_PAGES = 0,
    UI_MENU,
    UI_EDIT,
    UI_CONFIRM,
    UI_MANUEL
} ui_state_t;

typedef enum
{
    FMT_TEMP = 0,   /* dixiemes de degC */
    FMT_PCT,
    FMT_SEC,
    FMT_HEURE,      /* heure entiere */
    FMT_HORLOGE,    /* minutes depuis minuit -> hh:mm */
    FMT_CALIB       /* tension capteur de sol (capture de la mesure en cours) */
} ui_fmt_t;

typedef struct
{
    const char *nom;      /* 13 caracteres max */
    int16_t *valeur;
    int16_t min;
    int16_t max;
    int16_t pas;
    int16_t pas_rapide;
    ui_fmt_t fmt;
} ui_item_t;

static int16_t horloge_edit;   /* heure en cours de reglage (minutes) */

static const ui_item_t items[] =
{
    { "Temp. cible",   &g_settings.temp_cible_x10,   150, 350, 5,  10, FMT_TEMP },
    { "Seuil humid.",  &g_settings.seuil_hum,        5,   95,  1,  5,  FMT_PCT },
    { "Duree arros.",  &g_settings.duree_arrosage_s, 1,   30,  1,  5,  FMT_SEC },
    { "Attente arros", &g_settings.attente_s,        10,  900, 10, 60, FMT_SEC },
    { "Arrosage man.", &g_settings.dose_s,           1,   10,  1,  2,  FMT_SEC },
    { "Seuil lumiere", &g_settings.seuil_lum,        0,   100, 5,  10, FMT_PCT },
    { "Debut jour",    &g_settings.debut_h,          0,   23,  1,  3,  FMT_HEURE },
    { "Fin jour",      &g_settings.fin_h,            0,   23,  1,  3,  FMT_HEURE },
    { "Heure",         &horloge_edit,                0,   1439, 1, 10, FMT_HORLOGE },
    { "Calib. sec",    &g_settings.calib_sec_mv,     0,   3300, 0, 0,  FMT_CALIB },
    { "Calib. humide", &g_settings.calib_hum_mv,     0,   3300, 0, 0,  FMT_CALIB },
    { "Lumiere LED",   &g_settings.led_intensite,    0,   100, 5,  10, FMT_PCT },
};
#define ITEM_COUNT     ((uint8_t)(sizeof(items) / sizeof(items[0])))
#define ITEM_QUITTER   ITEM_COUNT   /* derniere entree du menu */

static const char *const act_noms[ACT_COUNT] = { "POMPE", "VENTILO", "LED" };

static ui_state_t state = UI_PAGES;
static uint8_t page;
static uint8_t item;
static uint8_t act_sel;
static int16_t sauvegarde;        /* valeur avant reglage (pour annuler) */
static bool verrou;
static uint32_t dernier_appui_ms;
static uint32_t refresh_ms;
static uint32_t message_ms;
static const char *message;
static char lcd_cache[LCD_ROWS][LCD_COLS + 1];

/* ---------- formatage ---------- */

static void fmt_temp(char *buf, size_t n, int16_t x10)
{
    int16_t a = (x10 < 0) ? (int16_t)-x10 : x10;
    snprintf(buf, n, "%s%d.%d", (x10 < 0) ? "-" : "", a / 10, a % 10);
}

static void fmt_valeur(char *buf, size_t n, const ui_item_t *it, int16_t v)
{
    char t[8];
    switch (it->fmt)
    {
    case FMT_TEMP:    fmt_temp(t, sizeof(t), v); snprintf(buf, n, "%s C", t); break;
    case FMT_PCT:     snprintf(buf, n, "%d %%", v); break;
    case FMT_SEC:     snprintf(buf, n, "%d s", v); break;
    case FMT_HEURE:   snprintf(buf, n, "%02d h", v); break;
    case FMT_HORLOGE: snprintf(buf, n, "%02d:%02d", v / 60, v % 60); break;
    case FMT_CALIB:
    default:          snprintf(buf, n, "%d mV", v); break;
    }
}

/* Ecrit une ligne seulement si elle a change (evite le scintillement) */
static void ui_ligne(uint8_t row, const char *txt)
{
    char l[LCD_COLS + 1];
    snprintf(l, sizeof(l), "%-16s", txt);
    if (strcmp(l, lcd_cache[row]) != 0)
    {
        strcpy(lcd_cache[row], l);
        lcd_write_line(row, l);
    }
}

/* Place un texte aligne a droite dans une ligne de 16 caracteres */
static void a_droite(char *ligne, const char *txt)
{
    size_t len = strlen(txt);
    size_t cur = strlen(ligne);
    while (cur < LCD_COLS)
    {
        ligne[cur++] = ' ';
    }
    ligne[LCD_COLS] = '\0';
    if (len <= LCD_COLS)
    {
        memcpy(&ligne[LCD_COLS - len], txt, len);
    }
}

static const char *mode_texte(void)
{
    switch (serre_get_mode())
    {
    case SERRE_AUTO:   return "AUTO";
    case SERRE_MANUEL: return "MANU";
    default:           return "DEF";
    }
}

static const char *on_off(bool on)
{
    return on ? "ON" : "OFF";
}

/* ---------- affichage ---------- */

static void afficher_page(char *l1, char *l2)
{
    char t[8];
    uint16_t now;

    switch (page)
    {
    case 0:   /* principal */
        if (serre_temp_valid())
        {
            fmt_temp(t, sizeof(t), serre_temp_x10());
        }
        else
        {
            strcpy(t, "--.-");
        }
        if (serre_sol_present())
        {
            snprintf(l1, 17, "T:%sC  H:%u%%", t, serre_humidite());
        }
        else
        {
            snprintf(l1, 17, "T:%sC  H:ERR", t);
        }
        fmt_temp(t, sizeof(t), g_settings.temp_cible_x10);
        snprintf(l2, 17, "Tc:%sC", t);
        a_droite(l2, mode_texte());
        break;

    case 1:   /* actionneurs */
        snprintf(l1, 17, "POMPE:%-3s V:%s", on_off(serre_act_is_on(ACT_POMPE)),
                 on_off(serre_act_is_on(ACT_VENTILO)));
        snprintf(l2, 17, "LED:%u%%", serre_led_percent());
        break;

    case 2:   /* horloge */
        now = clock_get_minutes();
        snprintf(l1, 17, "Heure %02u:%02u", now / 60U, now % 60U);
        snprintf(l2, 17, "Jour %02dh-%02dh", g_settings.debut_h, g_settings.fin_h);
        break;

    case 3:   /* lumiere */
    default:
    {
        snprintf(l1, 17, "Coul:%s", lighting_nom_couleur(serre_spectre()));
        if (serre_lumiere() >= 0)
        {
            snprintf(l2, 17, "LED:%u%% Lum:%d%%", serre_intensite_max(), serre_lumiere());
        }
        else
        {
            snprintf(l2, 17, "LED:%u%% Lum:--", serre_intensite_max());
        }
        break;
    }
    }

    /* page n/4 en bas a droite des pages 2 a 4 (la page 1 affiche le mode) */
    if (page != 0U)
    {
        char p[4];
        snprintf(p, sizeof(p), "%u/4", page + 1U);
        if (strlen(l1) <= 12U)
        {
            a_droite(l1, p);
        }
    }
}

static void afficher(void)
{
    char l1[LCD_COLS + 1] = "";
    char l2[LCD_COLS + 1] = "";
    char v[12];

    if ((serre_get_mode() == SERRE_DEFAUT) &&
        !(serre_defaut_sol() && ((state == UI_MENU) || (state == UI_EDIT) || (state == UI_CONFIRM))))
    {
        ui_ligne(0U, "!! DEFAUT !!");
        ui_ligne(1U, serre_defaut_texte());
        return;
    }

    switch (state)
    {
    case UI_PAGES:
        afficher_page(l1, l2);
        break;

    case UI_MANUEL:
        snprintf(l1, sizeof(l1), "MANUEL >%s", act_noms[act_sel]);
        if (serre_temp_valid())
        {
            char t[8];
            fmt_temp(t, sizeof(t), serre_temp_x10());
            snprintf(l2, sizeof(l2), "%-3s     T:%sC", on_off(serre_act_is_on((serre_act_t)act_sel)), t);
        }
        else
        {
            snprintf(l2, sizeof(l2), "%s", on_off(serre_act_is_on((serre_act_t)act_sel)));
        }
        break;

    case UI_MENU:
        if (item == ITEM_QUITTER)
        {
            snprintf(l1, sizeof(l1), "%2u.Quitter", ITEM_COUNT + 1U);
        }
        else
        {
            snprintf(l1, sizeof(l1), "%2u.%s", item + 1U, items[item].nom);
            int16_t val = *items[item].valeur;
            if (items[item].fmt == FMT_HORLOGE)
            {
                val = (int16_t)clock_get_minutes();
            }
            fmt_valeur(v, sizeof(v), &items[item], val);
            snprintf(l2, sizeof(l2), "   %s", v);
        }
        if ((message != NULL) && (tick_elapsed(message_ms) < UI_MESSAGE_MS))
        {
            snprintf(l2, sizeof(l2), "%s", message);
        }
        break;

    case UI_EDIT:
        snprintf(l1, sizeof(l1), "%2u.%s", item + 1U, items[item].nom);
        if (items[item].fmt == FMT_CALIB)
        {
            snprintf(l2, sizeof(l2), "Mesure:%u mV", serre_sol_mv());
        }
        else
        {
            fmt_valeur(v, sizeof(v), &items[item], *items[item].valeur);
            snprintf(l2, sizeof(l2), "<  %s", v);
            a_droite(l2, ">");
        }
        break;

    case UI_CONFIRM:
    default:
        snprintf(l1, sizeof(l1), "Sauvegarder ?");
        snprintf(l2, sizeof(l2), "<Non");
        a_droite(l2, "Oui>");
        break;
    }

    /* Verrouillage : # en haut a droite */
    if (verrou)
    {
        a_droite(l1, "#");
    }

    ui_ligne(0U, l1);
    ui_ligne(1U, l2);
}

/* ---------- actions ---------- */

static void menu_ouvrir(void)
{
    state = UI_MENU;
    item = 0U;
    message = NULL;
}

static void menu_fermer(void)
{
    state = (serre_get_mode() == SERRE_MANUEL) ? UI_MANUEL : UI_PAGES;
    page = 0U;
}

static void reglage_entrer(void)
{
    if (items[item].fmt == FMT_HORLOGE)
    {
        horloge_edit = (int16_t)clock_get_minutes();
    }
    sauvegarde = *items[item].valeur;
    state = UI_EDIT;
}

static void reglage_annuler(void)
{
    *items[item].valeur = sauvegarde;
    state = UI_MENU;
}

static void reglage_modifier(int16_t delta)
{
    const ui_item_t *it = &items[item];
    int32_t v = (int32_t)*it->valeur + delta;

    if (it->fmt == FMT_HORLOGE)
    {
        /* l'heure boucle : 23:59 -> 00:00 */
        v = (v + 1440) % 1440;
    }
    else
    {
        if (v < it->min)
        {
            v = it->min;
        }
        if (v > it->max)
        {
            v = it->max;
        }
    }
    *it->valeur = (int16_t)v;
}

static void reglage_enregistrer(void)
{
    const ui_item_t *it = &items[item];

    if (it->fmt == FMT_CALIB)
    {
        *it->valeur = (int16_t)serre_sol_mv();
    }

    if (it->fmt == FMT_HORLOGE)
    {
        clock_set_minutes((uint16_t)horloge_edit);
        message = "Heure reglee";
    }
    else if (settings_save() == 0)
    {
        message = "Enregistre";
    }
    else
    {
        message = "ERREUR flash";
    }
    printf("[UI] %s : %s\n", it->nom, message);
    message_ms = tick_get_ms();
    state = UI_MENU;
}

/* ---------- gestion des boutons ---------- */

static void ui_boutons(void)
{
    button_event_t ev[BTN_COUNT];
    bool appui = false;

    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; i++)
    {
        ev[i] = button_get_event((button_id_t)i);
        if (ev[i] != BUTTON_EVENT_NONE)
        {
            appui = true;
        }
    }
    if (!appui)
    {
        return;
    }
    dernier_appui_ms = tick_get_ms();

    button_event_t mode_ev = ev[BTN_ID_MODE];
    button_event_t menu_ev = ev[BTN_ID_MENU];
    button_event_t g = ev[BTN_ID_GAUCHE];
    button_event_t d = ev[BTN_ID_DROITE];

    /* En defaut : aucune commande, sauf defaut capteur de sol (MENU reste utilisable pour le calibrer) */
    if ((serre_get_mode() == SERRE_DEFAUT) && !serre_defaut_sol())
    {
        return;
    }

    /* Verrouillage : seul un appui long sur AUTO/MANU est pris en compte (pages et manuel) */
    if ((mode_ev == BUTTON_EVENT_LONG) && ((state == UI_PAGES) || (state == UI_MANUEL)))
    {
        verrou = !verrou;
        printf("[UI] %s\n", verrou ? "Verrouille" : "Deverrouille");
        return;
    }
    if (verrou)
    {
        return;
    }

    switch (state)
    {
    case UI_PAGES:
        if (mode_ev == BUTTON_EVENT_SHORT)
        {
            serre_toggle_mode();
            if (serre_get_mode() == SERRE_MANUEL)
            {
                state = UI_MANUEL;
                act_sel = 0U;
            }
        }
        else if (menu_ev == BUTTON_EVENT_SHORT)
        {
            menu_ouvrir();
        }
        else if (g == BUTTON_EVENT_SHORT)
        {
            page = (uint8_t)((page + UI_PAGE_COUNT - 1U) % UI_PAGE_COUNT);
        }
        else if (d == BUTTON_EVENT_SHORT)
        {
            page = (uint8_t)((page + 1U) % UI_PAGE_COUNT);
        }
        else if (d == BUTTON_EVENT_LONG)
        {
            serre_dose();
        }
        break;

    case UI_MANUEL:
        if (mode_ev == BUTTON_EVENT_SHORT)
        {
            serre_toggle_mode();
            state = UI_PAGES;
            page = 0U;
        }
        else if (menu_ev == BUTTON_EVENT_SHORT)
        {
            serre_manual_toggle((serre_act_t)act_sel);
        }
        else if (g == BUTTON_EVENT_SHORT)
        {
            act_sel = (uint8_t)((act_sel + ACT_COUNT - 1U) % ACT_COUNT);
        }
        else if (d == BUTTON_EVENT_SHORT)
        {
            act_sel = (uint8_t)((act_sel + 1U) % ACT_COUNT);
        }
        else if (d == BUTTON_EVENT_LONG)
        {
            serre_dose();
        }
        break;

    case UI_MENU:
        if (mode_ev == BUTTON_EVENT_SHORT)
        {
            menu_fermer();
        }
        else if (menu_ev == BUTTON_EVENT_SHORT)
        {
            if (item == ITEM_QUITTER)
            {
                menu_fermer();
            }
            else
            {
                reglage_entrer();
            }
        }
        else if (g == BUTTON_EVENT_SHORT)
        {
            item = (uint8_t)((item + ITEM_COUNT) % (ITEM_COUNT + 1U));
            message = NULL;
        }
        else if (d == BUTTON_EVENT_SHORT)
        {
            item = (uint8_t)((item + 1U) % (ITEM_COUNT + 1U));
            message = NULL;
        }
        break;

    case UI_EDIT:
        if (mode_ev == BUTTON_EVENT_SHORT)
        {
            reglage_annuler();
        }
        else if (menu_ev == BUTTON_EVENT_SHORT)
        {
            state = UI_CONFIRM;
        }
        else if (g == BUTTON_EVENT_SHORT)
        {
            reglage_modifier((int16_t)-items[item].pas);
        }
        else if ((g == BUTTON_EVENT_LONG) || (g == BUTTON_EVENT_REPEAT))
        {
            reglage_modifier((int16_t)-items[item].pas_rapide);
        }
        else if (d == BUTTON_EVENT_SHORT)
        {
            reglage_modifier(items[item].pas);
        }
        else if ((d == BUTTON_EVENT_LONG) || (d == BUTTON_EVENT_REPEAT))
        {
            reglage_modifier(items[item].pas_rapide);
        }
        break;

    case UI_CONFIRM:
    default:
        if (d == BUTTON_EVENT_SHORT)
        {
            reglage_enregistrer();
        }
        else if ((g == BUTTON_EVENT_SHORT) || (mode_ev == BUTTON_EVENT_SHORT))
        {
            reglage_annuler();
            message = "Annule";
            message_ms = tick_get_ms();
        }
        break;
    }
}

/* ---------- interface publique ---------- */

void ui_init(void)
{
    button_init();
    lcd_init();
    memset(lcd_cache, 0, sizeof(lcd_cache));

    ui_ligne(0U, "Serre intellig.");
    ui_ligne(1U, "Demarrage...");
    tick_delay_ms(1000U);

    dernier_appui_ms = tick_get_ms();
    refresh_ms = tick_get_ms();
}

void ui_step(void)
{
    ui_boutons();
    serre_set_menu_actif((state == UI_MENU) || (state == UI_EDIT) || (state == UI_CONFIRM));

    /* Le mode de la serre peut changer seul (defaut, fin de defaut) */
    serre_mode_t m = serre_get_mode();
    if ((m == SERRE_MANUEL) && (state == UI_PAGES))
    {
        state = UI_MANUEL;
    }
    else if ((m == SERRE_AUTO) && (state == UI_MANUEL))
    {
        state = UI_PAGES;
    }

    /* Delais sans appui */
    uint32_t inactif = tick_elapsed(dernier_appui_ms);
    if ((state == UI_PAGES) && (page != 0U) && (inactif >= UI_PAGE_TIMEOUT_MS))
    {
        page = 0U;
    }
    if (((state == UI_MENU) || (state == UI_EDIT) || (state == UI_CONFIRM)) && (inactif >= UI_MENU_TIMEOUT_MS))
    {
        if (state != UI_MENU)
        {
            *items[item].valeur = sauvegarde;
        }
        menu_fermer();
    }

    if (tick_elapsed(refresh_ms) >= UI_REFRESH_MS)
    {
        refresh_ms = tick_get_ms();
        afficher();
    }
}
