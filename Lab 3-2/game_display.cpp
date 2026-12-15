#include "game_display.h"
#include "semphr.h"
#include "fsl_gpio.h"
#include "mcxn-kit.h"
#include "fsl_debug_console.h"

namespace
{
// LED0-LED7 a RGB v poradi leva/prostredni/prava, kanaly R/G/B.
DigitalOut red[] = {P4_00, P4_01, P4_02, P4_03, P4_12, P4_13, P4_16, P4_20};
DigitalOut rgb[][3] = {{P0_14, P0_15, P0_22}, {P0_24, P0_25, P0_26}, {P0_28, P0_29, P0_30}};
SemaphoreHandle_t ready, done; // ready: novy vysledek, done: indikace dokoncena.
Trial current; // Hra ho neprepise, dokud zobrazeni nepotvrdi semafor done.

// Rozsviti prvnich count cervenych LED; nad osm sviti vsechny.
void RedCount(unsigned count)
{
    for (unsigned i = 0; i < 8; ++i) red[i].write(i < count);
}

// Samostatny task pro konzoli a LED; mereni uz je ukoncene.
void DisplayTask(void *)
{
    const char *names[] = {"GO_OK", "WRONG", "NOGO_OK", "NOGO_FAIL", "EARLY", "TIMEOUT"};
    for (;;)
    {
        xSemaphoreTake(ready, portMAX_DELAY); // Spi, dokud hra nepreda vysledek.
        ClearGameLeds();
        // Texty do konzole; pri EARLY nebyl stimul, bez stisku se vypise pomlcka.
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
            // Jedna LED za kazdych zapocatych 100 ms, nejvyse osm.
            unsigned count = (current.milliseconds + 99) / 100;
            RedCount(count == 0 ? 1 : count);
        }
        else if (current.result == Result::NoGoOk)
        {
            rgb[1][1].write(1);
        }

        // Cela indikace trva 1 s; blikani 3 x (100 ms svit + 100 ms tma).
        if (current.result == Result::GoOk)
        {
            vTaskDelay(pdMS_TO_TICKS(1000)); // Spravny GO vysledek zustane svitit 1 s.
        }
        else if (current.result == Result::NoGoOk)
        {
            // Uspesne NO-GO: prostredni zelena na 300 ms.
            vTaskDelay(pdMS_TO_TICKS(300));
            rgb[1][1].write(0);
            vTaskDelay(pdMS_TO_TICKS(700)); // Doplneni indikace na celkovou 1 s.
        }
        else
        {
            // Kazda chyba: trikrat bliknou vsechny cervene LED.
            for (unsigned i = 0; i < 3; ++i)
            {
                RedCount(8);
                vTaskDelay(pdMS_TO_TICKS(100));
                RedCount(0);
                vTaskDelay(pdMS_TO_TICKS(100));
            }
            vTaskDelay(pdMS_TO_TICKS(400)); // Po 600 ms blikani doplnime zbytek sekundy.
        }
        ClearGameLeds();
        xSemaphoreGive(done); // Hra muze zahajit dalsi pokus.
    }
}
}

// Zhasnuti cervenych LED i vsech tri kanalu kazde RGB.
void ClearGameLeds()
{
    RedCount(0);
    for (auto &led : rgb)
        for (auto &channel : led)
            channel.write(0);
}

// Semafory pro predani vysledku a samostatny zobrazovaci task.
void InitGameDisplay()
{
    ready = xSemaphoreCreateBinary();
    done = xSemaphoreCreateBinary();
    configASSERT(ready && done);
    BaseType_t created = xTaskCreate(DisplayTask, "display", configMINIMAL_STACK_SIZE + 256, nullptr, 2, nullptr);
    configASSERT(created == pdPASS);
    ClearGameLeds();
}

// Predani vysledku pres ready a cekani na potvrzeni done.
void DisplayResult(const Trial &trial)
{
    current = trial;
    xSemaphoreGive(ready);
    xSemaphoreTake(done, portMAX_DELAY);
}

// Prostredni RGB cervene oznami pripravu noveho pokusu.
void ShowPreparation()
{
    rgb[1][0].write(1);
}

// Vybere krajni RGB podle strany a kanal podle barvy.
void ShowStimulus(bool left, bool green)
{
    rgb[left ? 0 : 2][green ? 1 : 0].write(1);
}
