#include "printer_protocol.h"

// Global pointer for ISR access
static PrinterProtocol *g_printerProtocol = nullptr;

// ISR wrapper
void IRAM_ATTR serialClock_ISR() {
  if (g_printerProtocol) {
    g_printerProtocol->handleSerialClock();
  }
}

PrinterProtocol::PrinterProtocol(ImageBuffer &imageBuffer, const Config &config)
    : m_imageBuffer(imageBuffer), m_config(config), m_serialBuffer(nullptr),
      m_pktState{GBP_REC_NONE, 0}, m_pktBuffSize(0), m_tileBuff{0},
      m_isReceiving(false), m_initialized(false), m_lastMillis(0),
      m_progressCallback(nullptr), m_completeCallback(nullptr) {

  // Allocate serial buffer
  m_serialBuffer = new uint8_t[m_config.bufferSize];
  memset(m_serialBuffer, 0, m_config.bufferSize);
  memset(m_pktBuff, 0, sizeof(m_pktBuff));
}

PrinterProtocol::~PrinterProtocol() {
  end();
  delete[] m_serialBuffer;
}

void PrinterProtocol::begin() {
  if (m_initialized)
    return;

  pinMode(m_config.pinSC, INPUT);
  pinMode(m_config.pinSO, INPUT);
  pinMode(m_config.pinSI, OUTPUT);
  digitalWrite(m_config.pinSI, LOW);

  // Initialize serial I/O
  gpb_serial_io_init(m_config.bufferSize, m_serialBuffer);

  // Set global pointer for ISR
  g_printerProtocol = this;

  // Attach interrupt
  attachInterrupt(digitalPinToInterrupt(m_config.pinSC), serialClock_ISR,
                  RISING);

  // Initialize packet parser
  gbp_pkt_init(&m_pktState);

  m_initialized = true;
  m_lastMillis = millis();

  Serial.println("Printer protocol initialized");
}

void PrinterProtocol::end() {
  if (!m_initialized)
    return;

  detachInterrupt(digitalPinToInterrupt(m_config.pinSC));
  g_printerProtocol = nullptr;

  // Reset parser state
  gbp_pkt_reset(&m_pktState);
  m_tileBuff.count = 0;

  m_initialized = false;
  Serial.println("Printer protocol stopped");
}

void PrinterProtocol::reset() {
  gbp_pkt_reset(&m_pktState);
  m_tileBuff.count = 0;
  m_isReceiving = false;
}

void PrinterProtocol::handleSerialClock() {
  const bool txBit = gpb_serial_io_OnRising_ISR(digitalRead(m_config.pinSO));
  digitalWrite(m_config.pinSI, txBit ? HIGH : LOW);
}

void PrinterProtocol::process() {
  if (!m_initialized)
    return;

  processPackets();
  handleTimeout();
}

void PrinterProtocol::processPackets() {
  for (int i = 0; i < gbp_serial_io_dataBuff_getByteCount(); i++) {
    if (gbp_pkt_processByte(&m_pktState,
                            (const uint8_t)gbp_serial_io_dataBuff_getByte(),
                            m_pktBuff, &m_pktBuffSize, sizeof(m_pktBuff))) {

      if (m_pktState.received == GBP_REC_GOT_PACKET) {
        handleCommand(m_pktState.command);
      } else {
        handleTileData();
      }
    }
  }
}

void PrinterProtocol::handleCommand(uint8_t command) {
  const char *cmdStr = "?";
  switch (command) {
  case GBP_COMMAND_INIT:
    cmdStr = "INIT";
    m_imageBuffer.reset();
    m_isReceiving = true;
    Serial.println("Command: INIT - Image buffer reset");
    if (m_progressCallback) {
      m_progressCallback(0);
    }
    break;

  case GBP_COMMAND_PRINT:
    cmdStr = "PRNT";
    // Store print settings
    m_imageBuffer.setPalette(gbp_pkt_printInstruction_palette_value(m_pktBuff));
    m_imageBuffer.setReady(true);
    m_isReceiving = false;

    Serial.print("Command: PRINT - Image complete! Size: ");
    Serial.print(ImageBuffer::WIDTH);
    Serial.print("x");
    Serial.println(m_imageBuffer.getHeight());

    if (m_completeCallback) {
      m_completeCallback();
    }
    break;

  case GBP_COMMAND_DATA:
    cmdStr = "DATA";
    break;

  case GBP_COMMAND_BREAK:
    cmdStr = "BREK";
    break;

  case GBP_COMMAND_INQUIRY:
    cmdStr = "INQY";
    break;
  }

  Serial.print("Command: ");
  Serial.println(cmdStr);
}

void PrinterProtocol::handleTileData() {
  // Process tile data with decompressor
  while (gbp_pkt_decompressor(&m_pktState, m_pktBuff, m_pktBuffSize,
                              &m_tileBuff)) {
    if (gbp_pkt_tileAccu_tileReadyCheck(&m_tileBuff)) {
      // Got a complete tile (8x8 pixels)
      // Game Boy printer arranges tiles in rows of 20 tiles (160 pixels wide)
      uint16_t tileCount = m_imageBuffer.getTileCount();
      int tileX = (tileCount % 20) * 8;
      int tileY = (tileCount / 20) * 8;

      // Decode tile into image buffer
      if (tileY + 8 <= ImageBuffer::MAX_HEIGHT) {
        m_imageBuffer.decodeTile(m_tileBuff.tile, tileX, tileY);
      }

      m_imageBuffer.incrementTileCount();

      // Update progress every 5 tiles
      if (m_isReceiving && m_imageBuffer.getTileCount() % 5 == 0) {
        notifyProgress();
      }

      // Print progress
      if (m_imageBuffer.getTileCount() % 20 == 0) {
        Serial.print("Tiles received: ");
        Serial.println(m_imageBuffer.getTileCount());
      }
    }
  }
}

void PrinterProtocol::notifyProgress() {
  if (!m_progressCallback)
    return;

  int progress = (m_imageBuffer.getTileCount() * 100) / 360;
  if (progress > 100)
    progress = 100;

  m_progressCallback(progress);
}

void PrinterProtocol::handleTimeout() {
  uint32_t curr_millis = millis();
  if (curr_millis > m_lastMillis) {
    uint32_t elapsed_ms = curr_millis - m_lastMillis;
    if (gbp_serial_io_timeout_handler(elapsed_ms)) {
      if (m_imageBuffer.getTileCount() > 0) {
        Serial.println("Transmission complete");
        Serial.print("Total tiles: ");
        Serial.println(m_imageBuffer.getTileCount());
      }

      // Reset packet parser
      reset();
    }
  }
  m_lastMillis = curr_millis;
}
