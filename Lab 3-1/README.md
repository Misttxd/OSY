# FreeRTOS LED Exercises

Embedded C++ exercises for the MCU kit, using FreeRTOS tasks for button handling, LED animation and software PWM. Timing uses task delays rather than busy waiting.

## Contents

- `main.cpp`: a three-LED snake moving along eight red LEDs, including the PWM brightness extension
- `main-rgb.cpp`: independent brightness control for the middle RGB LED
- `main-semafor.cpp`: a railway signal with two red LEDs fading in opposite phases

Each file defines its own `main` and board initialization. Build one variant at a time.

## Controls and Behavior

### LED Snake

The two buttons (`P3_18` and `P3_19`) start the snake from either edge or change its direction without jumping to another position. It moves at a constant speed and bounces at the ends. Holding either button for one second stops it and turns the LEDs off; release both buttons before restarting.

Software PWM sets the head to 100 %, the middle to 50 % and the tail to 10 % brightness. Reversing direction swaps the head and tail brightness.

### RGB Control

Buttons 10, 11 and 12 (`P3_19`, `P3_20`, `P3_21`) gradually change the red, green and blue components while held. Button 9 (`P3_18`) switches between increasing and decreasing brightness; a long press resets all components and restores increasing mode. Each component stays within 0–100 %, independently of the others.

### Railway Signal

Two LEDs fade in opposite directions, keeping their combined brightness at 100 %. One button requests a stop when the left LED reaches 50 % while rising, and the other requests a stop at 50 % while falling. A further press resumes the cycle. Two short full-brightness flashes of the left LED indicate startup.

## Usage

Use the supplied MCU course workspace with FreeRTOS, board support and `mcxn-kit.h`. Include only the selected variant in the build, then flash it to the kit. The board support files, FreeRTOS configuration and complete IDE project are not included in this folder. The PWM implementation needs a tick configuration capable of the 1 ms delays used in the code.
