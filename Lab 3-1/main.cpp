// Uloha 2: Svetelny had s PWM (hlava 100 %, prostredek 50 %, ocas 10 %).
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

// Zadani 1: rada osmi cervenych LED.
DigitalOut led1(P4_00);
DigitalOut led2(P4_01);
DigitalOut led3(P4_02);
DigitalOut led4(P4_03);
DigitalOut led5(P4_12);
DigitalOut led6(P4_13);
DigitalOut led7(P4_16);
DigitalOut led8(P4_20);

// Zadani 1: prvni tlacitko voli smer doprava, druhe doleva. Stisk = 0.
DigitalIn button_left(P3_18);
DigitalIn button_right(P3_19);

// Jediny task: ovladani po 10 ms, PWM po 1 ms.
void task_snake(void *)
{
    int position = 0, direction = 1, phase = 0;
    int held[2] = {0}, brightness[8] = {0};
    bool running = false, wait_release = false;
    TickType_t last_move = xTaskGetTickCount();
    TickType_t last_wake = last_move;

    while (1)
    {
        if (phase == 0)
        {
            TickType_t now = xTaskGetTickCount();
            // Zadani 1: po dlouhem stisku nejprve pustit obe tlacitka.
            if (wait_release)
            {
                wait_release = !(button_left.read() && button_right.read());
            }
            else
            {
                // Aktualni stavy jednotlivych tlacitek (true = stisk).
                bool pressed[] = {button_left.read() == 0, button_right.read() == 0};
                for (int i = 0; i < 2; i++)
                {
                    if (pressed[i])
                    {
                        // Zadani 1: drzeni 1 s zastavi hada a zhasne LED.
                        held[i]++;
                        if (held[i] == 100)
                        {
                            running = false;
                            wait_release = true;
                            held[0] = held[1] = 0;
                            break;
                        }
                    }
                    else
                    {
                        // Zadani 1: kratky stisk meni smer bez zmeny pozice.
                        if (held[i] >= 2)
                        {
                            if (i == 0)
                            {
                                direction = 1;
                            }
                            else
                            {
                                direction = -1;
                            }
                            if (!running)
                            {
                                // Zadani 1: start z prislusneho kraje.
                                if (i == 0)
                                {
                                    position = 0;
                                }
                                else
                                {
                                    position = 5;
                                }
                                running = true;
                                last_move = now;
                            }
                        }
                        held[i] = 0;
                    }
                }
            }

            // Zadani 1: stala rychlost a automaticke otaceni na kraji.
            if (running && now - last_move >= pdMS_TO_TICKS(200))
            {
                if ((position == 0 && direction == -1) || (position == 5 && direction == 1))
                {
                    direction = -direction;
                }
                position += direction;
                last_move += pdMS_TO_TICKS(200);
            }

            for (int i = 0; i < 8; i++)
            {
                brightness[i] = 0;
            }
            // Zadani 2: tri sousedni LED, hlava 100 %, stred 50 %, ocas 10 %.
            // Zmena smeru prohodi hlavu a ocas na stejne pozici.
            if (running)
            {
                brightness[position + 1] = 5;
                if (direction == 1)
                {
                    brightness[position] = 1;
                    brightness[position + 2] = 10;
                }
                else
                {
                    brightness[position] = 10;
                    brightness[position + 2] = 1;
                }
            }
        }
        // Zadani 2: PWM 100 Hz, 10 fazi po 1 ms; zadne aktivni cekani.
        led1.write(phase < brightness[0]);
        led2.write(phase < brightness[1]);
        led3.write(phase < brightness[2]);
        led4.write(phase < brightness[3]);
        led5.write(phase < brightness[4]);
        led6.write(phase < brightness[5]);
        led7.write(phase < brightness[6]);
        led8.write(phase < brightness[7]);
        phase = (phase + 1) % 10;
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(1));
    }
}

int main(void)
{
    xTaskCreate(task_snake, "snake", configMINIMAL_STACK_SIZE + 100, nullptr,
                configMAX_PRIORITIES - 3, nullptr);
    vTaskStartScheduler();
    for (;;)
    {
        __WFI();
    }
}
