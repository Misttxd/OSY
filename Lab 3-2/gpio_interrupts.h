#pragma once
#include "FreeRTOS.h"
#include "task.h"

enum class Button { None, Left, Right };
// Prvni platny stisk a jeho cas ve FreeRTOS ticich.
struct Press
{
    Button button = Button::None; // None znamena, ze zadny stisk neprisel.
    TickType_t tick = 0; // Okamzik detekce stisku, nikoliv cas zpracovani taskem.
};

// Preruseni zaznamena prvni stisk; task hlida stabilni uvolneni tlacitek.
void InitGPIOInterrupts();
void BeginButtonTrial();
bool WaitForButton(TickType_t timeout);
Press EndButtonTrial();
// Volat v kriticke sekci pred stimulem; zachyti i neobslouzenou hranu.
bool ButtonPending();
