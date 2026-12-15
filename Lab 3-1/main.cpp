// Exercise 2: LED snake with PWM (head 100 %, middle 50 %, tail 10 %).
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

// Task 1: a row of eight red LEDs.
DigitalOut led1(P4_00);
DigitalOut led2(P4_01);
DigitalOut led3(P4_02);
DigitalOut led4(P4_03);
DigitalOut led5(P4_12);
DigitalOut led6(P4_13);
DigitalOut led7(P4_16);
DigitalOut led8(P4_20);

// Task 1: first button selects right, second selects left. Pressed = 0.
DigitalIn button_left(P3_18);
DigitalIn button_right(P3_19);

// One task: controls every 10 ms, PWM every 1 ms.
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
            // Task 1: release both buttons first after a long press.
            if (wait_release)
            {
                wait_release = !(button_left.read() && button_right.read());
            }
            else
            {
                // Current button states (true = pressed).
                bool pressed[] = {button_left.read() == 0, button_right.read() == 0};
                for (int i = 0; i < 2; i++)
                {
                    if (pressed[i])
                    {
                        // Task 1: holding for 1 s stops the snake and turns the LEDs off.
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
                        // Task 1: a short press changes direction without changing position.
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
                                // Task 1: start from the corresponding edge.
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

            // Task 1: constant speed and automatic reversal at the edge.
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
            // Task 2: three adjacent LEDs, head 100 %, middle 50 %, tail 10 %.
            // Changing direction swaps the head and tail at the same position.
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
        // Task 2: PWM 100 Hz, 10 phases of 1 ms; no busy waiting.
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
