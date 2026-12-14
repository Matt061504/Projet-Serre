/**
 * @file    button.c
 * @brief   Gestion des 4 boutons poussoirs (actifs a l'etat bas, pull-up interne).
 */
#include "button.h"
#include "main.h"

typedef struct
{
    GPIO_TypeDef *port;
    uint32_t pin;
} button_hw_t;

typedef struct
{
    bool stable_pressed;       /* etat valide apres anti-rebond */
    uint8_t debounce_count;    /* nombre de lectures differentes de l'etat stable */
    uint16_t hold_ms;          /* duree de l'appui en cours */
    uint16_t next_repeat_ms;   /* prochaine echeance de repetition */
    bool long_sent;            /* appui long deja signale */
    button_event_t event;      /* evenement en attente de lecture */
} button_state_t;

/* Correspondance bouton -> broche (labels definis dans CubeMX) */
static const button_hw_t button_hw[BTN_COUNT] =
{
    /* Cablage du 11/12 (boutons simples) : les labels CubeMX ne correspondent plus aux fonctions */
    [BTN_ID_MODE]     = { BTN_MODE_GPIO_Port,     BTN_MODE_Pin },     /* AUTO/MANU : D2 (PA15) */
    [BTN_ID_MENU]     = { BTN_GAUCHE_GPIO_Port,   BTN_GAUCHE_Pin },   /* MENU      : A5 (PA11) */
    [BTN_ID_GAUCHE]   = { BTN_DROITE_GPIO_Port,   BTN_DROITE_Pin },   /* GAUCHE    : D3 (PB1)  */
    [BTN_ID_DROITE]   = { BTN_MENU_GPIO_Port,     BTN_MENU_Pin },     /* DROITE    : D4 (PA10) */
};

static button_state_t button_state[BTN_COUNT];

#define BUTTON_DEBOUNCE_SAMPLES  (BUTTON_DEBOUNCE_MS / BUTTON_PERIOD_MS)

/* Lecture brute : true si le bouton est enfonce */
static bool button_read_raw(button_id_t id)
{
    bool level = (LL_GPIO_IsInputPinSet(button_hw[id].port, button_hw[id].pin) != 0U);
#if BUTTON_ACTIVE_HIGH
    return level;
#else
    return !level;
#endif
}

void button_init(void)
{
    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; i++)
    {
        /* Force le mode entree (PA6 etait une entree analogique du potentiometre P1) */
        LL_GPIO_SetPinMode(button_hw[i].port, button_hw[i].pin, LL_GPIO_MODE_INPUT);

#if BUTTON_ACTIVE_HIGH
        /* Pull-down interne : entree a 0 si le module est debranche */
        LL_GPIO_SetPinPull(button_hw[i].port, button_hw[i].pin, LL_GPIO_PULL_DOWN);
#else
        /* Pull-up interne : le bouton tire la broche a GND */
        LL_GPIO_SetPinPull(button_hw[i].port, button_hw[i].pin, LL_GPIO_PULL_UP);
#endif

        button_state[i].stable_pressed = false;
        button_state[i].debounce_count = 0U;
        button_state[i].hold_ms = 0U;
        button_state[i].next_repeat_ms = 0U;
        button_state[i].long_sent = false;
        button_state[i].event = BUTTON_EVENT_NONE;
    }
}

void button_update(void)
{
    for (uint8_t i = 0; i < (uint8_t)BTN_COUNT; i++)
    {
        button_state_t *s = &button_state[i];
        bool raw = button_read_raw((button_id_t)i);

        /* Anti-rebond : le nouvel etat doit rester stable BUTTON_DEBOUNCE_MS */
        if (raw != s->stable_pressed)
        {
            s->debounce_count++;
            if (s->debounce_count >= BUTTON_DEBOUNCE_SAMPLES)
            {
                s->stable_pressed = raw;
                s->debounce_count = 0U;

                if (raw)
                {
                    /* debut d'appui */
                    s->hold_ms = 0U;
                    s->long_sent = false;
                }
                else if (!s->long_sent)
                {
                    /* relache avant le seuil long : appui court */
                    s->event = BUTTON_EVENT_SHORT;
                }
            }
        }
        else
        {
            s->debounce_count = 0U;
        }

        /* Appui maintenu : appui long puis repetitions */
        if (s->stable_pressed)
        {
            if (s->hold_ms < 0xFFFFU - BUTTON_PERIOD_MS)
            {
                s->hold_ms += BUTTON_PERIOD_MS;
            }

            if (!s->long_sent && (s->hold_ms >= BUTTON_LONG_MS))
            {
                s->long_sent = true;
                s->event = BUTTON_EVENT_LONG;
                s->next_repeat_ms = s->hold_ms + BUTTON_REPEAT_MS;
            }
            else if (s->long_sent && (s->hold_ms >= s->next_repeat_ms))
            {
                s->event = BUTTON_EVENT_REPEAT;
                s->next_repeat_ms += BUTTON_REPEAT_MS;
            }
        }
    }
}

button_event_t button_get_event(button_id_t id)
{
    if (id >= BTN_COUNT)
    {
        return BUTTON_EVENT_NONE;
    }

    button_event_t ev = button_state[id].event;
    button_state[id].event = BUTTON_EVENT_NONE;
    return ev;
}

bool button_is_pressed(button_id_t id)
{
    if (id >= BTN_COUNT)
    {
        return false;
    }
    return button_state[id].stable_pressed;
}
