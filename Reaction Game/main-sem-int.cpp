#include <stdlib.h>
#include "FreeRTOS.h"
#include "task.h"
#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "fsl_debug_console.h"
#include "gpio_interrupts.h"
#include "game_display.h"

// Original board initialization must run before DigitalIn/Out constructors.
void _mcu_initialization() __attribute__(( constructor( 0x100 ) ));

void _mcu_initialization()
{
    // Set up pins, clocks, peripherals and the serial console.
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();
    // Enable GPIO ports for buttons and LEDs.
    CLOCK_EnableClock( kCLOCK_Gpio0 );
    CLOCK_EnableClock( kCLOCK_Gpio1 );
    CLOCK_EnableClock( kCLOCK_Gpio2 );
    CLOCK_EnableClock( kCLOCK_Gpio3 );
    CLOCK_EnableClock( kCLOCK_Gpio4 );
}

// Game control
namespace
{
void GameTask(void *)
{
    // Random generator seed; initialized only once.
    srand(static_cast<unsigned>(xTaskGetTickCount()));
    const TickType_t reactionWindow = pdMS_TO_TICKS(1500);
    // The game runs continuously; the trial number keeps increasing.
    for (unsigned number = 1;; ++number)
    {
        // New trial: random side, color and delay.
        Trial trial{};
        trial.number = number;
        trial.left = rand() % 2 == 0;  // 0 or 1: left/right
        trial.green = rand() % 2 == 0; // 0 or 1: green/red
        TickType_t pause = pdMS_TO_TICKS(1000 + rand() % 2001);
        ClearGameLeds();
        BeginButtonTrial();
        // Preparation 200 ms, then wait 1000-3000 ms; a press means EARLY.
        ShowPreparation();
        bool early = WaitForButton(pdMS_TO_TICKS(200));
        ClearGameLeds();
        if (!early)
        {
            early = WaitForButton(pause);
        }

        TickType_t start = 0;
        if (!early)
        {
            // Separate waiting from the stimulus atomically, without console output.
            taskENTER_CRITICAL();
            // Also check for a press whose interrupt hasn't been handled yet.
            early = ButtonPending();
            if (!early)
            {
                ShowStimulus(trial.left, trial.green);
                start = xTaskGetTickCount(); // Start measuring when the stimulus lights up.
                trial.stimulated = true;
            }
            taskEXIT_CRITICAL();
        }
        // Wait for the first press, at most 1500 ms after lighting up.
        if (!early)
        {
            TickType_t elapsed = xTaskGetTickCount() - start;
            if (elapsed < reactionWindow)
            {
                // Subtract time already elapsed so the limit doesn't get extended.
                WaitForButton(reactionWindow - elapsed);
            }
        }
        // Stop accepting presses and evaluate the trial.
        trial.press = EndButtonTrial();
        if (early)
        {
            trial.result = Result::Early; // Press before the stimulus.
        }
        else
        {
            TickType_t elapsed = trial.press.tick - start;
            // A late press is outside the reaction window.
            bool hit = trial.press.button != Button::None && elapsed < reactionWindow;
            if (!hit)
            {
                // No response: GO is a failure, NO-GO is a success.
                trial.press = Press{};
                trial.result = trial.green ? Result::Timeout : Result::NoGoOk;
            }
            else if (!trial.green)
            {
                trial.result = Result::NoGoFail; // Don't press on red.
            }
            else if ((trial.press.button == Button::Left) != trial.left)
            {
                trial.result = Result::Wrong; // Wrong side pressed on green.
            }
            else
            {
                trial.result = Result::GoOk; // Correct side pressed on green.
                // Press time from the ISR minus stimulus start, converted to ms.
                trial.milliseconds = static_cast<uint32_t>(elapsed) * 1000U / configTICK_RATE_HZ;
            }
        }
        // Showing the result must finish before the next trial.
        DisplayResult(trial);
    }
}
}

// Create semaphores and tasks for buttons, display and game.
void StartReactionGame()
{
    InitGPIOInterrupts();
    InitGameDisplay();
    BaseType_t created = xTaskCreate(GameTask, "game", configMINIMAL_STACK_SIZE + 256, nullptr, 2, nullptr);
    configASSERT(created == pdPASS); // Check that the task was created.
}

int main()
{
    StartReactionGame();
    vTaskStartScheduler(); // FreeRTOS schedules the created tasks from now on.
    for (;;) {}
}
