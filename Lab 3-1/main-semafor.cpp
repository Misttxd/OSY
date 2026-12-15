// Uloha 4: Zeleznicni semafor s PWM.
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

// Zadani 4: dve cervene LED (P4_00 leva, P4_01 prava); ostatni zhasneme.
DigitalOut led_left(P4_00);
DigitalOut led_right(P4_01);
DigitalOut led3(P4_02);
DigitalOut led4(P4_03);
DigitalOut led5(P4_12);
DigitalOut led6(P4_13);
DigitalOut led7(P4_16);
DigitalOut led8(P4_20);
DigitalOut rgb1_red(P0_14);
DigitalOut rgb1_green(P0_15);
DigitalOut rgb1_blue(P0_22);
DigitalOut rgb2_red(P0_24);
DigitalOut rgb2_green(P0_25);
DigitalOut rgb2_blue(P0_26);
DigitalOut rgb3_red(P0_28);
DigitalOut rgb3_green(P0_29);
DigitalOut rgb3_blue(P0_30);
DigitalOut kit_led1(P3_16);
DigitalOut kit_led2(P3_17);
DigitalIn button_rise(P3_18);
DigitalIn button_fall(P3_19);

// Jas 0 az 10 odpovida 0 az 100 %.
int g_brightness[2] = {0};

void set_brightness(int left, int right)
{
    taskENTER_CRITICAL();
    g_brightness[0] = left;
    g_brightness[1] = right;
    taskEXIT_CRITICAL();
}

// Zadani: PWM meni jas pomerem doby sviceni; casovani zajistuje FreeRTOS.
void task_pwm(void *)
{
    int phase = 0;
    int brightness[2];
    TickType_t last_wake = xTaskGetTickCount();

    while (1)
    {
        // Jas prevezmeme pro celou periodu, aby se PWM nemenilo uprostred.
        if (phase == 0)
        {
            taskENTER_CRITICAL();
            brightness[0] = g_brightness[0];
            brightness[1] = g_brightness[1];
            taskEXIT_CRITICAL();
        }

        led_left.write(phase < brightness[0]);
        led_right.write(phase < brightness[1]);
        phase = (phase + 1) % 10;
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1)); // PWM 100 Hz.
    }
}

void task_semafor(void *)
{
    // Zadani 4: pred spustenim leva LED dvakrat kratce blikne na plny jas.
    for (int i = 0; i < 2; i++)
    {
        set_brightness(10, 0);
        vTaskDelay(pdMS_TO_TICKS(150));
        set_brightness(0, 0);
        vTaskDelay(pdMS_TO_TICKS(150));
    }

    int left = 0;
    int direction = 1;
    int stop_direction = 0; // 0 = bez pozadavku, 1 = rust, -1 = pokles.
    int held[2] = {0};
    int steps = 0;
    bool running = true;
    TickType_t last_wake = xTaskGetTickCount();
    set_brightness(0, 10);

    while (1)
    {
        // Aktualni stavy jednotlivych tlacitek (true = stisk).
        bool pressed[] = {button_rise.read() == 0, button_fall.read() == 0};
        for (int i = 0; i < 2; i++)
        {
            if (pressed[i])
            {
                if (held[i] < 3)
                {
                    held[i]++;
                }
                if (held[i] == 2) // Jedna udalost po 20 ms stisku.
                {
                    // Zadani 4: dalsi stisk kterehokoli tlacitka obnovi chod.
                    if (!running)
                    {
                        running = true;
                        stop_direction = 0;
                        steps = 0;
                    }
                    // Zadani 4: prvni tlacitko ceka na rust, druhe na pokles.
                    // Ulozime pozadavek; stisk nezastavi semafor okamzite.
                    else
                    {
                        if (i == 0)
                        {
                            stop_direction = 1;
                        }
                        else
                        {
                            stop_direction = -1;
                        }
                    }
                }
            }
            else
            {
                held[i] = 0;
            }
        }

        if (running)
        {
            steps++;
        }
        if (running && steps >= 5) // Zmena jasu kazdych 50 ms.
        {
            steps = 0;
            left += direction;
            // Zadani 4: na 0 a 100 % se smer zmeny jasu obrati.
            if (left == 0 || left == 10)
            {
                direction = -direction;
            }
        }

        // Zadani 4: zastavime az na 50 % ve smeru zadanem tlacitkem.
        if (left == 5 && direction == stop_direction)
        {
            running = false;
            stop_direction = 0;
        }

        // Zadani 4: protifaze - soucet jasu je 100 %, cyklus se opakuje.
        set_brightness(left, 10 - left);
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(10));
    }
}

// Zadani: spoustime pouze tasky teto ulohy.
int main(void)
{
    xTaskCreate(task_pwm, "pwm", configMINIMAL_STACK_SIZE + 100, nullptr, configMAX_PRIORITIES - 2,
                nullptr);
    xTaskCreate(task_semafor, "semafor", configMINIMAL_STACK_SIZE + 100, nullptr,
                configMAX_PRIORITIES - 3, nullptr);
    vTaskStartScheduler();

    for (;;)
    {
        __WFI();
    }
}
