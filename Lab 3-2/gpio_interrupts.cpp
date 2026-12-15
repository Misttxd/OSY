#include "gpio_interrupts.h"
#include "semphr.h"
#include "fsl_gpio.h"
#include "mcxn-kit.h"

namespace
{
// Bit masks select pins 18 and 20 from GPIO port 3.
constexpr uint32_t masks[] = {1U << 18, 1U << 20};
constexpr uint32_t allButtons = masks[0] | masks[1];
DigitalIn buttons[] = {P3_18, P3_20}; // Pressed = 0, released = 1.
SemaphoreHandle_t pressed; // ISR wakes the game task on a press.
volatile bool armed[2] = {false, false}; // Allow another press after release.
volatile TickType_t lastEdge[2] = {0, 0}; // Time of the last edge for each button.
volatile bool accepting = false; // The game is accepting the first press of the trial.
Press firstPress; // Event data; the semaphore only signals that it's ready.

// Allow a new press only after 30 ms of stable release.
void ReleaseTask(void *)
{
    for (;;)
    {
        // Protect shared state from being changed in the ISR at the same time.
        taskENTER_CRITICAL();
        TickType_t now = xTaskGetTickCount();
        for (unsigned i = 0; i < 2; ++i)
            if (buttons[i].read() && now - lastEdge[i] >= pdMS_TO_TICKS(30))
            {
                armed[i] = true;
            }
        taskEXIT_CRITICAL();
        vTaskDelay(pdMS_TO_TICKS(5)); // Another task can run between checks.
    }
}
}

// Short ISR: records the button and time, then gives the semaphore.
// extern "C" keeps the handler name expected by the interrupt table.
extern "C" void GPIO30_IRQHandler()
{
    uint32_t flags = GPIO_GpioGetInterruptFlags(GPIO3) & allButtons;
    GPIO_GpioClearInterruptFlags(GPIO3, flags); // Acknowledge the handled edges.
    TickType_t now = xTaskGetTickCountFromISR();
    BaseType_t wake = pdFALSE; // The semaphore can wake a higher priority task.
    for (unsigned i = 0; i < 2; ++i)
    {
        if (!(flags & masks[i]))
        {
            continue;
        }
        lastEdge[i] = now; // Each bounce restarts the 30 ms interval.
        if (buttons[i].read())
        {
            continue; // Release only starts debounce.
        }
        bool valid = armed[i];
        armed[i] = false; // Ignore further bounces until a stable release.
        if (valid && accepting)
        {
            accepting = false; // Only the first press is kept in a trial.
            firstPress.button = i == 0 ? Button::Left : Button::Right;
            firstPress.tick = now;
            xSemaphoreGiveFromISR(pressed, &wake);
        }
    }
    portYIELD_FROM_ISR(wake); // Switch to the woken task immediately if needed.
}

void InitGPIOInterrupts()
{
    pressed = xSemaphoreCreateBinary();
    configASSERT(pressed);
    BaseType_t created = xTaskCreate(ReleaseTask, "buttons", configMINIMAL_STACK_SIZE + 100, nullptr, 3, nullptr);
    configASSERT(created == pdPASS);
    // Priority must allow calling FreeRTOS functions from the ISR.
    NVIC_SetPriority(GPIO30_IRQn, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY + 1);
    GPIO_GpioClearInterruptFlags(GPIO3, allButtons);
    // Both edges allow tracking presses and stable releases.
    GPIO_SetPinInterruptConfig(GPIO3, 18, kGPIO_InterruptEitherEdge);
    GPIO_SetPinInterruptConfig(GPIO3, 20, kGPIO_InterruptEitherEdge);
    EnableIRQ(GPIO30_IRQn);
}

// Clears the previous event; a held button stays blocked.
void BeginButtonTrial()
{
    taskENTER_CRITICAL();
    accepting = false;
    xSemaphoreTake(pressed, 0); // Remove any old signal without waiting.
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

// Blocking wait on the semaphore, no busy waiting.
bool WaitForButton(TickType_t timeout)
{
    // true = a press arrived, false = timeout expired.
    return xSemaphoreTake(pressed, timeout) == pdTRUE;
}

// Called by the game in a critical section just before lighting the stimulus.
bool ButtonPending()
{
    if (firstPress.button != Button::None)
    {
        return true;
    }
    // An edge before the stimulus may still be waiting for the ISR. Catch it
    // here in the same critical section so it can't become a GO response.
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

// Don't accept more presses while showing the result.
Press EndButtonTrial()
{
    taskENTER_CRITICAL();
    accepting = false;
    Press result = firstPress;
    taskEXIT_CRITICAL();
    return result;
}
