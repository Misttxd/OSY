#include "game_display.h"
#include "semphr.h"
#include "fsl_gpio.h"
#include "mcxn-kit.h"
#include "fsl_debug_console.h"

namespace
{
// LED0-LED7 and RGB in left/middle/right order, channels R/G/B.
DigitalOut red[] = {P4_00, P4_01, P4_02, P4_03, P4_12, P4_13, P4_16, P4_20};
DigitalOut rgb[][3] = {{P0_14, P0_15, P0_22}, {P0_24, P0_25, P0_26}, {P0_28, P0_29, P0_30}};
SemaphoreHandle_t ready, done; // ready: new result, done: indication finished.
Trial current; // The game won't overwrite it until the display signals the done semaphore.

// Lights the first count red LEDs; above eight they all light up.
void RedCount(unsigned count)
{
    for (unsigned i = 0; i < 8; ++i) red[i].write(i < count);
}

// Separate task for the console and LEDs; measurement is already finished.
void DisplayTask(void *)
{
    const char *names[] = {"GO_OK", "WRONG", "NOGO_OK", "NOGO_FAIL", "EARLY", "TIMEOUT"};
    for (;;)
    {
        xSemaphoreTake(ready, portMAX_DELAY); // Sleeps until the game passes a result.
        ClearGameLeds();
        // Console text; EARLY had no stimulus, no press is shown as a dash.
        const char *side = current.stimulated ? (current.left ? "LEFT" : "RIGHT") : "-";
        const char *color = current.stimulated ? (current.green ? "GREEN" : "RED") : "";
        const char *button = current.press.button == Button::None ? "-" : (current.press.button == Button::Left ? "P3_18" : "P3_20");
        PRINTF("Trial %u: %s %s  %s  %s", current.number, side, color, button, names[static_cast<unsigned>(current.result)]);
        if (current.result == Result::GoOk)
        {
            PRINTF("  %u ms", (unsigned)current.milliseconds);
        }
        PRINTF("\r\n");

        if (current.result == Result::GoOk)
        {
            // One LED per started 100 ms, at most eight.
            unsigned count = (current.milliseconds + 99) / 100;
            RedCount(count == 0 ? 1 : count);
        }
        else if (current.result == Result::NoGoOk)
        {
            rgb[1][1].write(1);
        }

        // The whole indication takes 1 s; flashing 3 x (100 ms on + 100 ms off).
        if (current.result == Result::GoOk)
        {
            vTaskDelay(pdMS_TO_TICKS(1000)); // A correct GO result stays lit for 1 s.
        }
        else if (current.result == Result::NoGoOk)
        {
            // Successful NO-GO: middle green for 300 ms.
            vTaskDelay(pdMS_TO_TICKS(300));
            rgb[1][1].write(0);
            vTaskDelay(pdMS_TO_TICKS(700)); // Bring the indication up to 1 s total.
        }
        else
        {
            // Any error: all red LEDs flash three times.
            for (unsigned i = 0; i < 3; ++i)
            {
                RedCount(8);
                vTaskDelay(pdMS_TO_TICKS(100));
                RedCount(0);
                vTaskDelay(pdMS_TO_TICKS(100));
            }
            vTaskDelay(pdMS_TO_TICKS(400)); // After 600 ms of flashing fill the rest of the second.
        }
        ClearGameLeds();
        xSemaphoreGive(done); // The game can start the next trial.
    }
}
}

// Turn off the red LEDs and all three channels of each RGB.
void ClearGameLeds()
{
    RedCount(0);
    for (auto &led : rgb)
        for (auto &channel : led)
            channel.write(0);
}

// Semaphores for passing results and a separate display task.
void InitGameDisplay()
{
    ready = xSemaphoreCreateBinary();
    done = xSemaphoreCreateBinary();
    configASSERT(ready && done);
    BaseType_t created = xTaskCreate(DisplayTask, "display", configMINIMAL_STACK_SIZE + 256, nullptr, 2, nullptr);
    configASSERT(created == pdPASS);
    ClearGameLeds();
}

// Pass the result via ready and wait for confirmation via done.
void DisplayResult(const Trial &trial)
{
    current = trial;
    xSemaphoreGive(ready);
    xSemaphoreTake(done, portMAX_DELAY);
}

// The middle RGB shows red to announce preparation for a new trial.
void ShowPreparation()
{
    rgb[1][0].write(1);
}

// Selects the outer RGB by side and the channel by color.
void ShowStimulus(bool left, bool green)
{
    rgb[left ? 0 : 2][green ? 1 : 0].write(1);
}
