# Christmas Lock Box

> *over-engineering gift wrapping since 2021*

The Christmas Lock Box is a wooden lock-box with an electronic release mechanism built specifically to provide
a variety of lock mechanisms for a variety of challenging fun.

View more information on my blog:
[https://blog.stanleysolutionsnw.com/a-different-way-to-wrap-gifts.html](https://blog.stanleysolutionsnw.com/a-different-way-to-wrap-gifts.html)

![lock-box](https://engineerjoe440.github.io/stanley-solutions-blog/263718619_489805155698943_4659655016610554471_n.jpg)

## Puzzle order

The puzzles must be solved in the following order:

| Order | Puzzle | Goal |
| ----: | ------ | ---- |
| 1 | [Matrix keypad](#matrix-keypad) | Enter the keypad code. |
| 2 | [RGB pattern](#rgb-pattern-puzzle) | Press the buttons to match the flashed color pattern. |
| 3 | [Binary switches](#binary-switches) | Set two binary values on the four-position switch bank. |
| 4 | [Morse wire](#morse-wire) | Follow the Morse prompt to cut or enter a wire response. |
| 5 | [RGB color](#rgb-color-puzzle) | Match the displayed RGB target color. |
| 6 | [Compass](#compass) | Point the box north. |
| 7 | [Knock](#knock) | Repeat the prompted knock sequence. |

## Matrix keypad

The keypad tracks the last three characters entered. Enter `1B5` in that order
to pass the keypad stage. If more characters are entered, the most recent
three characters remain the active input.

## RGB pattern puzzle

At startup a random five-color sequence of red, green, and blue is chosen and
printed to the serial console (e.g. `RGB Pattern: RGBRG`). The RGB LED flashes
the sequence twice (400 ms on every 600 ms). Once the sequence finishes, press
the matching red, green, and blue buttons in order, roughly in time with the
flashes (each press within 500 ms of its expected time, measured from the
first press). The serial console updates a single line such as
`[ R - G - x - B - _ ]`: `x` marks a wrong or mistimed press or a missed
position, and `_` marks a position still awaiting input. After all five
positions, any `x` causes the pattern to replay. The first press starts the
timing, so the puzzle waits indefinitely for it.

## Binary switches

Set the four binary switches to display `4`, as determined by the 1, 2, 4,
and 8 switch positions. After that value is held, set the switches to display
`13`. The 7-segment display shows the required value for each step.

## Morse wire

Every 20 seconds, the box sends a Morse-code prompt. The prompt identifies
one of the available green, red, or black wires at random. Cut the prompted
wire to advance. When no cut wire is available, the prompt instead sends
`two`, and entering `2` on the keypad provides the answer.

## RGB color puzzle

The LED first displays the target color for five seconds. Hold the red, green,
or blue button to increase that channel; the channels can be adjusted in any
order or simultaneously, and wrap from 255 to 0. The LED shows the current mix.
The serial console also shows the mix, updating the same line with backspaces
up to four times per second (use a terminal that interprets backspaces).
As soon as the mix matches the target within the puzzle's tolerance, the box
advances. After five seconds without a change, the LED flashes white twice and
displays the target again, then adjustment resumes with the previous mix. Button
input is ignored while the flashes and target are displayed. Connect the red,
green, and blue buttons to pins 28, 29, and 30 respectively, with each button
switching its pin to ground (the internal pull-ups are enabled).

## Compass

Hold the box so it points north. The compass checks repeated heading readings;
the box advances while the measured heading remains within 20 degrees of
the north-bearing threshold.

## Knock

The box demonstrates the “Shave and a Haircut” rhythm with the servo and
then waits for the user's knocks. Detection is based on a calibrated knock
threshold, and two detected knocks are enough to advance to the unlocked
state.

## Materials

| Description | Link | Note |
| --- | --- | --- |
| Wooden Box | <https://a.co/d/jcqNhWo> (Amazon) | |
| 12V Battery | <https://a.co/d/hcnMab9> (Amazon) | |
| Arduino Mega | <https://a.co/d/dSJC2gP> (Amazon) | |
| Solenoid Latch | <https://a.co/d/2qauB1N> (Amazon) | |
| Rotary Switches | <https://a.co/d/37TKXBy> (Amazon) | |
| Slide-Switches | <https://a.co/d/eWj50A7> (Amazon) | |
| 7-Segment LED Displays | <https://a.co/d/6R7Bvk0> (Amazon) | |
| Matrix Keypad | <https://a.co/d/iopOzlX> (Amazon) | |
| LED Mounts | <https://a.co/d/decipzy> (Amazon) | |
| Power Transistor | <https://a.co/d/66PgUm3> (Amazon) | Ensure Transistor is large enough for solenoid load. |
| Piezo Electric Beeper | <https://a.co/d/10LGunH> (Amazon) | |
| Compass Magnetometer | <https://a.co/d/c4yp0xJ> (Amazon) | |

> ***NOTE:***
>
> Various other resistors, LEDs, and other items were also used, but they're at your own discretion.
