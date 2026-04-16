// -------------------- INCLUDES --------------------
#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "led_strip.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_random.h"
#include "esp_rom_sys.h"

// ---------------------------------------- HARDWARE CONFIGURATION ----------------------------------------
#define STROBE_PIN              GPIO_NUM_33     // Strobe Pin on the MSGEQ7
#define RESET_PIN               GPIO_NUM_27     // Reset Pin on the MSGEQ7
#define ANALOG_PIN              ADC_CHANNEL_6   // Output Pin on the MSGEQ7
#define LEDS_DATA_PIN           GPIO_NUM_21     // Din Pin of the addresable leds
adc_oneshot_unit_handle_t adc1_handle;          // ADC handle


// ---------------------------------------- LEDS CONFIGURATION ----------------------------------------
#define NUM_LEDS                49    // Number of leds in use
#define BRIGHTNESS              0.2   // Hard-coded brightness 
led_strip_handle_t led_strip;         // Led strip struct
typedef struct {                      // Struct to represent CRGB
    uint8_t r;
    uint8_t g;
    uint8_t b;
} rgb_t;
rgb_t leds[NUM_LEDS];                  // Array of a led strip color representation
rgb_t globalColor[7];                 // Color array to use in displaying functions
uint8_t masterHue = 0;                // Hue value supervisor


// ---------------------------------------- VISUAL CONFIGURATION ----------------------------------------
#define REFRESH_RATE_MS         10    // Refresh delay
#define NOISE_FLOOR             100   // Noise reduction threshold
#define DECAY_RATE              0.2  // Speed of band dropping (0.05 - slow, 0.5 - fast)
#define PEAK_DROP_SPEED         40    // Time in ms of peak indicator to drop by one level
#define PEAK_HOLD_TIME          600   // Time in ms of peak indicator hold 
int level[7];                         // An array to hold the values from the 7 frequency bands
float currentHeight[7];               // Float representation for fluent drop
int peakPosition[7];                  // Peak indicator index of each band
long peakTimer[7];                    // Timer for holding the peak indicator
long lastDropTime[7] = {0};           // Timer for dropping the peak indicator


// ---------------------------------------- HELP FUNCTIONS ----------------------------------------

/*
 * Returns time in ms from the start of the device
 */
int64_t millis() {
    return esp_timer_get_time() / 1000;
}

/*
 * Returns mapped value x from in_range [min, max] to out_range [min, max]
 */
