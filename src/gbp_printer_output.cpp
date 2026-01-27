#include "gbp_printer_output.h"

// Game Boy Printer Protocol Constants
static const uint8_t GBP_PREAMBLE[] = {0x88, 0x33};
static const uint8_t GBP_COMMAND_INIT = 0x01;
static const uint8_t GBP_COMMAND_DATA = 0x04;
static const uint8_t GBP_COMMAND_PRINT = 0x02;
static const uint8_t GBP_COMMAND_INQUIRY = 0x0F;
static const uint8_t GBP_STATUS[] = {0x00, 0x00};

// Test banner data - MUST BE 640 BYTES (40 tiles × 16 bytes)
static const uint8_t TEST_BANNER_DATA[] = {
    0xC3, 0xD8, 0xC3, 0xD8, 0xC3, 0xD8, 0xC3, 0xD8, 0xC3, 0xD8, 0xC3, 0xD8,
    0xC3, 0xD8, 0xC3, 0xD8, 0x18, 0x00, 0x3C, 0x00, 0x3C, 0x00, 0x18, 0x00,
    0x01, 0x00, 0x01, 0x00, 0x00, 0x18, 0x00, 0x3C, 0xC0, 0xC0, 0x06, 0x00,
    0x06, 0x00, 0xC0, 0x00, 0xE0, 0x00, 0xE0, 0x00, 0xC0, 0x00, 0x00, 0x06,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x01, 0x01, 0x03, 0x02,
    0x07, 0x04, 0x0E, 0x0F, 0x1F, 0x31, 0x3E, 0x60, 0x7D, 0xC0, 0xF9, 0x84,
    0xF3, 0x0F, 0xEF, 0x1F, 0xF8, 0x34, 0x00, 0x00, 0x00, 0x80, 0x80, 0x80,
    0x80, 0x80, 0xF0, 0xF0, 0xF8, 0xF8, 0xF8, 0xF8, 0x80, 0x80, 0x00, 0x05,
    0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00,
    0x00, 0x10, 0x00, 0x55, 0x00, 0x00, 0xFF, 0xFF, 0xFE, 0x9C, 0xBE, 0xDC,
    0xFE, 0x9C, 0xBE, 0xDC, 0xFE, 0x80, 0x00, 0x55, 0x00, 0x00, 0xC0, 0xC0,
    0xC0, 0xC0, 0xCF, 0xCF, 0xDF, 0xD8, 0xDF, 0xD3, 0xD7, 0xDB, 0x00, 0x55,
    0x00, 0x00, 0x07, 0x07, 0x07, 0x04, 0xE7, 0xE6, 0xF7, 0x76, 0xB3, 0x32,
    0xB3, 0x32, 0x00, 0x55, 0x00, 0x00, 0xE7, 0xE7, 0x67, 0x64, 0x67, 0x66,
    0x67, 0x66, 0x63, 0x62, 0x63, 0x62, 0x00, 0x55, 0x00, 0x00, 0xE0, 0xE0,
    0x60, 0x60, 0x63, 0x63, 0x67, 0x66, 0x67, 0x64, 0x65, 0x66, 0x00, 0x55,
    0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0xF9, 0xF9, 0xFD, 0x1D, 0xED, 0xCD,
    0xED, 0xCD, 0x00, 0x55, 0x00, 0x00, 0xF0, 0xF0, 0xB0, 0x30, 0xB0, 0x30,
    0xB0, 0x30, 0xB0, 0x30, 0xB0, 0x30, 0x00, 0x00, 0x01, 0x41, 0x02, 0x02,
    0x02, 0x42, 0x02, 0x02, 0x02, 0x42, 0x02, 0x02, 0x02, 0x42, 0xFE, 0xFE,
    0x83, 0xFF, 0xFE, 0x82, 0x82, 0xFE, 0xFE, 0xFE, 0x82, 0xFE, 0xFE, 0xFE,
    0x82, 0xFE, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0xE2, 0x80,
    0xE0, 0x80, 0xE0, 0x80, 0xE0, 0x80, 0x03, 0x00, 0x00, 0x60, 0x00, 0x60,
    0x00, 0x03, 0x00, 0x07, 0x00, 0x07, 0x00, 0x03, 0x60, 0x60, 0x00, 0x18,
    0x00, 0x3C, 0x00, 0x3C, 0x00, 0x18, 0x00, 0x80, 0x00, 0x80, 0x18, 0x18,
    0x3C, 0x3C, 0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0x1B,
    0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0xD8, 0xC3, 0xD8, 0xC3, 0xD8,
    0xC3, 0xD8, 0xC3, 0xD8, 0xC3, 0xD8, 0xC3, 0xD8, 0xC3, 0xD8, 0x00, 0x3C,
    0x00, 0x18, 0x00, 0x01, 0x00, 0x01, 0x18, 0x18, 0x3C, 0x3C, 0x3C, 0x3C,
    0x18, 0x18, 0x00, 0x06, 0x00, 0xC0, 0x00, 0xE0, 0x00, 0xE0, 0x00, 0xC0,
    0x06, 0x06, 0x06, 0x06, 0xC0, 0xC0, 0x07, 0x04, 0x05, 0x07, 0x07, 0x07,
    0x43, 0x03, 0x01, 0x03, 0x01, 0x01, 0x03, 0x03, 0x00, 0x00, 0xFD, 0xE1,
    0xFD, 0xF1, 0xCF, 0xF0, 0xFD, 0xCE, 0xFF, 0xAF, 0xBF, 0xC3, 0x7F, 0xE0,
    0x1F, 0x3F, 0xE0, 0xE0, 0x70, 0x98, 0xF8, 0x08, 0xF0, 0x18, 0xE0, 0xF0,
    0x80, 0xC5, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00,
    0x00, 0x50, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x15, 0xBE, 0xDC,
    0xFE, 0x9C, 0xBE, 0xDC, 0xFE, 0x9C, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00,
    0x00, 0x55, 0xDF, 0xD0, 0xD7, 0xDB, 0xDF, 0xD3, 0xDF, 0xD8, 0xDF, 0xDF,
    0xCF, 0xCF, 0x00, 0x00, 0x00, 0x55, 0xB3, 0x32, 0xF3, 0xF2, 0x33, 0x32,
    0x73, 0x72, 0xF3, 0xF3, 0xE3, 0xE3, 0x00, 0x00, 0x00, 0x55, 0x63, 0x62,
    0x63, 0x62, 0x63, 0x62, 0x63, 0x62, 0xE3, 0xE3, 0xE3, 0xE3, 0x00, 0x00,
    0x00, 0x55, 0x67, 0x64, 0x65, 0x66, 0x67, 0x64, 0x67, 0x66, 0xE7, 0xE7,
    0xE3, 0xE3, 0x00, 0x00, 0x00, 0x55, 0xED, 0xCD, 0xED, 0xCD, 0xED, 0xCD,
    0xFD, 0x1D, 0xFD, 0xFD, 0xF9, 0xF9, 0x00, 0x00, 0x00, 0x55, 0xB0, 0x30,
    0xB0, 0x30, 0xF0, 0xF0, 0xB0, 0x30, 0xF0, 0xF0, 0xF0, 0xF0, 0x00, 0x00,
    0x00, 0x55, 0x02, 0x02, 0x02, 0x42, 0x02, 0x02, 0x02, 0x42, 0x02, 0x02,
    0x02, 0x42, 0x03, 0x03, 0x00, 0x40, 0xFE, 0xFE, 0x00, 0x00, 0x00, 0x00,
    0x06, 0xC0, 0x06, 0xC0, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x00, 0xE0, 0x80,
    0xE0, 0x80, 0xE0, 0x80, 0xE2, 0x80, 0xE0, 0x80, 0xE0, 0x80, 0xE0, 0x80,
    0xE0, 0x00, 0x60, 0x60, 0x03, 0x03, 0x07, 0x07, 0x07, 0x07, 0x03, 0x03,
    0x60, 0x00, 0x60, 0x00, 0x03, 0x00, 0x3C, 0x3C, 0x18, 0x18, 0x80, 0x80,
    0x80, 0x80, 0x18, 0x00, 0x3C, 0x00, 0x3C, 0x00, 0x18, 0x00, 0xC3, 0x1B,
    0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0x1B, 0xC3, 0x1B,
    0xC3, 0x1B,
    // Pad to 640 bytes (40 tiles × 16 bytes) - last 2 bytes added
    0x00, 0x00};
