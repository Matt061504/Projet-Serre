/**
 * @file    lcd_hd44780.h
 * @brief   Afficheur LCD 16x2 (controleur HD44780) en mode 4 bits.
 *
 * Cablage : RS PB2, E PB8, D4 PA8, D5 PB9, D6 PB5, D7 PB4 (labels CubeMX LCD_xx).
 * RW relie a GND : ecriture seule, on attend un temps fixe apres chaque commande.
 * Contraste : potentiometre 10 kOhm (5 V / curseur -> V0 / GND), sans logiciel.
 */
#ifndef LCD_HD44780_H
#define LCD_HD44780_H

#include <stdint.h>

#define LCD_COLS  16U
#define LCD_ROWS  2U

/* Sequence d'initialisation 4 bits (bloquante, ~60 ms) : a appeler apres l'init du SysTick */
void lcd_init(void);

/* Efface l'ecran et replace le curseur en haut a gauche (bloquant ~2 ms) */
void lcd_clear(void);

/* Place le curseur : col 0..15, row 0..1 */
void lcd_set_cursor(uint8_t col, uint8_t row);

/* Ecrit un caractere a la position du curseur */
void lcd_putc(char c);

/* Ecrit une chaine a la position du curseur */
void lcd_puts(const char *s);

/* Ecrit une ligne complete (completee par des espaces, tronquee a 16 caracteres) : evite le scintillement d'un clear */
void lcd_write_line(uint8_t row, const char *s);

#endif /* LCD_HD44780_H */
