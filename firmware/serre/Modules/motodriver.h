/**
 * @file    motodriver.h
 * @brief   Pilotage de la pompe et du ventilateur par la carte Joy-IT MotoDriver2 (L298N).
 *
 * Un seul sens de rotation : IN1 (pompe) et IN3 (ventilateur) commandes par le STM32,
 * IN2 et IN4 relies au GND sur la carte.
 */
#ifndef MOTODRIVER_H
#define MOTODRIVER_H

#include <stdbool.h>

typedef enum
{
    MOTOR_PUMP = 0,   /* IN1 - PA5 */
    MOTOR_FAN,        /* IN3 - PA7 */
    MOTOR_COUNT
} motor_t;

/* Arrete les deux moteurs */
void motodriver_init(void);

/* Marche / arret d'un moteur. Retourne 0 si OK, -1 si moteur invalide */
int motodriver_set(motor_t motor, bool on);

/* Etat de la commande */
bool motodriver_is_on(motor_t motor);

/* Arret de securite des deux moteurs */
void motodriver_stop_all(void);

#endif /* MOTODRIVER_H */
