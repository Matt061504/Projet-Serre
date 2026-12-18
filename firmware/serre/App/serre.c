/**
 * @file    serre.c
 * @brief   Logique de la serre.
 *
 * AUTO   : ventilateur par hysteresis autour de la temperature cible,
 *          cycle d'arrosage (arrosage -> attente d'absorption -> nouvelle mesure),
 *          eclairage entre debut et fin du jour (RTC) avec lever / coucher progressifs.
 * MANUEL : actionneurs pilotes depuis l'ecran, securites toujours actives.
 * DEFAUT : capteur de temperature hors plage ou surchauffe -> pompe coupee,
 *          LED rouge clignotante. Retour automatique au mode precedent quand le defaut disparait.
 */
#include "serre.h"
#include "settings.h"
#include "clock.h"
#include "tick.h"
#include "analog_in.h"
#include "pot.h"
#include "motodriver.h"
#include "lighting.h"
#include <stdio.h>

#define MESURE_PERIOD_MS     500U
#define DEMARRAGE_ECART_MS   200U    /* ecart entre deux demarrages de moteur (appel de courant) */
#define TEMP_MV_MIN          300U    /* -20 degC : en dessous, capteur debranche ou en defaut */
#define TEMP_MV_MAX          1500U   /* 100 degC */
#define SOL_MV_MIN           200U    /* en dessous : capteur de sol debranche (entree a ~0 V) */
#define SOL_HUM_MAX          95U     /* au-dessus : mesure incoherente -> erreur capteur */

typedef enum
{
    ARROSAGE_ATTENTE_SEC = 0,  /* surveille l'humidite */
    ARROSAGE_EN_COURS,
    ARROSAGE_ABSORPTION
} arrosage_t;

typedef enum
{
    DEFAUT_AUCUN = 0,
    DEFAUT_CAPTEUR_TEMP,
    DEFAUT_SURCHAUFFE,
    DEFAUT_CAPTEUR_SOL
} defaut_t;

static serre_mode_t mode = SERRE_AUTO;
static serre_mode_t mode_avant_defaut = SERRE_AUTO;
static defaut_t defaut = DEFAUT_AUCUN;

/* mesures */
static uint32_t mesure_ms;
static bool temp_ok;
static int16_t temp_x10;
static uint16_t sol_mv;
static uint8_t humidite;
static bool sol_ok;
static bool menu_actif;              /* menu ouvert : defaut capteur de sol ignore (calibration) */
static bool sol_ok_affiche = true;   /* evite de repeter le message */
static int16_t lumiere = -1;

/* commandes demandees (avant securites) */
static bool cmd[ACT_COUNT];
static bool manuel[ACT_COUNT];

/* pompe */
static bool pompe_active;
static uint32_t pompe_start_ms;
static uint32_t pompe_duree_ms;

/* arrosage automatique */
static arrosage_t arrosage = ARROSAGE_ATTENTE_SEC;
static uint32_t absorption_start_ms;

/* moteurs */
static uint32_t dernier_demarrage_ms;

/* eclairage */
static uint8_t led_percent;
static uint8_t led_spectre_applique = 0xFFU;
static uint8_t led_percent_applique = 0xFFU;
static bool led_defaut_on;

/* ---------- mesures ---------- */

static void serre_mesurer(void)
{
    uint16_t mv = 0U;

    temp_ok = (analog_read_mv(ANALOG_TEMP, &mv) == 0) && (mv >= TEMP_MV_MIN) && (mv <= TEMP_MV_MAX);
    /* TMP235 : 500 mV a 0 degC, 10 mV / degC */
    temp_x10 = (int16_t)((int32_t)mv - 500);

    if (analog_read_mv(ANALOG_SOIL, &sol_mv) != 0)
    {
        sol_mv = 0U;
    }


    /* Humidite : 0 % a la tension "sec", 100 % a la tension "humide" (le capteur baisse quand c'est humide) */
    int32_t sec = g_settings.calib_sec_mv;
    int32_t hum = g_settings.calib_hum_mv;
    int32_t pct = 0;
    if (sec != hum)
    {
        pct = ((sec - (int32_t)sol_mv) * 100) / (sec - hum);
    }
    if (pct < 0)
    {
        pct = 0;
    }
    if (pct > 100)
    {
        pct = 100;
    }
    humidite = (uint8_t)pct;

    /* Erreur capteur : entree a ~0 V (debranche) ou humidite > 95 % (incoherent) */
    sol_ok = (sol_mv >= SOL_MV_MIN) && (humidite <= SOL_HUM_MAX);
    if (sol_ok != sol_ok_affiche)
    {
        sol_ok_affiche = sol_ok;
        if (sol_ok)
        {
            printf("[SERRE] Capteur de sol OK\n");
        }
        else
        {
            printf("[SERRE] ERREUR capteur de sol (%u mV, %u%%) : arrosage auto bloque\n", sol_mv, humidite);
        }
    }

#if ANALOG_LUMI_PRESENT
    uint16_t lmv = 0U;
    if (analog_read_mv(ANALOG_LUMI, &lmv) == 0)
    {
        lumiere = (int16_t)(((uint32_t)lmv * 100U) / ANALOG_VREF_MV);
    }
#else
    lumiere = -1;
#endif
}

