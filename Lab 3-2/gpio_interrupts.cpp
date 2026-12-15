#include "gpio_interrupts.h"
#include "semphr.h"
#include "fsl_gpio.h"
#include "mcxn-kit.h"

namespace
{
// Bitove masky vybiraji piny 18 a 20 z GPIO portu 3.
constexpr uint32_t masks[] = {1U << 18, 1U << 20};
constexpr uint32_t allButtons = masks[0] | masks[1];
DigitalIn buttons[] = {P3_18, P3_20}; // Stisk = 0, uvolneni = 1.
SemaphoreHandle_t pressed; // ISR probudi herni task pri stisku.
volatile bool armed[2] = {false, false}; // Povoleni dalsiho stisku po uvolneni.
volatile TickType_t lastEdge[2] = {0, 0}; // Cas posledni hrany kazdeho tlacitka.
volatile bool accepting = false; // Hra prave prijima prvni stisk pokusu.
Press firstPress; // Data udalosti; semafor pouze oznami jejich pripravenost.

// Nove stisknuti povolime az po 30 ms stabilniho uvolneni.
void ReleaseTask(void *)
{
    for (;;)
    {
        // Ochrana sdileneho stavu pred soucasnou zmenou v ISR.
        taskENTER_CRITICAL();
        TickType_t now = xTaskGetTickCount();
        for (unsigned i = 0; i < 2; ++i)
            if (buttons[i].read() && now - lastEdge[i] >= pdMS_TO_TICKS(30))
            {
                armed[i] = true;
            }
        taskEXIT_CRITICAL();
        vTaskDelay(pdMS_TO_TICKS(5)); // Mezi kontrolami muze bezet jiny task.
    }
}
}

// Kratka ISR: zaznamena tlacitko a cas, pak uvolni semafor.
// extern "C" zachova nazev obsluhy ocekavany tabulkou preruseni.
extern "C" void GPIO30_IRQHandler()
{
    uint32_t flags = GPIO_GpioGetInterruptFlags(GPIO3) & allButtons;
    GPIO_GpioClearInterruptFlags(GPIO3, flags); // Potvrzeni obsluhovanych hran.
    TickType_t now = xTaskGetTickCountFromISR();
    BaseType_t wake = pdFALSE; // Semafor muze probudit task s vyssi prioritou.
    for (unsigned i = 0; i < 2; ++i)
    {
        if (!(flags & masks[i]))
        {
            continue;
        }
        lastEdge[i] = now; // Kazdy zakmit znovu zacne interval 30 ms.
        if (buttons[i].read())
        {
            continue; // Uvolneni pouze zacina debounce.
        }
        bool valid = armed[i];
        armed[i] = false; // Dalsi zakmity ignorujeme az do stabilniho uvolneni.
        if (valid && accepting)
        {
            accepting = false; // V pokusu se uchova jen prvni stisk.
            firstPress.button = i == 0 ? Button::Left : Button::Right;
            firstPress.tick = now;
            xSemaphoreGiveFromISR(pressed, &wake);
        }
    }
    portYIELD_FROM_ISR(wake); // Pripadne okamzite prepnuti na probuzeny task.
}

void InitGPIOInterrupts()
{
    pressed = xSemaphoreCreateBinary();
    configASSERT(pressed);
    BaseType_t created = xTaskCreate(ReleaseTask, "buttons", configMINIMAL_STACK_SIZE + 100, nullptr, 3, nullptr);
    configASSERT(created == pdPASS);
    // Priorita musi umoznovat volani FreeRTOS funkci z ISR.
    NVIC_SetPriority(GPIO30_IRQn, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY + 1);
    GPIO_GpioClearInterruptFlags(GPIO3, allButtons);
    // Obe hrany umozni sledovat stisk i stabilni uvolneni.
    GPIO_SetPinInterruptConfig(GPIO3, 18, kGPIO_InterruptEitherEdge);
    GPIO_SetPinInterruptConfig(GPIO3, 20, kGPIO_InterruptEitherEdge);
    EnableIRQ(GPIO30_IRQn);
}

// Smaze minulou udalost; drzene tlacitko zustane zablokovane.
void BeginButtonTrial()
{
    taskENTER_CRITICAL();
    accepting = false;
    xSemaphoreTake(pressed, 0); // Odstraneni pripadneho stareho signalu bez cekani.
    firstPress = Press{};
    GPIO_GpioClearInterruptFlags(GPIO3, allButtons);
    for (unsigned i = 0; i < 2; ++i)
        if (!buttons[i].read())
        {
            armed[i] = false;
        }
    accepting = true;
    taskEXIT_CRITICAL();
}

// Blokujici cekani na semafor, bez busy waiting.
bool WaitForButton(TickType_t timeout)
{
    // true = prisel stisk, false = vyprsel casovy limit.
    return xSemaphoreTake(pressed, timeout) == pdTRUE;
}

// Vola hra v kriticke sekci tesne pred rozsvicenim stimulu.
bool ButtonPending()
{
    if (firstPress.button != Button::None)
    {
        return true;
    }
    // Hrana pred stimulem muze jeste cekat na obsluhu ISR. Zachytime ji
    // zde pod stejnou kritickou sekci, aby nemohla prejit do GO reakce.
    uint32_t flags = GPIO_GpioGetInterruptFlags(GPIO3);
    for (unsigned i = 0; i < 2; ++i)
    {
        if ((flags & masks[i]) && armed[i] && !buttons[i].read())
        {
            armed[i] = false;
            accepting = false;
            firstPress.button = i == 0 ? Button::Left : Button::Right;
            firstPress.tick = xTaskGetTickCount();
            xSemaphoreGive(pressed);
            return true;
        }
    }
    return false;
}

// Pri indikaci vysledku uz dalsi stisky neprijimame.
Press EndButtonTrial()
{
    taskENTER_CRITICAL();
    accepting = false;
    Press result = firstPress;
    taskEXIT_CRITICAL();
    return result;
}
