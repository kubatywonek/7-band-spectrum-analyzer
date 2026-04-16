# 7-Band Audio Spectrum Analyzer 🎵

This project is a 7-band audio spectrum analyzer based on the **ESP32** microcontroller and the **MSGEQ7** graphic equalizer display filter. The device analyzes an audio signal provided via a standard analog input and visualizes the frequency spectrum in real-time using an addressable LED matrix (49 LEDs in total, 7 bands x 7 LEDs).

## Features

* **Real-time Audio Visualization:** Processes analog audio signals and displays the spectrum using a 7-band representation.
* **Hardware Analysis:** Uses the MSGEQ7 IC to hardware-filter the audio signal into 7 distinct frequency bands (63Hz, 160Hz, 400Hz, 1kHz, 2.5kHz, 6.25kHz, and 16kHz).
* **Smooth Animations:** Implements custom decay rates and peak indicators for a fluid visual experience.
* **Peak Hold Indicator:** Features a falling peak indicator with configurable drop speeds and hold times.
* **Noise Reduction:** Includes an adjustable noise floor threshold to filter out background static.
* **Customizable Colors:** Generates continuous hue-shifted color palettes for a visually appealing display.

## Hardware Requirements

* **Microcontroller:** ESP32 (e.g., DOIT DevKit V1)
* **Audio Analysis IC:** MSGEQ7 (Seven Band Graphic Equalizer)
* **Display:** WS2812B Addressable LED Strip/Matrix (49 LEDs)
* **Audio Input:** Standard Analog Audio Interface
* **Power Supply:** 5V Power Supply (adequate for powering the ESP32 and LEDs)
* **Additional Components:** Resistors and capacitors (as per the MSGEQ7 datasheet for RC oscillator and audio coupling).

## Pin Configuration

The default pinout configured in the software (`main.cpp`) is as follows:

| Component | Pin Function | ESP32 Pin | Note |
| :--- | :--- | :--- | :--- |
| **MSGEQ7** | Strobe Pin | `GPIO 33` | Controls multiplexing |
| **MSGEQ7** | Reset Pin | `GPIO 27` | Resets the multiplexer |
| **MSGEQ7** | Analog Out (DC) | `ADC_CHANNEL_6` | Reads band amplitude |
| **LED Strip** | Data In (DIN) | `GPIO 21` | WS2812B data signal |

## Software Configuration

The project is built using the **ESP-IDF** framework (C/C++) via PlatformIO. Key visual parameters can be adjusted directly in `main.cpp`:

* `NUM_LEDS`: Total number of LEDs (**49**)
* `BRIGHTNESS`: Overall LED brightness (**0.2**)
* `REFRESH_RATE_MS`: Refresh delay in milliseconds (**10 ms**)
* `NOISE_FLOOR`: Threshold to ignore low-level noise (**100**)
* `DECAY_RATE`: Speed of the band dropping (**0.2**)
* `PEAK_DROP_SPEED`: Time in ms for the peak indicator to drop by one level (**40 ms**)
* `PEAK_HOLD_TIME`: Time in ms to hold the peak indicator before dropping (**600 ms**)

## Usage

1. **Clone the repository:**
   ```bash
   git clone <https://github.com/kubatywonek/7-band-spectrum-analyzer.git>
    ```
2. **Open the project:**

Open the repository folder in Visual Studio Code with the PlatformIO extension installed.

3. **Build and Upload:**

Ensure your ESP32 is connected via USB. Use the PlatformIO toolbar to build the project and upload the firmware to the board.

4. **Hardware Setup:**

Connect the audio source, MSGEQ7 circuit, and LED matrix according to the pin configuration. Power the device using a stable 5V supply.

## Details
This project involves comprehensive functional and hardware analysis, including custom PCB/assembly and noise protection. For more details regarding testing, algorithms, and hardware design, please contact me via [github](https://github.com/kubatywonek$0) or mail on ja.tywonek@gmail.com.

## Author
Jakub Tywonek - [profile](https://github.com/kubatywonek$0)
