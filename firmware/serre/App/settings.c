/**
 * @file    settings.c
 * @brief   Reglages de la serre : valeurs par defaut, lecture et ecriture en flash.
 *
 * Page 31 de la flash (0x0800F800, 2 Ko), reservee dans le script de liens (FLASH = 62K).
 * Enregistrement : mot magique + reglages + somme de controle, programme par mots de 64 bits.
 */
#include "settings.h"
#include "main.h"
#include <string.h>

#define SETTINGS_FLASH_ADDR   0x0800F800UL
#define SETTINGS_FLASH_PAGE   31U
#define SETTINGS_MAGIC        0x53455233UL   /* "SER3" : ajout de la luminosite LED */

#define FLASH_KEY1            0x45670123UL
#define FLASH_KEY2            0xCDEF89ABUL
#define FLASH_SR_ERRORS       (FLASH_SR_OPERR | FLASH_SR_PROGERR | FLASH_SR_WRPERR | FLASH_SR_PGAERR | \
                               FLASH_SR_SIZERR | FLASH_SR_PGSERR | FLASH_SR_MISERR | FLASH_SR_FASTERR | \
                               FLASH_SR_RDERR | FLASH_SR_OPTVERR)

typedef union
{
    struct
    {
        uint32_t magic;
        settings_t s;
        uint32_t checksum;
    } rec;
    uint64_t words[4];   /* 32 octets : programmation par double mot */
} settings_record_t;

_Static_assert(sizeof(settings_record_t) == 32U, "settings_record_t : agrandir words[] si on ajoute des reglages");

settings_t g_settings;

static const settings_t settings_default =
{
    .temp_cible_x10   = 240,
    .seuil_hum        = 40,
    .duree_arrosage_s = 5,
    .attente_s        = 60,
    .dose_s           = 3,
    .seuil_lum        = 40,
    .debut_h          = 8,
    .fin_h            = 20,
    .calib_sec_mv     = 2500,
    .calib_hum_mv     = 1200,
    .led_intensite    = 80,
};

static uint32_t settings_checksum(const settings_t *s)
{
    /* FNV-1a 32 bits */
    const uint8_t *p = (const uint8_t *)s;
    uint32_t h = 2166136261UL;
    for (uint32_t i = 0; i < sizeof(settings_t); i++)
    {
        h ^= p[i];
        h *= 16777619UL;
    }
    return h;
}

static int in_range(int16_t v, int16_t min, int16_t max)
{
    return (v >= min) && (v <= max);
}

static int settings_valid(const settings_t *s)
{
    return in_range(s->temp_cible_x10, 150, 350) && in_range(s->seuil_hum, 5, 95) &&
           in_range(s->duree_arrosage_s, 1, 30) && in_range(s->attente_s, 10, 900) &&
           in_range(s->dose_s, 1, 10) && in_range(s->seuil_lum, 0, 100) &&
           in_range(s->debut_h, 0, 23) && in_range(s->fin_h, 0, 23) &&
           in_range(s->calib_sec_mv, 0, 3300) && in_range(s->calib_hum_mv, 0, 3300) &&
           in_range(s->led_intensite, 0, 100);
}

void settings_init(void)
{
    const settings_record_t *f = (const settings_record_t *)SETTINGS_FLASH_ADDR;

    if ((f->rec.magic == SETTINGS_MAGIC) &&
        (f->rec.checksum == settings_checksum(&f->rec.s)) &&
        settings_valid(&f->rec.s))
    {
        g_settings = f->rec.s;
    }
    else
    {
        g_settings = settings_default;
    }
}

/* ---------- acces flash (registres, pas de driver LL pour la flash) ---------- */

static void flash_wait(void)
{
    while ((FLASH->SR & (FLASH_SR_BSY1 | FLASH_SR_CFGBSY)) != 0U)
    {
    }
}

static int flash_unlock(void)
{
    if ((FLASH->CR & FLASH_CR_LOCK) != 0U)
    {
        FLASH->KEYR = FLASH_KEY1;
        FLASH->KEYR = FLASH_KEY2;
    }
    return ((FLASH->CR & FLASH_CR_LOCK) != 0U) ? -1 : 0;
}

static int flash_erase_page(uint32_t page)
{
    flash_wait();
    FLASH->SR = FLASH_SR_ERRORS | FLASH_SR_EOP;   /* effacement des drapeaux (ecriture de 1) */

    FLASH->CR = (FLASH->CR & ~FLASH_CR_PNB_Msk) | FLASH_CR_PER | (page << FLASH_CR_PNB_Pos);
    FLASH->CR |= FLASH_CR_STRT;
    flash_wait();
    FLASH->CR &= ~(FLASH_CR_PER | FLASH_CR_PNB_Msk);

    return ((FLASH->SR & FLASH_SR_ERRORS) != 0U) ? -1 : 0;
}

static int flash_program(uint32_t addr, const uint64_t *data, uint32_t count)
{
    int ret = 0;

    for (uint32_t i = 0; (i < count) && (ret == 0); i++)
    {
        flash_wait();
        FLASH->SR = FLASH_SR_ERRORS | FLASH_SR_EOP;
        FLASH->CR |= FLASH_CR_PG;

        /* double mot : poids faible puis poids fort, adresses consecutives */
        *(volatile uint32_t *)(addr + (i * 8U)) = (uint32_t)data[i];
        __ISB();
        *(volatile uint32_t *)(addr + (i * 8U) + 4U) = (uint32_t)(data[i] >> 32);

        flash_wait();
        FLASH->CR &= ~FLASH_CR_PG;

        if ((FLASH->SR & FLASH_SR_ERRORS) != 0U)
        {
            ret = -1;
        }
    }
    return ret;
}

int settings_save(void)
{
    settings_record_t r;
    int ret;

    memset(&r, 0xFF, sizeof(r));
    r.rec.magic = SETTINGS_MAGIC;
    r.rec.s = g_settings;
    r.rec.checksum = settings_checksum(&g_settings);

    /* Rien a faire si la flash contient deja ces reglages */
    if (memcmp((const void *)SETTINGS_FLASH_ADDR, &r, sizeof(r)) == 0)
    {
        return 0;
    }

    if (flash_unlock() != 0)
    {
        return -1;
    }

    ret = flash_erase_page(SETTINGS_FLASH_PAGE);
    if (ret == 0)
    {
        ret = flash_program(SETTINGS_FLASH_ADDR, r.words, sizeof(r.words) / sizeof(r.words[0]));
    }

    FLASH->CR |= FLASH_CR_LOCK;
    return ret;
}