static const size_t TEST_BANNER_LENGTH = 640; // Must be exactly 640 bytes

GbpPrinterOutput::GbpPrinterOutput(const Config &config)
    : m_config(config), m_initialized(false), m_serial(nullptr),
      m_printDensity(0x40) {}

GbpPrinterOutput::~GbpPrinterOutput() { end(); }

void GbpPrinterOutput::begin() {
  if (m_initialized)
    return;

  // Initialize P-MOSFET control pin (keep Arduino OFF initially)
  pinMode(m_config.pinArduinoEnable, OUTPUT);
  digitalWrite(m_config.pinArduinoEnable, HIGH); // MOSFET OFF: Gate HIGH

  // Initialize Serial1 for Arduino communication
  m_serial = &Serial1;
  m_serial->begin(115200, SERIAL_8N1, m_config.pinSerialRx,
                  m_config.pinSerialTx);

  delay(100); // Wait for Arduino to be ready

  // Flush any startup noise
  while (m_serial->available()) {
    m_serial->read();
  }

  m_initialized = true;
  Serial.println("Printer output initialized");
}

void GbpPrinterOutput::setProgressCallback(PrintProgressCallback callback) {
  m_progressCallback = callback;
}

void GbpPrinterOutput::setPrintDensity(uint8_t density) {
  // Clamp to valid range 0x00-0x7F
  m_printDensity = (density > 0x7F) ? 0x7F : density;
  Serial.printf("Print density set to: 0x%02X\n", m_printDensity);
}