static void serre_surveiller_defauts(void)
{
    defaut_t d = DEFAUT_AUCUN;

    if (!temp_ok)
    {
        d = DEFAUT_CAPTEUR_TEMP;
    }
    else if ((temp_x10 > SERRE_SURCHAUFFE_X10) ||
             ((defaut == DEFAUT_SURCHAUFFE) && (temp_x10 > (SERRE_SURCHAUFFE_X10 - 20))))
    {
        /* hysteresis : sortie de surchauffe sous 38 degC */
        d = DEFAUT_SURCHAUFFE;
    }
    else if (!sol_ok && !menu_actif)
    {
        /* capteur de sol debranche ou humidite > 95 % */
        d = DEFAUT_CAPTEUR_SOL;
    }

    if ((d != DEFAUT_AUCUN) && (mode != SERRE_DEFAUT))
    {
        mode_avant_defaut = mode;
        mode = SERRE_DEFAUT;
        printf("[SERRE] DEFAUT : %s\n", (d == DEFAUT_CAPTEUR_TEMP) ? "capteur temperature" :
                                         ((d == DEFAUT_SURCHAUFFE) ? "surchauffe" : "capteur de sol"));
    }
    else if ((d == DEFAUT_AUCUN) && (mode == SERRE_DEFAUT))
    {
        mode = mode_avant_defaut;
        printf("[SERRE] Fin du defaut\n");
    }
    defaut = d;
}

/* ---------- pompe ---------- */

static void pompe_demarrer(uint32_t duree_ms)
{
    if (duree_ms > SERRE_POMPE_MAX_MS)
    {
        duree_ms = SERRE_POMPE_MAX_MS;
    }
    pompe_active = true;
    pompe_start_ms = tick_get_ms();
    pompe_duree_ms = duree_ms;
}

static void pompe_arreter(void)
{
    pompe_active = false;
    manuel[ACT_POMPE] = false;
}

static void pompe_surveiller(void)
{
    if (pompe_active && (tick_elapsed(pompe_start_ms) >= pompe_duree_ms))
    {
        pompe_active = false;
        manuel[ACT_POMPE] = false;
    }
}

/* ---------- eclairage ---------- */

/* Facteur 0..100 % selon l'heure : 0 la nuit, rampe de SERRE_RAMPE_MIN minutes au lever et au coucher */
static uint8_t eclairage_facteur(void)
{
    uint16_t debut = (uint16_t)(g_settings.debut_h * 60);
    uint16_t fin = (uint16_t)(g_settings.fin_h * 60);
    if (debut == fin)
    {
        return 0U;
    }

    uint16_t now = clock_get_minutes();
    uint16_t duree = (uint16_t)((fin + 1440U - debut) % 1440U);   /* gere un jour a cheval sur minuit */
    uint16_t pos = (uint16_t)((now + 1440U - debut) % 1440U);
    if (pos >= duree)
    {
        return 0U;
    }

    uint16_t reste = (uint16_t)(duree - pos);
    uint16_t bord = (pos < reste) ? pos : reste;
    if (bord >= SERRE_RAMPE_MIN)
    {
        return 100U;
    }
    return (uint8_t)((bord * 100U) / SERRE_RAMPE_MIN);
}

