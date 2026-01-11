#ifndef PRINTER_PROTOCOL_H
#define PRINTER_PROTOCOL_H

#include "gameboy_printer_protocol.h"
#include "gbp_pkt.h"
#include "gbp_serial_io.h"
#include "image_buffer.h"
#include <Arduino.h>

// Callback function types
typedef void (*ProgressCallback)(int progress);
typedef void (*ImageCompleteCallback)();

class PrinterProtocol {
public:
  struct Config {
    uint8_t pinSO; // Serial OUTPUT from Game Boy
    uint8_t pinSI; // Serial INPUT to Game Boy
    uint8_t pinSC; // Serial Clock
    size_t bufferSize;

    Config() : pinSO(47), pinSI(21), pinSC(48), bufferSize(650) {}
  };

  PrinterProtocol(ImageBuffer &imageBuffer, const Config &config = Config());
  ~PrinterProtocol();

  // Lifecycle
  void begin();
  void end();
  void process();

  // State
  bool isReceivingImage() const { return m_isReceiving; }
  void reset();

  // Callbacks
  void setProgressCallback(ProgressCallback callback) {
    m_progressCallback = callback;
  }
  void setImageCompleteCallback(ImageCompleteCallback callback) {
    m_completeCallback = callback;
  }

  // ISR handler (must be public for ISR to call)
  void handleSerialClock();

private:
  ImageBuffer &m_imageBuffer;
  Config m_config;

  // Protocol state
  uint8_t *m_serialBuffer;
  gbp_pkt_t m_pktState;
  uint8_t m_pktBuff[GBP_PKT_PAYLOAD_BUFF_SIZE_IN_BYTE];
  uint8_t m_pktBuffSize;
  gbp_pkt_tileAcc_t m_tileBuff;

  // State flags
  bool m_isReceiving;
  bool m_initialized;
  uint32_t m_lastMillis;

  // Callbacks
  ProgressCallback m_progressCallback;
  ImageCompleteCallback m_completeCallback;

  // Internal methods
  void processPackets();
  void handleCommand(uint8_t command);
  void handleTileData();
  void handleTimeout();
  void notifyProgress();
};

#endif // PRINTER_PROTOCOL_H