void GbpPrinterOutput::end() {
  if (!m_initialized)
    return;

  if (m_serial) {
    m_serial->end();
  }

  m_initialized = false;
  Serial.println("GBP Printer Output stopped");
}

void GbpPrinterOutput::turnOnArduino() {
  digitalWrite(m_config.pinArduinoEnable,
               LOW); // P-MOSFET ON: Gate LOW → Arduino powered

  Serial.println("Arduino powered ON, waiting for boot...");

  // Wait for Arduino to fully boot and finish all serial output
  delay(2500);

  // Now flush any accumulated boot data
  while (m_serial->available()) {
    m_serial->read();
  }
  delay(100);

  // Final flush to ensure buffer is completely clear
  while (m_serial->available()) {
    m_serial->read();
  }
}

void GbpPrinterOutput::turnOffArduino() {
  digitalWrite(m_config.pinArduinoEnable,
               HIGH); // P-MOSFET OFF: Gate HIGH → Arduino unpowered
  delay(100);         // Allow time for power to discharge
  Serial.println("Arduino powered OFF");
}

uint8_t GbpPrinterOutput::transferByte(uint8_t byteToSend) {
  // Send byte to Arduino
  m_serial->write(byteToSend);
  m_serial->flush();

  // Wait for response byte
  uint32_t startTime = millis();
  while (!m_serial->available()) {
    if (millis() - startTime > 100) {
      return 0xFF;
    }
    yield();
  }

  uint8_t byteReceived = m_serial->read();
  return byteReceived;
}

void GbpPrinterOutput::sendPacket(const uint8_t *packet, size_t length) {
  for (size_t i = 0; i < length; i++) {
    transferByte(packet[i]);
  }
  // No delay after packet (like Arduino)
}

uint16_t GbpPrinterOutput::calculateChecksum(const uint8_t *data,
                                             size_t length) {
  uint16_t checksum = 0;

  // Add command header bytes to checksum
  checksum += 0x04;                   // Command
  checksum += 0x00;                   // Compression
  checksum += (length & 0xFF);        // Data length LSB
  checksum += ((length >> 8) & 0xFF); // Data length MSB

  // Add data bytes to checksum
  for (size_t i = 0; i < length; i++) {
    checksum += data[i];
  }

  return checksum & 0xFFFF;
}

