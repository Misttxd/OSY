#pragma once
#include <stdint.h>
#include "gpio_interrupts.h"

enum class Result { GoOk, Wrong, NoGoOk, NoGoFail, Early, Timeout };
// Udaje jednoho pokusu pro vyhodnoceni, konzoli a LED.
struct Trial
{
    unsigned number;
    bool left; // true = leva RGB, false = prava RGB.
    bool green; // true = GO (zelena), false = NO-GO (cervena).
    bool stimulated = false; // Pri EARLY zustane false.
    Press press;
    Result result = Result::Early;
    uint32_t milliseconds = 0; // Reakcni cas pouze u GO_OK.
};

void InitGameDisplay();
void ClearGameLeds();
void ShowPreparation();
void ShowStimulus(bool left, bool green);
// Preda vysledek zobrazovacimu tasku a pocka na dokonceni indikace.
void DisplayResult(const Trial &trial);
