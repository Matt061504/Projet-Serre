/**
 * @file    lcd_hd44780.c
 * @brief   Afficheur LCD 16x2 HD44780, mode 4 bits, ecriture seule.
 */
#include "lcd_hd44780.h"
#include "main.h"
#include "tick.h"

/* Commandes HD44780 */
#define LCD_CMD_CLEAR         0x01U
#define LCD_CMD_ENTRY_MODE    0x06U   /* curseur vers la droite, pas de decalage */
#define LCD_CMD_DISPLAY_ON    0x0CU   /* affichage ON, curseur OFF, clignotement OFF */
#define LCD_CMD_FUNCTION_4B   0x28U   /* 4 bits, 2 lignes, police 5x8 */
#define LCD_CMD_SET_DDRAM     0x80U

/* Attente active approximative (SYSCLK 64 MHz, ~4 cycles par tour : volontairement large) */
static void lcd_delay_us(uint32_t us)
{
    volatile uint32_t n = us * 16U;
    while (n--)
    {
        __NOP();
    }
}

static void lcd_pin(GPIO_TypeDef *port, uint32_t pin, uint8_t level)
{
    if (level)
    {
        LL_GPIO_SetOutputPin(port, pin);
    }
    else
    {
        LL_GPIO_ResetOutputPin(port, pin);
    }
}

/* Envoie 4 bits sur D4..D7 puis une impulsion sur E */
static void lcd_write_nibble(uint8_t nibble)
{
    lcd_pin(LCD_D4_GPIO_Port, LCD_D4_Pin, nibble & 0x01U);
    lcd_pin(LCD_D5_GPIO_Port, LCD_D5_Pin, nibble & 0x02U);
    lcd_pin(LCD_D6_GPIO_Port, LCD_D6_Pin, nibble & 0x04U);
    lcd_pin(LCD_D7_GPIO_Port, LCD_D7_Pin, nibble & 0x08U);

    lcd_delay_us(1U);
    LL_GPIO_SetOutputPin(LCD_E_GPIO_Port, LCD_E_Pin);
    lcd_delay_us(1U);                 /* largeur d'impulsion E > 450 ns */
    LL_GPIO_ResetOutputPin(LCD_E_GPIO_Port, LCD_E_Pin);
    lcd_delay_us(1U);
}

/* Envoie un octet (poids fort d'abord). rs = 0 : commande, rs = 1 : donnee */
static void lcd_write_byte(uint8_t value, uint8_t rs)
{
    lcd_pin(LCD_RS_GPIO_Port, LCD_RS_Pin, rs);
    lcd_write_nibble(value >> 4);
    lcd_write_nibble(value & 0x0FU);
    lcd_delay_us(50U);                /* execution d'une commande : 37 us typ. */
}

static void lcd_command(uint8_t cmd)
{
    lcd_write_byte(cmd, 0U);
}

void lcd_init(void)
{
    LL_GPIO_ResetOutputPin(LCD_RS_GPIO_Port, LCD_RS_Pin);
    LL_GPIO_ResetOutputPin(LCD_E_GPIO_Port, LCD_E_Pin);

    /* Attente de la stabilisation de l'alimentation de l'ecran (> 40 ms) */
    tick_delay_ms(50U);

    /* Passage en mode 4 bits (sequence de la datasheet HD44780, figure 24) */
    lcd_write_nibble(0x03U);
    tick_delay_ms(5U);
    lcd_write_nibble(0x03U);
    lcd_delay_us(150U);
    lcd_write_nibble(0x03U);
    lcd_delay_us(150U);
    lcd_write_nibble(0x02U);
    lcd_delay_us(150U);

    lcd_command(LCD_CMD_FUNCTION_4B);
    lcd_command(0x08U);               /* affichage OFF */
    lcd_clear();
    lcd_command(LCD_CMD_ENTRY_MODE);
    lcd_command(LCD_CMD_DISPLAY_ON);
}

void lcd_clear(void)
{
    lcd_command(LCD_CMD_CLEAR);
    tick_delay_ms(2U);                /* 1,52 ms max */
}

void lcd_set_cursor(uint8_t col, uint8_t row)
{
    static const uint8_t row_addr[LCD_ROWS] = { 0x00U, 0x40U };

    if (col >= LCD_COLS)
    {
        col = LCD_COLS - 1U;
    }
    if (row >= LCD_ROWS)
    {
        row = LCD_ROWS - 1U;
    }
    lcd_command(LCD_CMD_SET_DDRAM | (row_addr[row] + col));
}

void lcd_putc(char c)
{
    lcd_write_byte((uint8_t)c, 1U);
}

void lcd_puts(const char *s)
{
    while (*s != '\0')
    {
        lcd_putc(*s++);
    }
}

void lcd_write_line(uint8_t row, const char *s)
{
    lcd_set_cursor(0U, row);
    for (uint8_t i = 0; i < LCD_COLS; i++)
    {
        if (*s != '\0')
        {
            lcd_putc(*s++);
        }
        else
        {
            lcd_putc(' ');
        }
    }
}