void GbpPrinterOutput::sendInitCommand() {
  // INIT packet: 88 33 01 00 00 00 01 00 00 00
  uint8_t responses[10];

  // Final flush right before sending INIT to ensure clean buffer
  while (m_serial->available()) {
    m_serial->read();
  }
  delay(50); // Small delay to catch any late-arriving bytes
  while (m_serial->available()) {
    m_serial->read();
  }

  Serial.println("Sending INIT command (via Arduino)...");

  // Send packet byte by byte and collect responses
  responses[0] = transferByte(0x88); // Preamble 1
  responses[1] = transferByte(0x33); // Preamble 2
  responses[2] = transferByte(0x01); // INIT command
  responses[3] = transferByte(0x00); // Compression
  responses[4] = transferByte(0x00); // Data length LSB
  responses[5] = transferByte(0x00); // Data length MSB
  responses[6] = transferByte(0x01); // Checksum LSB
  responses[7] = transferByte(0x00); // Checksum MSB
  responses[8] = transferByte(0x00); // Dummy (response: Device ID)
  responses[9] = transferByte(0x00); // Dummy (response: STATUS)

  // Log all exchanges
  for (int i = 0; i < 10; i++) {
    uint8_t tx = (i == 0)   ? 0x88
                 : (i == 1) ? 0x33
                 : (i == 2) ? 0x01
                 : (i == 6) ? 0x01
                            : 0x00;
    Serial.printf("  TX[%d]=0x%02X  RX[%d]=0x%02X\n", i, tx, i, responses[i]);
  }

  Serial.println("INIT command sent");

  // Check if printer responded
  if (responses[8] == 0x81 && responses[9] == 0x00) {
    Serial.println("✓ Printer responded: Device ID=0x81, Status=0x00 (OK!)");
  } else if (responses[8] == 0xFF && responses[9] == 0xFF) {
    Serial.println("✗ ERROR: Printer NOT responding (all 0xFF)!");
    Serial.println("*** TROUBLESHOOTING: ***");
    Serial.println("*** - Printer is POWERED ON with fresh batteries ***");
    Serial.println(
        "*** - GPIO 21 → Printer SIN (Pin 2) - ESP32 sends TO printer ***");
    Serial.println("*** - GPIO 47 ← Printer SOUT (Pin 4) - ESP32 receives FROM "
                   "printer ***");
    Serial.println("*** - GPIO 48 → Printer CLK (Pin 5) ***");
    Serial.println(
        "*** - Level shifter HV side powered by 5V boost converter ***");
  } else {
    Serial.printf("? Unexpected response: Device ID=0x%02X, Status=0x%02X\n",
                  responses[8], responses[9]);
  }
}

void GbpPrinterOutput::sendDataPacket(const uint8_t *tileData,
                                      size_t dataLength) {
  // DATA packet structure:
  // [Preamble 2B][Command 1B][Compression 1B][Length 2B][Data NB][Checksum
  // 2B][Status 2B]

  uint8_t header[] = {
      0x88,
      0x33,                               // Preamble
      0x04,                               // DATA command
      0x00,                               // Compression (no compression)
      (uint8_t)(dataLength & 0xFF),       // Data length LSB
      (uint8_t)((dataLength >> 8) & 0xFF) // Data length MSB
  };

  // Calculate checksum
  uint16_t checksum = calculateChecksum(tileData, dataLength);

  uint8_t footer[] = {
      (uint8_t)(checksum & 0xFF),        // Checksum LSB
      (uint8_t)((checksum >> 8) & 0xFF), // Checksum MSB
      0x00, 0x00                         // Status/Dummy
  };

  // Send packet in parts
  sendPacket(header, sizeof(header));
  sendPacket(tileData, dataLength);
  sendPacket(footer, sizeof(footer));

  Serial.printf("DATA packet sent (checksum: 0x%04X)\n", checksum);
  yield(); // Let other tasks run
}
void GbpPrinterOutput::sendEmptyDataPacket() {
  // Empty DATA packet: 88 33 04 00 00 00 04 00 00 00
  uint8_t packet[] = {
      0x88, 0x33, // Preamble
      0x04,       // DATA command
      0x00,       // Compression
      0x00, 0x00, // Data length (0)
      0x04, 0x00, // Checksum
      0x00, 0x00  // Status/Dummy
  };

  Serial.println("Sending EMPTY DATA packet...");
  sendPacket(packet, sizeof(packet));
}

