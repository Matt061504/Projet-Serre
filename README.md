# Serre intelligente - STM32

Projet CESI FISA S3E A4 - module Microcontrôleur (2025-2026).

Mini serre autonome sur NUCLEO-G031K8, programmée en C avec la couche LL de ST (sans abstraction Arduino).
Elle mesure l'humidité du sol, la température et la luminosité, et commande une pompe, un ventilateur,
un chauffage et un éclairage LED RGB selon des consignes réglables au menu, sans PC une fois déployée.

## Fonctionnalités

- Mesure de l'humidité du sol (calibrée sec / humide au menu), de la température et de la luminosité
- Mode **AUTO** : arrosage (pompe limitée à 30 s, attente d'absorption, remesure), ventilation et chauffage
  avec hystérésis autour d'une température cible, éclairage pendant la plage « jour » (RTC) avec lever et coucher progressifs
- Mode **MANUEL** : ON/OFF de chaque actionneur aux boutons, sécurités actives
- Mode **DÉFAUT** : capteur de température hors plage ou T > 40 °C, pompe et chauffage coupés, LED rouge clignotante
- Menu de 12 réglages sauvegardés en flash (conservés hors tension)
- Écran LCD 16x2 (4 pages) et journal sur liaison série (USB ST-LINK, 115 200 bauds)
- Couleur de l'éclairage au potentiomètre (cercle chromatique complet, blanc en butée)

## Matériel

| Élément | Référence |
|---|---|
| Microcontrôleur | NUCLEO-G031K8 (STM32G031K8, Cortex-M0+, 64 MHz) |
| Humidité du sol | Seeed Grove 101020614 (capacitif, analogique) |
| Température | TI TMP235 (analogique, 10 mV/°C, 500 mV à 0 °C), alimenté en 3,3 V |
| Luminosité | Photorésistance (LDR) en pont diviseur avec 10 kΩ |
| Écran | LCD 16x2 HD44780 (mode 4 bits, RW au GND, contraste par potentiomètre 10 kΩ sur V0) |
| Driver moteurs | Joy-IT MotoDriver2 (L298N) : cavalier 5V-EN retiré, +12V et +5V au 5 V, cavaliers ENA/ENB en place, IN2/IN4 au GND |
| Pompe | DFRobot FIT0910 |
| Ventilateur | Sunon MF50100V1 (5 V) |
| Chauffage | Élément PTC 5 V + module MOSFET « logic level » (commutable en 3,3 V) |
| Éclairage | LED RGB à cathode commune, 3 sorties PWM |
| Boutons | 4 boutons poussoirs, actifs à l'état bas (pull-up interne) |
| Potentiomètres | 10 kΩ linéaire : couleur de l'éclairage ; 10 kΩ : contraste LCD |
| Alimentation | CUI SWI5-5B-E, 5 V / 1,2 A (source unique), 1000 µF + 100 nF sur le rail 5 V |

Rails : capteurs, boutons et potentiomètre couleur en 3,3 V ; LCD, L298N et module MOSFET en 5 V.
Brancher l'alimentation 5 V **avant** le câble USB.

## Brochage

| Fonction | Pin Nucleo | GPIO / périphérique |
|---|---|---|
| Humidité sol | A0 | PA0 (ADC_IN0) |
| TMP235 | A1 | PA1 (ADC_IN1) |
| Luminosité (LDR) | A2 | PA4 (ADC_IN4) |
| Potentiomètre couleur | D6 | PB0 (ADC_IN8) |
| Pompe (L298N IN1) | A3 | PA5 |
| Ventilateur (L298N IN3) | A7 | PA7 |
| Chauffage (MOSFET) | A4 | PA12 |
| LED RGB rouge | D13 | PB3 (TIM2_CH2) |
| LED RGB verte | D5 | PA9 (TIM1_CH2) |
| LED RGB bleue | D0 | PB7 (TIM17_CH1N) |
| LCD RS / E | D7 / D8 | PB2 / PB8 |
| LCD D4 / D5 / D6 / D7 | D9 / D10 / D11 / D12 | PA8 / PB9 / PB5 / PB4 |
| Bouton AUTO/MANU | D2 | PA15 |
| Bouton MENU | A5 | PA11 |
| Bouton ◀ | D3 | PB1 |
| Bouton ▶ | D4 | PA10 |
| Liaison série PC | VCP USB | USART2 (PA2 / PA3) |
| LED témoin Nucleo | - | PC6 |

Schéma de câblage : `hardware/cablage/schema-cablage-serre.pdf` (également en `.png` et `.svg`).

## Arborescence

```
firmware/serre/
  Core/        code généré par CubeMX (horloge 64 MHz, ADC, GPIO, timers, RTC, USART2), couche LL
  Modules/     pilotes, un module par périphérique
  App/         services et logique applicative
  Serre.ioc    configuration CubeMX
hardware/cablage/  schéma de câblage
docs/              rapport, schémas
```

### Rôle de chaque fichier

| Fichier | Rôle |
|---|---|
| `Modules/analog_in` | Lecture ADC 12 bits des capteurs (sol, température, LDR, potentiomètre), conversion en mV |
| `Modules/button` | 4 boutons : anti-rebond, appui court, appui long, répétition |
| `Modules/lcd_hd44780` | Pilote LCD 16x2 en mode 4 bits |
| `Modules/motodriver` | Pompe et ventilateur via le L298N |
| `Modules/heater` | Chauffage PTC via le module MOSFET |
| `Modules/rgb_led` | LED RGB par 3 sorties PWM (TIM1, TIM2, TIM17) |
| `Modules/pot` | Filtrage des potentiomètres (moyenne glissante 8, zone morte ±2 %) |
| `App/tick`, `App/scheduler` | Base de temps 1 ms (SysTick) et ordonnanceur coopératif |
| `App/uart_log` | `printf` redirigé vers l'USART2 |
| `App/settings` | Consignes sauvegardées dans la dernière page de flash (0x0800F800) |
| `App/clock` | Heure du jour par la RTC (quartz LSE), conservée au reset |
| `App/serre` | Modes AUTO / MANUEL / DÉFAUT, régulation et sécurités |
| `App/lighting` | Éclairage : couleur (cercle chromatique), intensité, lever / coucher |
| `App/ui` | Pages de l'écran, menu de réglages, mode manuel |
| `App/app` | Point d'entrée ; `APP_MODE` choisit l'application ou un banc de test |
| `App/hw_test`, `App/ui_test` | Bancs de test matériel et écran + boutons |

## Compiler / flasher

1. Ouvrir `firmware/serre` dans STM32CubeIDE.
2. Vérifier `APP_MODE = APP_MODE_SERRE` dans `App/app.c`.
3. Build (`Ctrl+B`).
4. Flasher : Run sur la carte, ou copier `Debug/Serre.bin` sur le lecteur `NODE_G031K8`.
5. Suivi série (optionnel) : 115 200 bauds, 8N1.

Si CubeMX régénère le projet, remettre `FLASH LENGTH = 62K` dans `STM32G031K8TX_FLASH.ld`
(la dernière page de 2 Ko est réservée aux réglages).

## Utilisation

| Bouton | Hors menu | Dans le menu | Mode MANUEL |
|---|---|---|---|
| AUTO/MANU | Passe en MANUEL ; long : verrouillage | Quitter / annuler | Retour en AUTO ; long : verrouillage |
| MENU | Ouvre le menu | Entre dans le réglage / valide | ON/OFF de l'actionneur choisi |
| ◀ | Page précédente | Réglage précédent / − | Actionneur précédent |
| ▶ | Page suivante ; long : arrosage immédiat | Réglage suivant / + | Actionneur suivant |

Au premier démarrage : régler l'heure (menu 9), calibrer la sonde (menu 10 sonde à l'air, menu 11 sonde dans un sol détrempé).

## Workflow Git

- `main` : version stable, démontrable
- `Dev` : intégration
- `feature/<nom>` : une branche par module, fusion vers `Dev` par pull request

## Équipe

- Mattéo Sourdes
- Liam Barbosa
- David Rafinesque