static uint8_t eclairage_auto(void)
{
    uint32_t i = ((uint32_t)g_settings.led_intensite * eclairage_facteur()) / 100U;

#if ANALOG_LUMI_PRESENT
    /* Complement de lumiere : proportionnel au manque sous le seuil */
    if ((lumiere >= 0) && (g_settings.seuil_lum > 0))
    {
        if (lumiere >= g_settings.seuil_lum)
        {
            i = 0U;
        }
        else
        {
            i = (i * (uint32_t)(g_settings.seuil_lum - lumiere)) / (uint32_t)g_settings.seuil_lum;
        }
    }
#endif
    return (uint8_t)i;
}

static void eclairage_appliquer(void)
{
    if (mode == SERRE_DEFAUT)
    {
        /* LED rouge clignotante (1 Hz) */
        bool on = ((tick_get_ms() / 500U) % 2U) == 0U;
        if (on != led_defaut_on)
        {
            led_defaut_on = on;
            lighting_set_rgb(on ? 255U : 0U, 0U, 0U);
        }
        led_percent = 0U;
        led_percent_applique = 0xFFU;   /* force la mise a jour a la sortie du defaut */
        return;
    }

    uint8_t spectre = pot_get_percent(POT_SPECTRE);
    if ((led_percent != led_percent_applique) || (spectre != led_spectre_applique))
    {
        lighting_set(led_percent, spectre);
        led_percent_applique = led_percent;
        led_spectre_applique = spectre;
    }
}

/* ---------- regulation ---------- */

static void regulation_auto(void)
{
    int16_t tc = g_settings.temp_cible_x10;

    /* Ventilateur : ON au-dessus de Tc + 2, OFF sous Tc + 1 */
    if (temp_x10 > tc + 20)
    {
        cmd[ACT_VENTILO] = true;
    }
    else if (temp_x10 < tc + 10)
    {
        cmd[ACT_VENTILO] = false;
    }

    /* Arrosage : sec -> arrosage -> absorption -> nouvelle mesure */
    switch (arrosage)
    {
    case ARROSAGE_ATTENTE_SEC:
        if (sol_ok && (humidite < (uint8_t)g_settings.seuil_hum))
        {
            pompe_demarrer((uint32_t)g_settings.duree_arrosage_s * 1000U);
            arrosage = ARROSAGE_EN_COURS;
            printf("[SERRE] Arrosage auto (humidite %u%%)\n", humidite);
        }
        break;

    case ARROSAGE_EN_COURS:
        if (!pompe_active)
        {
            absorption_start_ms = tick_get_ms();
            arrosage = ARROSAGE_ABSORPTION;
        }
        break;

    case ARROSAGE_ABSORPTION:
    default:
        if (tick_elapsed(absorption_start_ms) >= ((uint32_t)g_settings.attente_s * 1000U))
        {
            arrosage = ARROSAGE_ATTENTE_SEC;
        }
        break;
    }

    led_percent = eclairage_auto();
}

static void regulation_manuel(void)
{
    cmd[ACT_VENTILO] = manuel[ACT_VENTILO];
    led_percent = manuel[ACT_LED] ? (uint8_t)g_settings.led_intensite : 0U;
}

/* Applique les commandes aux sorties avec les securites */
static void sorties_appliquer(void)
{
    bool pompe = pompe_active;
    bool ventilo = cmd[ACT_VENTILO];

    if (mode == SERRE_DEFAUT)
    {
        pompe = false;
        ventilo = (defaut == DEFAUT_SURCHAUFFE);   /* on ventile pour refroidir */
        pompe_arreter();
    }
    /* Demarrages decales de 200 ms entre pompe et ventilateur */
    if (pompe && !motodriver_is_on(MOTOR_PUMP))
    {
        if (tick_elapsed(dernier_demarrage_ms) >= DEMARRAGE_ECART_MS)
        {
            (void)motodriver_set(MOTOR_PUMP, true);
            dernier_demarrage_ms = tick_get_ms();
        }
    }
    else if (!pompe && motodriver_is_on(MOTOR_PUMP))
    {
        (void)motodriver_set(MOTOR_PUMP, false);
    }

    if (ventilo && !motodriver_is_on(MOTOR_FAN))
    {
        if (tick_elapsed(dernier_demarrage_ms) >= DEMARRAGE_ECART_MS)
        {
            (void)motodriver_set(MOTOR_FAN, true);
            dernier_demarrage_ms = tick_get_ms();
        }
    }
    else if (!ventilo && motodriver_is_on(MOTOR_FAN))
    {
        (void)motodriver_set(MOTOR_FAN, false);
    }

    /* Puissance reduite de l'eclairage pendant l'arrosage */
    if (pompe)
    {
        led_percent = (uint8_t)(led_percent / 2U);
    }
}

