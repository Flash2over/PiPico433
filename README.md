# PiPico433 - 433MHz RF Receiver

Raspberry Pi Pico project for receiving 433MHz RF signals using CC1101 transceiver and WizNet W5100S Ethernet HAT.

## Hardware

- **Raspberry Pi Pico**
- **WizNet W5100S Ethernet HAT** (SPI0)
- **CC1101 433MHz Transceiver** (SPI1)

## Features

- 433MHz ASK/OOK signal reception
- EV1527 protocol decoding
- WebSocket communication
- DHCP network configuration
- Real-time signal forwarding

## Pin Configuration

### WizNet W5100S (SPI0)
- SCK: GP18
- MOSI: GP19  
- MISO: GP16
- CS: GP17
- RST: GP20

### CC1101 (SPI1)
- SCK: GP10
- MOSI: GP11
- MISO: GP8
- CS: GP9
- GDO0: GP15
- GDO2: GP14

## Build

```bash
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

## Usage

1. Flash `PiPico433.uf2` to Pi Pico
2. Connect Ethernet cable
3. Configure WebSocket server in `wiznet_config.h`
4. Monitor serial output for received signals

## Protocol

Sends JSON messages via WebSocket:
```json
{
  "type": "ev1527",
  "address": "0x11222",
  "data": "0x4", 
  "raw": "0x112224",
  "source": "pico433"
}
```