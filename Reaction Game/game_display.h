#pragma once
#include <stdint.h>
#include "gpio_interrupts.h"

enum class Result { GoOk, Wrong, NoGoOk, NoGoFail, Early, Timeout };
// One trial's data for evaluation, console and LEDs.
struct Trial
{
    unsigned number;
    bool left; // true = left RGB, false = right RGB.
    bool green; // true = GO (green), false = NO-GO (red).
    bool stimulated = false; // Stays false for EARLY.
    Press press;
    Result result = Result::Early;
    uint32_t milliseconds = 0; // Reaction time only for GO_OK.
};

void InitGameDisplay();
void ClearGameLeds();
void ShowPreparation();
void ShowStimulus(bool left, bool green);
// Passes the result to the display task and waits for the indication to finish.
void DisplayResult(const Trial &trial);
