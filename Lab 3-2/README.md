# Go/No-Go Reaction Game

A FreeRTOS game that measures reaction time and tests whether the player can avoid responding to the wrong stimulus. It combines GPIO interrupts, button debouncing, tasks and semaphores.

## Game Flow

- The middle RGB LED shows red for 200 ms to prepare the player
- After a random 1000–3000 ms delay, the left or right RGB LED lights up red or green
- Green means press the button on the same side: `P3_18` for left and `P3_20` for right
- Red means do not press either button
- The response window is 1500 ms; a press before the stimulus is an early response
- Only the first valid press counts, and held buttons must be released before being accepted again
- Results are displayed for one second before the next trial

## Results

| Result | Meaning |
| --- | --- |
| `GO_OK` | Correct button pressed on green; reaction time is measured |
| `WRONG` | Opposite button pressed on green |
| `NOGO_OK` | No press during the full red response window |
| `NOGO_FAIL` | A button pressed on red |
| `EARLY` | A button pressed before the stimulus |
| `TIMEOUT` | No response to green within the time limit |

A correct GO response lights one red LED per started 100 ms, up to all eight LEDs; the exact time is printed on the serial console. A successful NO-GO response briefly lights the middle RGB green for 300 ms. Any error flashes all eight red LEDs three times.

Each console result includes the trial number, stimulus side and color, pressed button and result. Reaction time is calculated from the interrupt timestamp, before console output or result display can affect it.

## Project Structure

- `main-sem-int.cpp`: board initialization, trial timing, random stimuli and evaluation
- `gpio_interrupts.cpp` and `gpio_interrupts.h`: first-press capture, interrupt handling, release debouncing and semaphore signaling
- `game_display.cpp` and `game_display.h`: trial data, LED feedback and a separate display task

The interrupt handler records the event and wakes the game task. A release task rearms buttons after 30 ms of stable release, and semaphores coordinate the game and result display without busy waiting.

## Usage

Add these files to the course MCU `sem_int` project with FreeRTOS, the board SDK and `mcxn-kit.h`, then build and flash the board. Open the serial debug console to view trial results. This folder contains application sources, not the complete MCU workspace or board configuration.
