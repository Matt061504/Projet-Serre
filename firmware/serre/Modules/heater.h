/**
 * @file    heater.h
 * @brief   Commande de l'element chauffant PTC par module MOSFET (PA12).
 */
#ifndef HEATER_H
#define HEATER_H

#include <stdbool.h>

/* Chauffage coupe au demarrage */
void heater_init(void);

/* Marche / arret */
void heater_set(bool on);

/* Etat de la commande */
bool heater_is_on(void);

#endif /* HEATER_H */
