// Exercise 3: Controlling the middle RGB LED.
#include "FreeRTOS.h"
#include "task.h"

#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "mcxn-kit.h"

// Board initialization must run before the DigitalIn/DigitalOut constructors.
// Taken from the supplied examples; don't change this part when doing the exercises.
void _mcu_initialization() __attribute__((constructor(0x100)));

void _mcu_initialization()
{
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();
    CLOCK_EnableClock(kCLOCK_Gpio0);
    CLOCK_EnableClock(kCLOCK_Gpio1);
    CLOCK_EnableClock(kCLOCK_Gpio2);
    CLOCK_EnableClock(kCLOCK_Gpio3);
    CLOCK_EnableClock(kCLOCK_Gpio4);
}

// Set unused red LEDs as outputs with value 0 at startup.
DigitalOut led1(P4_00);
DigitalOut led2(P4_01);
DigitalOut led3(P4_02);
DigitalOut led4(P4_03);
DigitalOut led5(P4_12);
DigitalOut led6(P4_13);
DigitalOut led7(P4_16);
DigitalOut led8(P4_20);
DigitalOut kit_led1(P3_16);
DigitalOut kit_led2(P3_17);

// Task 3: selected middle RGB LED, order R, G, B.
DigitalOut led_red(P0_24);
DigitalOut led_green(P0_25);
DigitalOut led_blue(P0_26);
// Task 3: buttons 9 (mode), 10 (R), 11 (G), 12 (B). Pressed = 0.
DigitalIn button_mode(P3_18);
DigitalIn button_red(P3_19);
DigitalIn button_green(P3_20);
DigitalIn button_blue(P3_21);

// Brightness 0 to 10 corresponds to 0 to 100 %.
int g_brightness[3] = {0};

// Task: PWM changes brightness through the duty cycle; FreeRTOS handles timing.
void task_pwm(void *)
{
    int phase = 0;
    int brightness[3];
    TickType_t last_wake = xTaskGetTickCount();

    while (1)
    {
        // Take brightness for the whole period so PWM doesn't change halfway through.
        if (phase == 0)
        {
            taskENTER_CRITICAL();
            for (int i = 0; i < 3; i++)
            {
                brightness[i] = g_brightness[i];
            }
            taskEXIT_CRITICAL();
        }

        led_red.write(phase < brightness[0]);
        led_green.write(phase < brightness[1]);
        led_blue.write(phase < brightness[2]);

        phase = (phase + 1) % 10;
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1)); // PWM 100 Hz.
    }
}

void task_buttons(void *)
{
    int brightness[3] = {0};
    int held[4] = {0};
    int direction = 1; // Task 3: default mode is increasing.
    int steps = 0;
    TickType_t last_wake = xTaskGetTickCount();

    while (1)
    {
        // Current button states (true = pressed).
        bool pressed[] = {button_mode.read() == 0, button_red.read() == 0, button_green.read() == 0,
                          button_blue.read() == 0};
        for (int i = 0; i < 4; i++)
        {
            if (pressed[i])
            {
                if (held[i] < 100)
                {
                    held[i]++;
                }
            }
            else
            {
                // Task 3: button 9 switches between increasing and decreasing.
                if (i == 0 && held[0] >= 2 && held[0] < 100)
                {
                    direction = -direction;
                }
                held[i] = 0;
            }
        }

        // Task 3: long press of 9 resets R, G, B and restores increasing.
        if (held[0] == 100) // Long press = 1 second.
        {
            for (int i = 0; i < 3; i++)
            {
                brightness[i] = 0;
            }
            direction = 1;
        }
        else if (steps == 9) // Change by 10 % every 100 ms.
        {
            for (int i = 0; i < 3; i++)
            {
                // Task 3: holding 10/11/12 gradually changes only the corresponding color.
                // Task 3: brightness must stay within 0-100 %; other colors don't change.
                if (held[i + 1] >= 2 && ((direction == 1 && brightness[i] < 10) || (direction == -1 && brightness[i] > 0)))
                {
                    brightness[i] += direction;
                }
            }
        }
        steps = (steps + 1) % 10;

        taskENTER_CRITICAL();
        for (int i = 0; i < 3; i++)
        {
            g_brightness[i] = brightness[i];
        }
        taskEXIT_CRITICAL();

        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10));
    }
}

// Task: start only the tasks for this exercise.
int main(void)
{
    xTaskCreate(task_pwm, "pwm", configMINIMAL_STACK_SIZE + 100, nullptr, configMAX_PRIORITIES - 2, nullptr);
    xTaskCreate(task_buttons, "buttons", configMINIMAL_STACK_SIZE + 100, nullptr, configMAX_PRIORITIES - 3, nullptr);
    vTaskStartScheduler();

    for (;;)
    {
        __WFI();
    }
}