void GbpPrinterOutput::sendPrintCommand(bool includeMargin) {
  // PRINT packet with margin:    88 33 02 00 04 00 01 03 E4 7F 6D 01 00 00
  // PRINT packet without margin: 88 33 02 00 04 00 01 00 E4 7F 6A 01 00 00

  uint8_t printData[] = {
      0x01, // Sheet count
      (uint8_t)(includeMargin
                    ? 0x03
                    : 0x00), // Margins (0x03 = 3 feed lines, 0x00 = no feed)
      0xE4,                  // Palette (standard Game Boy palette)
      m_printDensity         // Print intensity (user-configurable, 0x00-0x7F)
  };

  uint16_t checksum =
      0x02 + 0x00 + 0x04 + 0x00; // Command + compression + length
  for (size_t i = 0; i < sizeof(printData); i++) {
    checksum += printData[i];
  }
  checksum &= 0xFFFF;

  uint8_t packet[] = {
      0x88,
      0x33, // Preamble
      0x02, // PRINT command
      0x00, // Compression
      0x04,
      0x00, // Data length (4)
      printData[0],
      printData[1],
      printData[2],
      printData[3],                      // Print data
      (uint8_t)(checksum & 0xFF),        // Checksum LSB
      (uint8_t)((checksum >> 8) & 0xFF), // Checksum MSB
      0x00,
      0x00 // Status/Dummy
  };

  Serial.printf("Sending PRINT command (margin: %s, density: 0x%02X, checksum: "
                "0x%04X)...\n",
                includeMargin ? "yes" : "no", m_printDensity, checksum);
  Serial.printf("PRINT packet: [%02X %02X %02X %02X %02X %02X] [%02X %02X %02X "
                "%02X] [%02X %02X] [%02X %02X]\n",
                packet[0], packet[1], packet[2], packet[3], packet[4],
                packet[5], packet[6], packet[7], packet[8], packet[9],
                packet[10], packet[11], packet[12], packet[13]);
  sendPacket(packet, sizeof(packet));
  Serial.println("PRINT command sent");
  Serial.println("Printer should start printing in a few seconds...");
  yield(); // Let other tasks run
}

uint8_t GbpPrinterOutput::sendInquiryCommand() {
  // INQUIRY packet: 88 33 0F 00 00 00 0F 00 00 00
  uint8_t responses[10];

  // Send packet byte by byte and collect responses
  responses[0] = transferByte(0x88); // Preamble 1
  responses[1] = transferByte(0x33); // Preamble 2
  responses[2] = transferByte(0x0F); // INQUIRY command
  responses[3] = transferByte(0x00); // Compression
  responses[4] = transferByte(0x00); // Data length LSB
  responses[5] = transferByte(0x00); // Data length MSB
  responses[6] = transferByte(0x0F); // Checksum LSB
  responses[7] = transferByte(0x00); // Checksum MSB
  responses[8] = transferByte(0x00); // Dummy (response: Device ID)
  responses[9] = transferByte(0x00); // Dummy (response: STATUS)

  // Status byte is at position 9
  uint8_t status = responses[9];
  yield(); // Let other tasks run
  return status;
}

