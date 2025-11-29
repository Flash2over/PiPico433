#ifndef WIZNET_CONFIG_H
#define WIZNET_CONFIG_H

// WizNet W5500 SPI Pin Configuration (Actual HAT)
#define W5500_SPI_PORT spi0
#define W5500_SCK_PIN  18  // GP18 -> SPI0 SCK
#define W5500_MOSI_PIN 19  // GP19 -> SPI0 TX (MOSI)
#define W5500_MISO_PIN 16  // GP16 -> SPI0 RX (MISO)
#define W5500_CS_PIN   17  // GP17 -> SPI0 CSn
#define W5500_RST_PIN  20  // GP20 -> RSTn
#define W5500_INT_PIN  21  // GP21 -> INTn

// Network Configuration  
#define MAC_ADDR {0x02, 0x50, 0x49, 0x43, 0x4F, 0x33}  // "PICO3" in hex
#define USE_DHCP 1

// Socket.IO Configuration
#define SOCKETIO_SERVER "192.168.1.10"
#define SOCKETIO_PORT 58236
#define SOCKETIO_PATH "/socket.io/"

// CC1101 SPI Configuration
#define CC1101_SPI_PORT spi1
#define CC1101_SCK_PIN  10
#define CC1101_MOSI_PIN 11
#define CC1101_MISO_PIN 8
#define CC1101_CS_PIN   9
#define CC1101_GDO0_PIN 15
#define CC1101_GDO2_PIN 14

#endif