long map(long x, long in_min, long in_max, long out_min, long out_max) {
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

/*
 * Constraints value x in between two arguments
 * a < x < b
 */
float constrain(float x, float a, float b) {
    if (x < a) return a;
    if (x > b) return b;
    return x;
}

/*
 * returns switched (Hue, Saturation, Value) -> (Red, Green, Blue) equivalent
 */
rgb_t hsv2rgb(uint8_t h, uint8_t s, uint8_t v) {
    rgb_t rgb;
    unsigned char region, remainder, p, q, t;

    if (s == 0) {
        rgb.r = v; rgb.g = v; rgb.b = v;
        return rgb;
    }

    region = h / 43;
    remainder = (h - (region * 43)) * 6;

    p = (v * (255 - s)) >> 8;
    q = (v * (255 - ((s * remainder) >> 8))) >> 8;
    t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;

    switch (region) {
        case 0: rgb.r = v; rgb.g = t; rgb.b = p; break;
        case 1: rgb.r = q; rgb.g = v; rgb.b = p; break;
        case 2: rgb.r = p; rgb.g = v; rgb.b = t; break;
        case 3: rgb.r = p; rgb.g = q; rgb.b = v; break;
        case 4: rgb.r = t; rgb.g = p; rgb.b = v; break;
        default: rgb.r = v; rgb.g = p; rgb.b = q; break;
    }
    return rgb;
}

// ---------------------------------------- LOGIC ----------------------------------------

/*
 * Returns the index of the diode array
 * based on its location in the matrix (zero, zero - lowest, leftmost)
 */
int getLedIndex(int band, int row) {
  if (row > 6) { row = 6; }
  else if (row < 0) { row = 0; }
  int index;
  if (band % 2 == 0) { index = (band * 7) + row; }
  else { index = (band * 7) + (6 - row); }
  return index;
}

/*
 * Processess the audio read from the MSGEQ7
 * reduces the noise, maps adc values to 0-7, sets appropriately the led bands,
 * animates the sound dropping effect and peak diode logic
 */
void processAudioLogic() {
  for (int band = 0; band < 7; band++) {
    int inputVal = level[band];
    if (inputVal < NOISE_FLOOR) inputVal = 0;
    float targetHeight = map(inputVal, NOISE_FLOOR, 4095, 0, 700) / 100.0; 
    targetHeight = constrain(targetHeight, 0.0, 7.0);

    if (targetHeight > currentHeight[band]) {
      currentHeight[band] = targetHeight;
    } 
    else if (currentHeight[band] > 0) { currentHeight[band] -= DECAY_RATE; }

    int ceilingIndex = (int)currentHeight[band];
    if (ceilingIndex >= 7) ceilingIndex = 6; 

    if (ceilingIndex >= peakPosition[band]) {
      peakPosition[band] = ceilingIndex;
      peakTimer[band] = millis();
    } 
    else {
      if (millis() - peakTimer[band] > PEAK_HOLD_TIME) {
        if(millis() - lastDropTime[band] > PEAK_DROP_SPEED) {
          if(peakPosition[band] > 0) { peakPosition[band]--; }
        lastDropTime[band] = millis();
        }
      }
    }
  }
}

/*
 * Funtion for filling the diodes - logic,
 * sets colors and levels on the matrix representation
 */
void setLedColumns() {
  for (int i=0; i<NUM_LEDS; i++) {
    leds[i] = {0, 0, 0};
  }
  for (int band = 0; band < 7; band++) {
    int barHeight = (int)currentHeight[band];
    if (barHeight > 7) barHeight = 7;

    for (int y = 0; y < barHeight; y++) {
      int index = getLedIndex(band, y);
      leds[index] = globalColor[band]; 
    }

    if (peakPosition[band] >= 0) {
      int peakIndex = getLedIndex(band, peakPosition[band]); 
      leds[peakIndex] = {255, 255, 255}; 
    }
  }
  for (int i = 0; i < NUM_LEDS; i++) {
    uint8_t r = leds[i].r * BRIGHTNESS;
    uint8_t g = leds[i].g * BRIGHTNESS;
    uint8_t b = leds[i].b * BRIGHTNESS;
    led_strip_set_pixel(led_strip, i, r, g, b);
  }
  led_strip_refresh(led_strip);
}

/*
 * Function to shift the hue value beside the program execution
 */
void updateHue() {
  static int64_t lastHueUpdate = 0;
  if (millis() - lastHueUpdate > 10) {
    masterHue++;
    lastHueUpdate = millis();
  }
  for(int band = 0; band < 7; band++) {
    uint8_t bandHue = masterHue + (band * 36);
    globalColor[band] = hsv2rgb(bandHue, 255, 255);
  }
}

// ---------------------------------------- INTERFACING HARDWARE ----------------------------------------

/*
* Function for testing 7 x 7 led matrix
* lighting up each led (with 50ms delay) with red color - column by column
*/
void testLeds(){
  for (int col = 0; col < 7; col++) {
    led_strip_clear(led_strip);
    if (col % 2 == 0) {
      for (int led = 0; led < 7; led++) {
        led_strip_set_pixel(led_strip, col * 7 + led, 50, 0, 0);
        led_strip_refresh(led_strip);
        vTaskDelay(pdMS_TO_TICKS(50)); // 50ms
      }
    } 
    else {
      for (int led = 6; led >= 0; led--) {
        led_strip_set_pixel(led_strip, col * 7 + led, 50, 0, 0);
        led_strip_refresh(led_strip);
        vTaskDelay(pdMS_TO_TICKS(50));
      }
    }
}
    led_strip_clear(led_strip);
    led_strip_refresh(led_strip);
}

/*
* Function for analog to digital contverter initialization
* Setting the ADC_ATTEN_DB_12 to widen the range over the vref (1.1V) to 3.3V
*/
void init_adc() {
  adc_oneshot_unit_init_cfg_t init_config1 = {.unit_id = ADC_UNIT_1,};
  adc_oneshot_new_unit(&init_config1, &adc1_handle);
  adc_oneshot_chan_cfg_t config = {
    .atten = ADC_ATTEN_DB_12, // Up to ~ 3.3V
    .bitwidth = ADC_BITWIDTH_DEFAULT,};
    adc_oneshot_config_channel(adc1_handle, ANALOG_PIN, &config);
}

/*
* Function for led strips configuration
*/
void init_leds() {
    led_strip_config_t strip_config = {
        .strip_gpio_num = LEDS_DATA_PIN,
        .max_leds = NUM_LEDS,
        .led_model = LED_MODEL_WS2812,
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
    };
    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = 10 * 1000 * 1000, // 10MHz
        .flags = { .with_dma = false },
    };
    led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip);
    led_strip_clear(led_strip);
}

/*
* Function for resetting the internal multiplexor of MSGEQ7 chip
* ensuring reset pulse width 1 us = 1000 ns (minimum in datasheet - 100 ns)
*/
inline void resetMUX(){
  gpio_set_level(RESET_PIN, 1);
  esp_rom_delay_us(1); // 1 us
  gpio_set_level(RESET_PIN, 0);
}

/*
* Function for looping through each band of internal multiplexor and saving in array
* ensuring:
* reset to strobe delay 200 us (minimum in datasheet - 72 us)
* strobe pulse width 100 us (minimum in datasheet - 18 us) and output settling time (minimum in datasheet - 36 us)
* strobe to strobe delay 200 us (minimum in datasheet - 72 us)
*/
void readMSGEQ7(){
  resetMUX();
  esp_rom_delay_us(200); // 200 us
  for(int bandNo = 0; bandNo < 7; bandNo++){
    gpio_set_level(STROBE_PIN, 0);
    esp_rom_delay_us(100); // 100 us
    int adc_raw;
    adc_oneshot_read(adc1_handle, ANALOG_PIN, &adc_raw);
    level[bandNo] = adc_raw;
    gpio_set_level(STROBE_PIN, 1);
    esp_rom_delay_us(200); // 200 us
  }
}

// ---------------------------------------- MAIN ----------------------------------------

/*
* Function invokes hardware initialization/
* Loops repeatedly reads MSGEQ7 and sets the leds matrix
*/
extern "C" void app_main(){
    gpio_config_t io_conf = {};
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = ((1ULL << STROBE_PIN) | (1ULL << RESET_PIN));
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&io_conf);

    gpio_set_level(RESET_PIN, 1);
    gpio_set_level(STROBE_PIN, 1);
    vTaskDelay(pdMS_TO_TICKS(1));
    gpio_set_level(RESET_PIN, 0);

    init_adc();
    init_leds();

    vTaskDelay(pdMS_TO_TICKS(1000)); // Power-up safety
    testLeds();
    masterHue = esp_random() % 255;

    while (1) {
        readMSGEQ7();
        updateHue();
        processAudioLogic();
        setLedColumns();
        vTaskDelay(pdMS_TO_TICKS(REFRESH_RATE_MS)); //FreeRTOS refresh time
    }
}