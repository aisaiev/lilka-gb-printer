#ifndef GBP_PRINTER_OUTPUT_H
#define GBP_PRINTER_OUTPUT_H

#include <Arduino.h>
#include <functional>
#include <stddef.h>
#include <stdint.h>

// Progress callback: (currentPacket, totalPackets, message, completed)
typedef std::function<void(int, int, const String &, bool)>
    PrintProgressCallback;

/**
 * Game Boy Printer Output Module
 *
 * This module sends data to a real Game Boy Printer connected via GPIO pins.
 * It implements the Game Boy Printer protocol to send INIT, DATA, and PRINT
 * commands.
 *
 * Based on the Arduino interface by Raphaël Boichot and the GBCamera Android
 * Manager.
 *
 * Protocol:
 *  1. Send INIT command
 *  2. Wait 200 ms
 *  3. Send DATA packets (640 bytes each)
 *  4. Send an empty DATA packet (no payload)
 *  5. Send PRINT command
 *  6. Wait for printing to complete
 */

class GbpPrinterOutput {
public:
  struct Config {
    uint8_t pinSerialTx;      // TX to Arduino RX
    uint8_t pinSerialRx;      // RX from Arduino TX
    uint8_t pinArduinoEnable; // Pin to enable Arduino interface

    // Using Serial communication to Arduino Uno intermediary
    // Arduino handles direct 5V connection to printer
    Config() : pinSerialTx(43), pinSerialRx(44), pinArduinoEnable(14) {}
  };

  GbpPrinterOutput(const Config &config = Config());
  ~GbpPrinterOutput();

  // Lifecycle
  void begin();
  void end();

  // Printing functions
  bool printTestBanner();
  bool printImageData(const uint8_t *imageData, size_t dataLength);

  // Progress callback
  void setProgressCallback(PrintProgressCallback callback);

  // Print density control (0x00 to 0x7F, default 0x40)
  void setPrintDensity(uint8_t density);

  // Low-level communication (public for testing)
  uint8_t transferByte(uint8_t byteToSend);

  // Arduino control
  void turnOnArduino();
  void turnOffArduino();

private:
  Config m_config;
  bool m_initialized;
  HardwareSerial *m_serial; // Serial connection to Arduino
  PrintProgressCallback m_progressCallback;
  uint8_t m_printDensity; // 0x00-0x7F, default 0x40

  // Low-level communication
  void sendPacket(const uint8_t *packet, size_t length);

  // Protocol commands
  void sendInitCommand();
  void sendDataPacket(const uint8_t *tileData, size_t dataLength);
  void sendEmptyDataPacket();
  void sendPrintCommand(bool includeMargin = true);
  uint8_t sendInquiryCommand(); // Returns status byte

  // Status checking
  bool waitForPrinterReady(uint32_t timeoutMs = 10000,
                           bool allowPrintingFlag = false);

  // Utilities
  uint16_t calculateChecksum(const uint8_t *data, size_t length);
  void delay_us(uint32_t microseconds);
};

#endif // GBP_PRINTER_OUTPUT_H
