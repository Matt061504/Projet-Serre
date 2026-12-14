/**
 * @file    motodriver.c
 * @brief   Pilotage pompe / ventilateur via MotoDriver2.
 */
#include "motodriver.h"
#include "main.h"

typedef struct
{
    GPIO_TypeDef *port;
    uint32_t pin;
} motor_hw_t;

static const motor_hw_t motor_hw[MOTOR_COUNT] =
{
    [MOTOR_PUMP] = { PUMP_GPIO_Port, PUMP_Pin },
    [MOTOR_FAN]  = { FAN_GPIO_Port,  FAN_Pin },
};

static bool motor_on[MOTOR_COUNT];

void motodriver_init(void)
{
    motodriver_stop_all();
}

int motodriver_set(motor_t motor, bool on)
{
    if (motor >= MOTOR_COUNT)
    {
        return -1;
    }

    if (on)
    {
        LL_GPIO_SetOutputPin(motor_hw[motor].port, motor_hw[motor].pin);
    }
    else
    {
        LL_GPIO_ResetOutputPin(motor_hw[motor].port, motor_hw[motor].pin);
    }
    motor_on[motor] = on;
    return 0;
}

bool motodriver_is_on(motor_t motor)
{
    if (motor >= MOTOR_COUNT)
    {
        return false;
    }
    return motor_on[motor];
}

void motodriver_stop_all(void)
{
    for (uint8_t i = 0; i < (uint8_t)MOTOR_COUNT; i++)
    {
        (void)motodriver_set((motor_t)i, false);
    }
}
