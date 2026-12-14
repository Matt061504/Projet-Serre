/**
 * @file    pot.c
 * @brief   Potentiometres de reglage de la lumiere.
 */
#include "pot.h"
#include "analog_in.h"

typedef struct
{
    uint16_t samples[POT_FILTER_SIZE];
    uint8_t index;
    uint8_t percent;     /* valeur retenue apres zone morte */
    bool changed;
} pot_state_t;

static const analog_id_t pot_input[POT_COUNT] =
{
    [POT_LED]     = ANALOG_POT_LED,
    [POT_SPECTRE] = ANALOG_POT_SPECTRE,
};

static pot_state_t pot_state[POT_COUNT];

void pot_init(void)
{
    uint16_t raw = 0U;

    for (uint8_t p = 0; p < (uint8_t)POT_COUNT; p++)
    {
        (void)analog_read_raw(pot_input[p], &raw);
        for (uint8_t i = 0; i < POT_FILTER_SIZE; i++)
        {
            pot_state[p].samples[i] = raw;
        }
        pot_state[p].index = 0U;
        pot_state[p].percent = (uint8_t)(((uint32_t)raw * 100U) / ANALOG_FULL_SCALE);
        pot_state[p].changed = true;
    }
}

void pot_update(void)
{
    for (uint8_t p = 0; p < (uint8_t)POT_COUNT; p++)
    {
        pot_state_t *s = &pot_state[p];
        uint16_t raw;
        uint32_t sum = 0U;

        if (analog_read_raw(pot_input[p], &raw) != 0)
        {
            continue;
        }

        /* Moyenne glissante */
        s->samples[s->index] = raw;
        s->index = (uint8_t)((s->index + 1U) % POT_FILTER_SIZE);
        for (uint8_t i = 0; i < POT_FILTER_SIZE; i++)
        {
            sum += s->samples[i];
        }
        uint8_t pct = (uint8_t)(((sum / POT_FILTER_SIZE) * 100U) / ANALOG_FULL_SCALE);

        /* Zone morte : on ne retient que les vrais mouvements (et les butees) */
        uint8_t diff = (pct > s->percent) ? (uint8_t)(pct - s->percent) : (uint8_t)(s->percent - pct);
        if ((diff > POT_DEADBAND_PCT) || ((pct == 0U || pct == 100U) && (pct != s->percent)))
        {
            s->percent = pct;
            s->changed = true;
        }
    }
}

uint8_t pot_get_percent(pot_id_t id)
{
    return (id < POT_COUNT) ? pot_state[id].percent : 0U;
}

bool pot_has_changed(pot_id_t id)
{
    if (id >= POT_COUNT)
    {
        return false;
    }
    bool c = pot_state[id].changed;
    pot_state[id].changed = false;
    return c;
}
