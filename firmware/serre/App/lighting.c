/**
 * @file    lighting.c
 * @brief   Eclairage : conversion intensite + couleur (cercle chromatique) -> RGB.
 */
#include "lighting.h"
#include "rgb_led.h"

void lighting_init(void)
{
    rgb_led_init();
    rgb_led_set(0U, 0U, 0U);
}

/* Teinte 0..359 degres -> RGB pleine saturation (HSV avec S = V = 100 %) */
static void teinte_vers_rgb(uint16_t h, uint32_t *r, uint32_t *g, uint32_t *b)
{
    uint32_t f = ((uint32_t)(h % 60U) * 255U) / 60U;   /* progression dans le secteur */
    uint32_t q = 255U - f;

    switch (h / 60U)
    {
    case 0:  *r = 255U; *g = f;    *b = 0U;   break;   /* rouge -> jaune */
    case 1:  *r = q;    *g = 255U; *b = 0U;   break;   /* jaune -> vert */
    case 2:  *r = 0U;   *g = 255U; *b = f;    break;   /* vert -> cyan */
    case 3:  *r = 0U;   *g = q;    *b = 255U; break;   /* cyan -> bleu */
    case 4:  *r = f;    *g = 0U;   *b = 255U; break;   /* bleu -> magenta */
    default: *r = 255U; *g = 0U;   *b = q;    break;   /* magenta -> rouge */
    }
}

static uint16_t couleur_vers_teinte(uint8_t couleur)
{
    return (uint16_t)(((uint32_t)couleur * 359U) / LIGHTING_BLANC_PCT);
}

void lighting_set(uint8_t intensity, uint8_t couleur)
{
    uint32_t r, g, b;

    if (intensity > 100U)
    {
        intensity = 100U;
    }
    if (couleur > 100U)
    {
        couleur = 100U;
    }

    if (couleur >= LIGHTING_BLANC_PCT)
    {
        r = 255U;
        g = 255U;
        b = 255U;
    }
    else
    {
        teinte_vers_rgb(couleur_vers_teinte(couleur), &r, &g, &b);
    }

    /* Application de l'intensite */
    r = (r * intensity) / 100U;
    g = (g * intensity) / 100U;
    b = (b * intensity) / 100U;

    rgb_led_set((uint8_t)r, (uint8_t)g, (uint8_t)b);
}

void lighting_set_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    rgb_led_set(r, g, b);
}

const char *lighting_nom_couleur(uint8_t couleur)
{
    if (couleur >= LIGHTING_BLANC_PCT)
    {
        return "BLANC";
    }

    uint16_t h = couleur_vers_teinte(couleur);
    if (h < 15U)  { return "ROUGE"; }
    if (h < 45U)  { return "ORANGE"; }
    if (h < 75U)  { return "JAUNE"; }
    if (h < 150U) { return "VERT"; }
    if (h < 195U) { return "CYAN"; }
    if (h < 255U) { return "BLEU"; }
    if (h < 285U) { return "VIOLET"; }
    if (h < 340U) { return "ROSE"; }
    return "ROUGE";
}
