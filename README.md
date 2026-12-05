# BBC micro:bit v1.5 Duino-Coin Miner

An optimized Duino-Coin mining firmware for the BBC micro:bit v1.5, using its Nordic nRF51822 ARM Cortex-M0 processor.

The firmware works with the unmodified Official Duino-Coin AVR Miner 4.3. No custom PC-side miner is required.

## Current status

The first successful physical hardware test achieved:

- Approximately 1.55 kH/s
- 47 accepted shares
- 0 rejected shares
- Difficulty 333
- 115200 baud serial communication
- Official AVR Miner 4.3 without host-side modifications

This was an initial successful test. Longer stability testing is still ongoing, and performance may vary depending on difficulty, pool conditions and hardware.

## Hardware

- BBC micro:bit v1.5
- Nordic nRF51822
- ARM Cortex-M0
- USB serial connection through the onboard interface controller

This firmware has not been tested on the micro:bit v2.

## Requirements

- BBC micro:bit v1.5
- Data-capable micro-USB cable
- Official Duino-Coin AVR Miner 4.3
- Windows, Linux or another system supported by the official miner

## Installation

1. Download the HEX file from the `Build` directory.
2. Connect the BBC micro:bit v1.5 through USB.
3. Copy the HEX file to the `MICROBIT` drive.
4. Wait for the flashing process to finish.
5. Close PuTTY, Arduino Serial Monitor and any other program using the serial port.
6. Start the unmodified Official AVR Miner 4.3.
7. Select the micro:bit serial port.
8. Use a serial speed of 115200 baud.

## Development journey

The first experimental firmware versions were unstable.

Historical tests included:

- Approximately 289–472 H/s
- One run with 224 accepted and 214 rejected shares
- Later patched versions that failed the initial board test

Instead of continuing to patch the accumulated problems, the firmware was rebuilt from the ground up for the micro:bit v1.5.

The resulting implementation reached approximately 1.55 kH/s with 47 accepted and 0 rejected shares in the initial successful hardware test.

I’m dyslexic, so some of the tiny mistakes were exceptionally good at hiding from me. Unfortunately for them, I was also too stubborn to give up.

## Compatibility

The firmware was physically tested with:

- Official Duino-Coin AVR Miner 4.3
- Unmodified host-side miner
- BBC micro:bit v1.5
- 115200 baud

A custom miner is not required.

## Acknowledgements

Special thanks to Eisberg for personally offering to review the code and help identify the rejected-share problem.

The original issue appeared to involve response handling, but the final solution was a clean ground-up rewrite.

Thanks also to the Duino-Coin contributors and community.

## Disclaimer

This is an experimental community project.

Hashrate, difficulty, latency and share acceptance may vary. The initial result does not guarantee identical performance or long-term stability on every device.

Duino-Coin and micro:bit are names belonging to their respective projects and organizations.
