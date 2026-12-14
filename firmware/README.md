# Firmware

Projet STM32CubeIDE pour la NUCLEO-G031K8 (`firmware/serre/`), couche LL, 64 MHz.

```
Core/      code généré par CubeMX (main.c, ADC, GPIO, timers, RTC, USART2)
Modules/   pilotes : lcd_hd44780, button, analog_in, pot, motodriver, heater, rgb_led
App/       tick, scheduler, uart_log, settings, clock, serre, lighting, ui, app (+ bancs de test)
```

`App/app.c` : `APP_MODE` choisit l'application (`APP_MODE_SERRE`) ou un banc de test
(`APP_MODE_UI_TEST` écran + boutons, `APP_MODE_HW_TEST` actionneurs + mesures sur la liaison série).

Conventions : préfixe du module sur chaque symbole (`lcd_init()`), `snake_case` pour fonctions et variables,
`UPPER_CASE` pour les constantes, include guards, variables de module en `static`.

Le script de liens réserve la dernière page de flash aux réglages (`FLASH LENGTH = 62K`) :
à remettre si CubeMX le régénère.
