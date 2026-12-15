#pragma once
#include "FreeRTOS.h"
#include "task.h"

enum class Button { None, Left, Right };
// First valid press and its time in FreeRTOS ticks.
struct Press
{
    Button button = Button::None; // None means no press arrived.
    TickType_t tick = 0; // Time the press was detected, not when the task processed it.
};

// The interrupt records the first press; a task checks for stable button release.
void InitGPIOInterrupts();
void BeginButtonTrial();
bool WaitForButton(TickType_t timeout);
Press EndButtonTrial();
// Call in a critical section before the stimulus; also catches an unhandled edge.
bool ButtonPending();
