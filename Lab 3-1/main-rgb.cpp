// Uloha 3: Ovladani prostredni RGB LED.
#include "FreeRTOS.h"
#include "task.h"

#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "mcxn-kit.h"

// Inicializace desky musi probehnout pred konstruktory DigitalIn/DigitalOut.
// Prevzato z dodanych prikladu; tuto cast pri reseni uloh nemenit.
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

// Nepouzite cervene LED pri startu nastavime jako vystupy se stavem 0.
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

// Zadani 3: vybrana prostredni RGB LED, poradi R, G, B.
DigitalOut led_red(P0_24);
DigitalOut led_green(P0_25);
DigitalOut led_blue(P0_26);
// Zadani 3: tlacitka 9 (rezim), 10 (R), 11 (G), 12 (B). Stisk = 0.
DigitalIn button_mode(P3_18);
DigitalIn button_red(P3_19);
DigitalIn button_green(P3_20);
DigitalIn button_blue(P3_21);

// Jas 0 az 10 odpovida 0 az 100 %.
int g_brightness[3] = {0};

// Zadani: PWM meni jas pomerem doby sviceni; casovani zajistuje FreeRTOS.
void task_pwm(void *)
{
    int phase = 0;
    int brightness[3];
    TickType_t last_wake = xTaskGetTickCount();

    while (1)
    {
        // Jas prevezmeme pro celou periodu, aby se PWM nemenilo uprostred.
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
    int direction = 1; // Zadani 3: vychozi rezim je zvysovani.
    int steps = 0;
    TickType_t last_wake = xTaskGetTickCount();

    while (1)
    {
        // Aktualni stavy jednotlivych tlacitek (true = stisk).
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
                // Zadani 3: tlacitko 9 prepina zvysovani a snizovani.
                if (i == 0 && held[0] >= 2 && held[0] < 100)
                {
                    direction = -direction;
                }
                held[i] = 0;
            }
        }

        // Zadani 3: dlouhy stisk 9 vynuluje R, G, B a obnovi zvysovani.
        if (held[0] == 100) // Dlouhy stisk = 1 sekunda.
        {
            for (int i = 0; i < 3; i++)
            {
                brightness[i] = 0;
            }
            direction = 1;
        }
        else if (steps == 9) // Zmena o 10 % kazdych 100 ms.
        {
            for (int i = 0; i < 3; i++)
            {
                // Zadani 3: drzeni 10/11/12 postupne meni jen prislusnou barvu.
                // Zadani 3: jas nesmi prekrocit 0-100 %; ostatni barvy se nemeni.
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

// Zadani: spoustime pouze tasky teto ulohy.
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