/* ---------- interface publique ---------- */

void serre_init(void)
{
    motodriver_init();
    if (analog_init() != 0)
    {
        printf("[SERRE] ERREUR initialisation ADC\n");
    }
    pot_init();
    lighting_init();

    for (uint8_t i = 0; i < (uint8_t)ACT_COUNT; i++)
    {
        cmd[i] = false;
        manuel[i] = false;
    }
    dernier_demarrage_ms = tick_get_ms();
    mesure_ms = tick_get_ms();
    serre_mesurer();
    serre_surveiller_defauts();
}

void serre_step(void)
{
    pot_update();

    if (tick_elapsed(mesure_ms) >= MESURE_PERIOD_MS)
    {
        mesure_ms = tick_get_ms();
        serre_mesurer();
        serre_surveiller_defauts();
    }

    pompe_surveiller();

    if (mode == SERRE_AUTO)
    {
        regulation_auto();
    }
    else if (mode == SERRE_MANUEL)
    {
        regulation_manuel();
    }

    sorties_appliquer();
    eclairage_appliquer();
}

serre_mode_t serre_get_mode(void)
{
    return mode;
}

void serre_toggle_mode(void)
{
    if (mode == SERRE_AUTO)
    {
        /* Passage en MANUEL : tout part a l'arret */
        mode = SERRE_MANUEL;
        for (uint8_t i = 0; i < (uint8_t)ACT_COUNT; i++)
        {
            manuel[i] = false;
        }
        pompe_arreter();
        printf("[SERRE] Mode MANUEL\n");
    }
    else if (mode == SERRE_MANUEL)
    {
        mode = SERRE_AUTO;
        pompe_arreter();
        arrosage = ARROSAGE_ATTENTE_SEC;
        printf("[SERRE] Mode AUTO\n");
    }
}

void serre_dose(void)
{
    if (mode == SERRE_DEFAUT)
    {
        return;
    }
    pompe_demarrer((uint32_t)g_settings.dose_s * 1000U);
    if (mode == SERRE_AUTO)
    {
        /* evite un arrosage auto juste apres la dose manuelle */
        arrosage = ARROSAGE_EN_COURS;
    }
    printf("[SERRE] Arrosage manuel %d s\n", g_settings.dose_s);
}

void serre_manual_toggle(serre_act_t act)
{
    if ((mode != SERRE_MANUEL) || (act >= ACT_COUNT))
    {
        return;
    }

    manuel[act] = !manuel[act];

    if (act == ACT_POMPE)
    {
        if (manuel[ACT_POMPE])
        {
            pompe_demarrer(SERRE_POMPE_MAX_MS);
        }
        else
        {
            pompe_arreter();
        }
    }
}

bool serre_act_is_on(serre_act_t act)
{
    switch (act)
    {
    case ACT_POMPE:     return motodriver_is_on(MOTOR_PUMP);
    case ACT_VENTILO:   return motodriver_is_on(MOTOR_FAN);
    case ACT_LED:       return (mode == SERRE_MANUEL) ? manuel[ACT_LED] : (led_percent > 0U);
    default:            return false;
    }
}

bool serre_temp_valid(void)       { return temp_ok; }
int16_t serre_temp_x10(void)      { return temp_x10; }
uint8_t serre_humidite(void)      { return humidite; }
uint16_t serre_sol_mv(void)       { return sol_mv; }
bool serre_sol_present(void)      { return sol_ok; }
bool serre_defaut_sol(void)       { return (mode == SERRE_DEFAUT) && (defaut == DEFAUT_CAPTEUR_SOL); }
void serre_set_menu_actif(bool actif) { menu_actif = actif; }
int16_t serre_lumiere(void)       { return lumiere; }
uint8_t serre_led_percent(void)   { return led_percent; }
uint8_t serre_spectre(void)       { return pot_get_percent(POT_SPECTRE); }
uint8_t serre_intensite_max(void) { return (uint8_t)g_settings.led_intensite; }

const char *serre_defaut_texte(void)
{
    switch (defaut)
    {
    case DEFAUT_CAPTEUR_TEMP: return "Capteur temp.";
    case DEFAUT_SURCHAUFFE:   return "Surchauffe >40C";
    case DEFAUT_CAPTEUR_SOL:  return "Capteur sol";
    default:                  return "";
    }
}