bool GbpPrinterOutput::waitForPrinterReady(uint32_t timeoutMs,
                                           bool allowPrintingFlag) {
  // Status bits:
  // Bit 1 (0x02): BUSY - Printer is printing
  // Bit 3 (0x08): UNTRAN - Unprocessed data
  // Bit 2 (0x04): PRINTING - Set during/after printing

  uint32_t startTime = millis();
  int pollCount = 0;

  Serial.println("Polling printer status...");

  while (millis() - startTime < timeoutMs) {
    uint8_t status = sendInquiryCommand();
    pollCount++;

    // Check for errors
    if (status & 0x80) { // Bit 7: Low battery
      Serial.println("ERROR: Printer battery too low!");
      if (m_progressCallback) {
        m_progressCallback(0, 100, "ERROR: Printer battery too low!", true);
      }
      return false;
    }
    if (status & 0x40) { // Bit 6: Other error
      Serial.println("ERROR: Printer other error!");
      if (m_progressCallback) {
        m_progressCallback(0, 100, "ERROR: Printer malfunction!", true);
      }
      return false;
    }
    if (status & 0x20) { // Bit 5: Paper jam
      Serial.println("ERROR: Printer paper jam!");
      if (m_progressCallback) {
        m_progressCallback(0, 100, "ERROR: Printer paper jam!", true);
      }
      return false;
    }
    if (status & 0x10) { // Bit 4: Packet error
      Serial.println("ERROR: Printer packet error!");
      if (m_progressCallback) {
        m_progressCallback(0, 100, "ERROR: Printer packet error!", true);
      }
      return false;
    }

    bool busy = (status & 0x02) != 0;     // Bit 1: BUSY
    bool untran = (status & 0x08) != 0;   // Bit 3: UNTRAN
    bool printing = (status & 0x04) != 0; // Bit 2: Printing/processing

    Serial.printf("Poll #%d: Status=0x%02X (BUSY=%d, PRINTING=%d, UNTRAN=%d)\n",
                  pollCount, status, busy, printing, untran);

    // Check readiness based on allowPrintingFlag parameter
    bool isReady;
    if (allowPrintingFlag) {
      // For final prints with margin: PRINTING flag can stay set while paper
      // feeds
      isReady = !busy && !untran;
    } else {
      // For intermediate prints or DATA processing: must wait for all flags to
      // clear
      isReady = !busy && !untran && !printing;
    }

    if (isReady) {
      Serial.printf("Printer ready after %d polls!\n", pollCount);
      return true;
    }

    delay(100); // Poll every 100ms
    yield();
  }

  Serial.printf("Timeout waiting for printer (after %d polls)\n", pollCount);
  return false;
}

bool GbpPrinterOutput::printTestBanner() {
  turnOnArduino();

  if (!m_initialized) {
    Serial.println("Error: Printer output not initialized");
    return false;
  }

  Serial.println("==============================================");
  Serial.println(">>> PRINT TEST BANNER CALLED <<<");
  Serial.println("==============================================");

  Serial.println("=");
  Serial.println("=== Printing Test Banner to Real Game Boy Printer ===");
  Serial.printf("Test banner size: %d bytes\n", TEST_BANNER_LENGTH);
  Serial.println("=");

  // Calculate total packets
  const size_t CHUNK_SIZE = 640;
  int totalPackets = (TEST_BANNER_LENGTH + CHUNK_SIZE - 1) / CHUNK_SIZE;

  // Send progress: start
  if (m_progressCallback) {
    m_progressCallback(0, 100, "Starting print task", false);
  }

  // Step 1: Send INIT command
  sendInitCommand();
  Serial.println("Waiting for printer to process INIT...");
  if (!waitForPrinterReady()) {
    Serial.println("ERROR: Printer not ready after INIT!");
    if (m_progressCallback) {
      m_progressCallback(
          0, 100, "ERROR: Printer not responding. Check connections!", true);
    }
    return false;
  }

  // Step 2: Send DATA packets (640 bytes each)
  size_t offset = 0;
  int packetNum = 1;

  while (offset < TEST_BANNER_LENGTH) {
    size_t chunkLength = (offset + CHUNK_SIZE <= TEST_BANNER_LENGTH)
                             ? CHUNK_SIZE
                             : (TEST_BANNER_LENGTH - offset);

    Serial.printf("\n--- Packet %d: %d bytes ---\n", packetNum, chunkLength);
    sendDataPacket(&TEST_BANNER_DATA[offset], chunkLength);

    // Send progress: packet sent (0-90% of total progress)
    if (m_progressCallback) {
      int progressPercent = (packetNum * 90) / totalPackets;
      m_progressCallback(
          progressPercent, 100,
          String("Sent packet ") + packetNum + "/" + totalPackets, false);
    }

    Serial.println("Waiting for printer to process DATA...");
    if (!waitForPrinterReady()) {
      Serial.println("ERROR: Printer not ready after DATA!");
      return false;
    }

    yield();
    offset += chunkLength;
    packetNum++;
  }

  // Step 3: Send empty DATA packet
  Serial.println();
  sendEmptyDataPacket();
  Serial.println("Waiting for printer to process EMPTY DATA...");
  if (!waitForPrinterReady(10000, true)) { // Allow PRINTING flag
    Serial.println("ERROR: Printer not ready after EMPTY DATA!");
    return false;
  }

  // Step 4: Send PRINT command
  Serial.println();

  // Send progress: final print (90%)
  if (m_progressCallback) {
    m_progressCallback(90, 100, "Printing test image", false);
  }

  sendPrintCommand(true); // With margin

  // Give printer time to start processing
  delay(200);

  // Send progress: waiting for printer (90%)
  if (m_progressCallback) {
    m_progressCallback(90, 100, "Waiting for printer to complete...", false);
  }

  Serial.println("Waiting for printer to finish printing...");
  if (!waitForPrinterReady(30000,
                           true)) { // 30 second timeout, allow PRINTING flag
    Serial.println(
        "WARNING: Printer still busy after 30s, but may still be printing...");
  }
  Serial.println();
  Serial.println("=");
  Serial.println("=== All Commands Sent Successfully ===");
  Serial.println("Check printer LED and listen for motor sound.");
  Serial.println("Printing takes approximately 14-16 seconds.");
  Serial.println("=");

  // Send progress: complete (100%)
  if (m_progressCallback) {
    m_progressCallback(100, 100, "Printing completed!", true);
  }

  turnOffArduino();

  return true;
}

