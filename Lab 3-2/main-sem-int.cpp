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

// Puvodni inicializace desky musi predchazet konstruktorum DigitalIn/Out.
void _mcu_initialization() __attribute__(( constructor( 0x100 ) ));

void _mcu_initialization()
{
    // Nastaveni pinu, hodin, periferii a seriove konzole.
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();
    // Povoleni GPIO portu pro tlacitka a LED.
    CLOCK_EnableClock( kCLOCK_Gpio0 );
    CLOCK_EnableClock( kCLOCK_Gpio1 );
    CLOCK_EnableClock( kCLOCK_Gpio2 );
    CLOCK_EnableClock( kCLOCK_Gpio3 );
    CLOCK_EnableClock( kCLOCK_Gpio4 );
}

// Rizeni hry
namespace
{
void GameTask(void *)
{
    // Pocatecni hodnota generatoru; inicializuje se jen jednou.
    srand(static_cast<unsigned>(xTaskGetTickCount()));
    const TickType_t reactionWindow = pdMS_TO_TICKS(1500);
    // Hra bezi nepretrzite; cislo pokusu se postupne zvysuje.
    for (unsigned number = 1;; ++number)
    {
        // Novy pokus: nahodna strana, barva a prodleva.
        Trial trial{};
        trial.number = number;
        trial.left = rand() % 2 == 0;  // 0 nebo 1: leva/prava
        trial.green = rand() % 2 == 0; // 0 nebo 1: zelena/cervena
        TickType_t pause = pdMS_TO_TICKS(1000 + rand() % 2001);
        ClearGameLeds();
        BeginButtonTrial();
        // Priprava 200 ms, pak cekani 1000-3000 ms; stisk znamena EARLY.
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
            // Atomicky oddelime cekani od stimulu, bez vypisu na konzoli.
            taskENTER_CRITICAL();
            // Kontrola i stisku, jehoz preruseni se jeste nestihlo obslouzit.
            early = ButtonPending();
            if (!early)
            {
                ShowStimulus(trial.left, trial.green);
                start = xTaskGetTickCount(); // Zacatek mereni pri rozsviceni stimulu.
                trial.stimulated = true;
            }
            taskEXIT_CRITICAL();
        }
        // Cekani na prvni stisk, nejdele 1500 ms od rozsviceni.
        if (!early)
        {
            TickType_t elapsed = xTaskGetTickCount() - start;
            if (elapsed < reactionWindow)
            {
                // Odecteme uz uplynuly cas, aby se limit neprodluzoval.
                WaitForButton(reactionWindow - elapsed);
            }
        }
        // Uzavreni prijmu stisku a vyhodnoceni pokusu.
        trial.press = EndButtonTrial();
        if (early)
        {
            trial.result = Result::Early; // Stisk pred stimulem.
        }
        else
        {
            TickType_t elapsed = trial.press.tick - start;
            // Pozdni stisk uz nepatri do reakcniho intervalu.
            bool hit = trial.press.button != Button::None && elapsed < reactionWindow;
            if (!hit)
            {
                // Bez reakce: GO je chyba, NO-GO je uspech.
                trial.press = Press{};
                trial.result = trial.green ? Result::Timeout : Result::NoGoOk;
            }
            else if (!trial.green)
            {
                trial.result = Result::NoGoFail; // Pri cervene se nesmi mackat.
            }
            else if ((trial.press.button == Button::Left) != trial.left)
            {
                trial.result = Result::Wrong; // Pri zelene stisknuta opacna strana.
            }
            else
            {
                trial.result = Result::GoOk; // Pri zelene stisknuta spravna strana.
                // Cas stisku z ISR minus zacatek stimulu, prevedeny na ms.
                trial.milliseconds = static_cast<uint32_t>(elapsed) * 1000U / configTICK_RATE_HZ;
            }
        }
        // Zobrazeni vysledku musi skoncit pred dalsim pokusem.
        DisplayResult(trial);
    }
}
}

// Vytvoreni semaforu a tasku pro tlacitka, zobrazeni a hru.
void StartReactionGame()
{
    InitGPIOInterrupts();
    InitGameDisplay();
    BaseType_t created = xTaskCreate(GameTask, "game", configMINIMAL_STACK_SIZE + 256, nullptr, 2, nullptr);
    configASSERT(created == pdPASS); // Kontrola, ze se task podarilo vytvorit.
}

int main()
{
    StartReactionGame();
    vTaskStartScheduler(); // FreeRTOS od teto chvile planuje vytvorene tasky.
    for (;;) {}
}
