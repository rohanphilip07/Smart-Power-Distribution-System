# Hardware Configuration

## Main Controller (ESP32 - COM3)

| Component | GPIO | Function |
|-----------|------|----------|
| Red LED | GPIO 13 | Zone 1 load |
| Yellow LED | GPIO 26 | Zone 2 load |
| Power LED | GPIO 25 | System power indicator |
| Push Button 1 | GPIO 32 | Manual load isolation |
| Push Button 2 | GPIO 33 | Simulated fault input |
| Voltage Input | GPIO 34 | ADC monitoring |
| OLED SDA | GPIO 27 | I2C data |
| OLED SCL | GPIO 14 | I2C clock |

## Remote Controller (ESP32 - COM4)

| Component | GPIO | Function |
|-----------|------|----------|
| Load LED | GPIO 13 | Zone 3 load indicator |
| Transmission LED | GPIO 25 | Packet queue indicator |
| Error LED | GPIO 26 | Transmission queue error |

## Power Supply

- Both ESP32 controllers are powered through USB.
- The OLED is powered by two 1.5V AA batteries
  connected in series.
- Measured battery supply voltage: 3.14V.
- The OLED and main controller share a common ground.

## Experimental Measurements

Five 10k-ohm resistors connected in parallel:

- Theoretical resistance: 2000 ohms
- Measured resistance: 1980 ohms
- Percentage error: 1%

## Communication Protocol

- Protocol: ESP-NOW
- Status transmission interval: 1000 ms
- Communication timeout: 3500 ms
- OLED interface: I2C
- OLED address: 0x3C

## Safety and Design Limitations

- LED loads simulate electrical distribution zones.
- Fault conditions are manually simulated.
- LED current-limiting resistors are required.
- This prototype is not designed for high-voltage
  or utility-grade protection applications.
- Voltage monitoring requires further validation.
