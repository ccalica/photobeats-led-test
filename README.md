# PhotoBeats LED Test

LED driver test firmware for PhotoBeats brainwave entrainment glasses using ESP32-C6 and addressable LEDs.

## Hardware

### Components

- **Microcontroller**: Seeed Studio XIAO ESP32C6
- **LEDs**: SK6812 RGBW or WS2812B (6 LEDs total, 3 per eye)
  - Recommended: Voron 2.4 Stealthburner LED Kit (SK6812 RGBW)
- **Level Shifter**: 74AHCT125 quad buffer (3.3V to 5V logic)
- **Capacitor**: 1000µF electrolytic (6.3V or higher)
- **Resistor**: 330Ω (data line protection)
- **Power Supply**: 5V, 500mA minimum

### Circuit Diagram

```
ESP32-C6          74AHCT125          SK6812/WS2812B
  3.3V -------------------------------- Vcc
                     |
GPIO8 ---[330Ω]--- 1A ---- 1Y ----- Data In
                     |
                    /OE (to GND)
                     |
  GND ------------- GND ------------ GND
                                      |
                            [1000µF]  |
                                 |    |
  5V ------------------------- +5V ---+
```

### Pin Connections

| ESP32-C6 Pin | Connection | Notes |
|--------------|------------|-------|
| GPIO8 | LED Data (via level shifter) | Standard for addressable LEDs |
| 3.3V | 74AHCT125 Vcc | Logic power |
| GND | Common ground | Connect all grounds together |
| 5V | LED power supply | 500mA recommended for 6 LEDs |

### Why Level Shifter?

WS2812B/SK6812 LEDs powered at 5V require ≥3.5V (0.7 × 5V) for logic HIGH. The ESP32-C6 outputs 3.3V, which is below spec and may cause unreliable operation.

**Solutions:**
1. **74AHCT125 level shifter** (recommended): Converts 3.3V to 5V logic reliably
2. **Diode trick** (alternative): Add 1N4001 diode in series with LED +5V to drop voltage to ~4.3V, making 3.3V within spec

## Software

### Prerequisites

- [PlatformIO](https://platformio.org/) installed
- ESP-IDF 4.1 or higher (automatically managed by PlatformIO)

### Dependencies

The project uses the `led_strip` component v2.5.3 from ESP-IDF Component Registry, declared in `main/idf_component.yml`:

```yaml
dependencies:
  espressif/led_strip: "^2.5.3"
  idf:
    version: ">=4.1.0"
```

PlatformIO will automatically download this component during the first build.

### Building

```bash
# Clone the repository
git clone https://github.com/ccalica/photobeats-led-test.git
cd photobeats-led-test

# Build the project
pio run

# Upload to ESP32-C6
pio run --target upload

# Monitor serial output
pio device monitor
```

Or use PlatformIO's combined command:

```bash
pio run --target upload && pio device monitor
```

### Test Suite

The firmware runs a comprehensive test suite on startup:

1. **Basic Color Test**: Cycles through R, G, B on all LEDs
2. **Square Wave Test**: 10Hz on/off flicker (alpha frequency)
3. **Sine Wave Test**: 10Hz smooth brightness modulation
4. **Frequency Ramp Test**: 8Hz → 1Hz over 30 seconds (alpha to delta)
5. **Independent Eye Control**: Tests left/right LED groups separately
6. **Refresh Timing Test**: Measures LED update performance

All tests use low brightness (20-100/255) for eye safety.

## Brainwave Frequencies

The test firmware includes examples for key entrainment frequencies:

| Frequency | Brainwave | Mental State | Use Case |
|-----------|-----------|--------------|----------|
| 1-4 Hz | Delta | Deep sleep | Sleep induction |
| 4-8 Hz | Theta | Deep relaxation, meditation | Meditation, creativity |
| 8-12 Hz | Alpha | Relaxed alertness | Stress relief, calm focus |
| 12-15 Hz | SMR/Beta | Focused calm | Concentration |
| 10 Hz | Peak Alpha | Optimal relaxation | Default test frequency |

## Safety

**⚠️ IMPORTANT: Photosensitive Epilepsy Warning**

Flashing lights at 5-30 Hz (especially 15-20 Hz) can trigger seizures in photosensitive individuals (~1 in 4,000 people). This test firmware:

- Avoids the dangerous 15-20 Hz range
- Uses low brightness by default
- Uses green LEDs (safer than red)
- Tests at safe frequencies (1-10 Hz)

**Do not modify to use:**
- Frequencies 15-20 Hz
- High brightness (>100/255)
- Saturated red color
- Red/blue alternating patterns

## Customization

### Changing Test Frequencies

Edit `app_main()` in `main/main.c`:

```c
// Example: Test 7Hz theta frequency for 15 seconds
test_sine_wave(7.0f, 15);
```

### Adjusting Brightness

Modify brightness constants in each test function:

```c
const uint8_t brightness = 30;  // 0-255, start with <50 for safety
```

### SK6812 RGBW Configuration

For RGBW LEDs, update `configure_led_strip()`:

```c
led_strip_config_t strip_config = {
    // ...
    .led_pixel_format = LED_PIXEL_FORMAT_GRBW,  // Add W channel
    // ...
};

// Then use 4-channel function:
led_strip_set_pixel_rgbw(led_strip, index, r, g, b, w);
```

## Troubleshooting

| Issue | Possible Cause | Solution |
|-------|---------------|----------|
| LEDs don't light up | Power issue | Check 5V supply, verify GND connections |
| Wrong colors | Pixel format mismatch | Try LED_PIXEL_FORMAT_RGB instead of GRB |
| Flickering/noise | Logic level too low | Add level shifter or use diode trick |
| Component not found | Missing idf_component.yml | Ensure file exists in `main/` directory |
| First LED wrong, rest OK | Damaged LED | Connect data to second LED instead |

### Debug Logging

Enable verbose logging in `platformio.ini`:

```ini
build_flags =
    -DLOG_LOCAL_LEVEL=ESP_LOG_DEBUG
```

## Hardware Performance

The ESP32-C6 RMT peripheral can refresh 6 LEDs in approximately **30-50 µs**, allowing for refresh rates well above 1 kHz, far exceeding the requirements for brainwave entrainment (typically <40 Hz).

**RMT Peripheral Details:**
- 2 channels available (vs 8 on original ESP32)
- 10 MHz resolution (0.1 µs per tick)
- No DMA support on ESP32-C6 (unlike ESP32-S3)
- Handles WS2812B/SK6812 timing automatically

## License

MIT

## Related

- [PhotoBeats Research](https://github.com/ccalica/claudecode-assistant/tree/main/projects/photobeats) - Background research on brainwave entrainment
- [Voron Stealthburner LED Kit](https://www.aliexpress.com/) - Recommended LED hardware
- [ESP-IDF led_strip Component](https://components.espressif.com/components/espressif/led_strip) - Official documentation

## Contributing

This is a test project for hardware development. Feel free to fork and experiment, but be mindful of photosensitive epilepsy risks when modifying frequencies or brightness.