bool GbpPrinterOutput::printImageData(const uint8_t *imageData,
                                      size_t dataLength) {
  turnOnArduino();

  if (!m_initialized) {
    Serial.println("Error: Printer output not initialized");
    return false;
  }

  Serial.printf(
      "=== Printing Image Data (%d bytes) to Real Game Boy Printer ===\n",
      dataLength);

  // Send INIT command ONCE at the beginning
  sendInitCommand();
  Serial.println("Waiting for printer to process INIT...");
  if (!waitForPrinterReady()) {
    Serial.println("ERROR: Printer not ready after INIT!");
    turnOffArduino();
    return false;
  }

  // Multi-sheet printing support for images larger than 9 packets
  const size_t CHUNK_SIZE = 640;
  const size_t MAX_PACKETS = 9; // Printer buffer limit

  size_t offset = 0;
  int packetNum = 1;
  size_t totalPackets = (dataLength + CHUNK_SIZE - 1) / CHUNK_SIZE;

  Serial.printf("Total packets to send: %d\n", totalPackets);
  if (totalPackets > MAX_PACKETS) {
    Serial.printf("Image requires multiple sheets (%d sheets)\n",
                  (totalPackets + MAX_PACKETS - 1) / MAX_PACKETS);
  }

  // Send progress: start
  if (m_progressCallback) {
    m_progressCallback(0, 100, "Starting print task", false);
  }

  // Send all DATA packets, printing every 9 packets
  bool needsFinalPrint = true; // Track if we need a final print with margin

  while (offset < dataLength) {
    size_t packetLength = (offset + CHUNK_SIZE <= dataLength)
                              ? CHUNK_SIZE
                              : (dataLength - offset);

    // If this is a partial packet (less than 640 bytes), pad it with white
    // tiles
    uint8_t packetBuffer[640];
    if (packetLength < CHUNK_SIZE) {
      // Copy actual data
      memcpy(packetBuffer, &imageData[offset], packetLength);
      // Pad remaining with white tiles (0x00 = white in 2bpp)
      memset(packetBuffer + packetLength, 0x00, CHUNK_SIZE - packetLength);
      Serial.printf(
          "--- Packet %d/%d: %d bytes (padded to %d with white) ---\n",
          packetNum, totalPackets, packetLength, CHUNK_SIZE);
      sendDataPacket(packetBuffer, CHUNK_SIZE); // Send full 640 bytes
    } else {
      Serial.printf("--- Packet %d/%d: %d bytes ---\n", packetNum, totalPackets,
                    packetLength);
      sendDataPacket(&imageData[offset], packetLength);
    }

    // Send progress: packet sent (0-90% of total progress)
    if (m_progressCallback) {
      int progressPercent = (packetNum * 90) / totalPackets;
      m_progressCallback(
          progressPercent, 100,
          String("Sent packet ") + packetNum + "/" + totalPackets, false);
    }

    Serial.println("Waiting for printer to process DATA...");
    if (!waitForPrinterReady()) {
      Serial.println("ERROR: Printer not ready after DATA!");
      turnOffArduino();
      return false;
    }

    // Check if we need to print intermediate or final sheet
    bool isBufferFull = (packetNum % MAX_PACKETS == 0);
    bool isLastPacket = (packetNum == totalPackets);

    if (isBufferFull) {
      if (isLastPacket) {
        // Last packet AND buffer full - print final sheet
        Serial.printf("\n=== Buffer full (%d packets) on last packet, printing "
                      "final sheet ===\n",
                      MAX_PACKETS);

        // Send progress: final print
        if (m_progressCallback) {
          m_progressCallback(90, 100, "Printing final sheet", false);
        }

        sendEmptyDataPacket();
        Serial.println("Sending PRINT command (with margin for paper feed)...");
        sendPrintCommand(true); // With margin for paper feed

        delay(200); // Give printer time to start

        if (m_progressCallback) {
          m_progressCallback(90, 100, "Waiting for printer to complete...",
                             false);
        }

        Serial.println("Waiting for printer to finish...");
        if (!waitForPrinterReady(60000, true)) {
          Serial.println("WARNING: Printer still busy after 60s");
        }

        needsFinalPrint = false; // Already did final print
        Serial.println("=== Final print completed ===\n");
      } else {
        // Buffer full but not last packet - print without margin
        Serial.printf(
            "\n=== Buffer full (%d packets), printing intermediate sheet ===\n",
            MAX_PACKETS);

        // Send progress: intermediate print
        if (m_progressCallback) {
          int sheetNum = packetNum / MAX_PACKETS;
          int progressPercent = (packetNum * 90) / totalPackets;
          m_progressCallback(progressPercent, 100,
                             String("Printing sheet ") + sheetNum, false);
        }

        // Send EMPTY + PRINT without margin
        sendEmptyDataPacket();
        Serial.println(
            "Sending PRINT command (no margin for continuous printing)...");
        sendPrintCommand(false); // No margin

        // MUST wait for printer to finish this intermediate print before
        // sending more data
        Serial.println("Waiting for intermediate print to complete...");

        // Wait for printer to actually start printing (BUSY becomes 1)
        delay(200); // Give printer time to start

        // Now wait for printer to finish (BUSY becomes 0)
        if (!waitForPrinterReady(30000, true)) {
          Serial.println("ERROR: Printer not ready after intermediate print!");
          turnOffArduino();
          return false;
        }
        Serial.println("=== Intermediate print completed, continuing with next "
                       "packets ===\n");
      }
    }

    yield(); // Allow other tasks to run
    offset += packetLength;
    packetNum++;
  }

  // Final print (only if not already done)
  if (needsFinalPrint) {
    Serial.println("\n=== All DATA packets sent, final print ===");

    // Send progress: final print (90%)
    if (m_progressCallback) {
      m_progressCallback(90, 100, "Printing final sheet", false);
    }

    sendEmptyDataPacket();

    Serial.println("Sending PRINT command (with margin for paper feed)...");
    sendPrintCommand(true); // With margin for paper feed

    // Give printer time to start processing before polling (like intermediate
    // prints)
    delay(200);

    // Send progress: waiting for printer hardware (90%)
    if (m_progressCallback) {
      m_progressCallback(90, 100, "Waiting for printer to complete...", false);
    }

    Serial.println("Waiting for printer to finish...");
    // Use allowPrintingFlag=true for final print - PRINTING flag can stay set
    // while paper feeds
    if (!waitForPrinterReady(60000, true)) {
      Serial.println("WARNING: Printer still busy after 60s");
    }
  }

  Serial.println();
  Serial.println("=== Image Data Sent Successfully ===");
  Serial.println("Check printer for output.");

  // Send progress: physically complete (100%)
  if (m_progressCallback) {
    m_progressCallback(100, 100, "Printing completed!", true);
  }

  turnOffArduino();

  return true;
}

void GbpPrinterOutput::delay_us(uint32_t microseconds) {
  delayMicroseconds(microseconds);
}
