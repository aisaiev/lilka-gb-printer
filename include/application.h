#ifndef APPLICATION_H
#define APPLICATION_H

#include "gbp_printer_output.h"
#include "gbp_server.h"
#include "image_buffer.h"
#include "printer_protocol.h"
#include "ui_manager.h"
#include <Arduino.h>
#include <WiFi.h>

class Application {
public:
  enum Mode { MODE_MENU, MODE_DIRECT, MODE_WEB };

  Application();
  ~Application();

  void begin();
  void run();

private:
  // Core components
  ImageBuffer m_imageBuffer;
  PrinterProtocol m_protocol;
  GbpServer m_server;
  GbpPrinterOutput m_printerOutput;

  // UI
  UIManager *m_currentUI;
  Mode m_currentMode;

  // Methods
  void showMainMenu();
  void runDirectMode();
  void runWebMode();
  bool setupWiFiConnection();
  void cleanup();

  // Static callbacks for protocol
  static Application *s_instance;
  static void onProgressDirect(int progress);
  static void onProgressWeb(int progress);
  static void onImageCompleteDirect();
  static void onImageCompleteWeb();
};

#endif // APPLICATION_H
