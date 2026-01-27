#include "application.h"
#include "wifi_config.h"
#include <lilka.h>

// Static instance for callbacks
Application *Application::s_instance = nullptr;

Application::Application()
    : m_protocol(m_imageBuffer), m_currentUI(nullptr),
      m_currentMode(MODE_MENU) {
  s_instance = this;
}

Application::~Application() {
  cleanup();
  s_instance = nullptr;
}

void Application::begin() {
  lilka::begin();

  Serial.println("=================================");
  Serial.println("Lilka Game Boy Printer");
  Serial.println("=================================");

  lilka::display.fillScreen(lilka::colors::Black);
}

void Application::run() {
  while (true) {
    switch (m_currentMode) {
    case MODE_MENU:
      showMainMenu();
      break;

    case MODE_DIRECT:
      runDirectMode();
      m_currentMode = MODE_MENU;
      break;

    case MODE_WEB:
      runWebMode();
      m_currentMode = MODE_MENU;
      break;
    }
  }
}

void Application::showMainMenu() {
  lilka::Menu gbMenu("Game Boy Printer");
  gbMenu.addItem("Direct Mode", NULL, lilka::colors::Arylide_yellow);
  gbMenu.addItem("Web Mode", NULL, lilka::colors::Arylide_yellow);

  while (!gbMenu.isFinished()) {
    gbMenu.update();
    lilka::Canvas canvas;
    gbMenu.draw(&canvas);
    lilka::display.drawCanvas(&canvas);
  }

  int idx = gbMenu.getCursor();
  lilka::MenuItem item;
  gbMenu.getItem(idx, &item);
  Serial.println(String("Selected: ") + item.title);

  if (idx == 0) {
    m_currentMode = MODE_DIRECT;
  } else if (idx == 1) {
    m_currentMode = MODE_WEB;
  }
}

void Application::runDirectMode() {
  Serial.println("Entering Direct Mode");

  // Create UI
  DirectModeUI ui(m_imageBuffer);
  m_currentUI = &ui;

  // Setup protocol callbacks
  m_protocol.setProgressCallback(onProgressDirect);
  m_protocol.setImageCompleteCallback(onImageCompleteDirect);

  // Initialize protocol
  m_protocol.begin();

  // Show UI
  ui.show();

  // Main loop
  while (!ui.shouldExit()) {
    m_protocol.process();
    ui.update();
  }

  // Cleanup
  m_protocol.end();
  m_currentUI = nullptr;

  Serial.println("Exiting Direct Mode");
}

void Application::runWebMode() {
  Serial.println("Entering Web Mode");

  // Setup WiFi
  if (!setupWiFiConnection()) {
    Serial.println("WiFi setup failed, returning to menu");
    return;
  }

  // Initialize printer output
  m_printerOutput.begin();

  // Start web server with printer callbacks
  m_server.start();
  m_server.setPrintTestBannerCallback(
      [this]() -> bool { return m_printerOutput.printTestBanner(); });
  m_server.setPrintImageDataCallback(
      [this](const uint8_t *data, size_t len) -> bool {
        return m_printerOutput.printImageData(data, len);
      });
  m_server.setPrintDensityCallback(
      [this](uint8_t density) { m_printerOutput.setPrintDensity(density); });

  // Set progress callback to send SSE events
  m_printerOutput.setProgressCallback(
      [this](int current, int total, const String &message, bool completed) {
        String jsonMsg =
            "{\"current\":" + String(current) + ",\"total\":" + String(total) +
            ",\"message\":\"" + message +
            "\",\"completed\":" + (completed ? "true" : "false") + "}";
        m_server.sendEvent(jsonMsg, "print-progress");
      });

  // Create UI
  WebModeUI ui(WiFi.localIP());
  m_currentUI = &ui;

  // Setup protocol callbacks
  m_protocol.setProgressCallback(onProgressWeb);
  m_protocol.setImageCompleteCallback(onImageCompleteWeb);

  // Initialize protocol
  m_protocol.begin();

  // Show UI
  ui.show();

  // Main loop
  while (!ui.shouldExit()) {
    m_protocol.process();
    ui.update();
  }

  // Cleanup
  m_protocol.end();
  disconnectWiFi();
  m_currentUI = nullptr;

  Serial.println("Exiting Web Mode");
}

bool Application::setupWiFiConnection() {
  String ssid, password;

  if (!loadWiFiCredentials(ssid, password)) {
    Serial.println("No WiFi credentials found");
    return false;
  }

  Serial.printf("Found WiFi credentials for: %s\n", ssid.c_str());

  if (!connectToWiFi(ssid, password)) {
    Serial.println("Failed to connect to WiFi");
    return false;
  }

  return true;
}

void Application::cleanup() {
  if (m_currentUI) {
    delete m_currentUI;
    m_currentUI = nullptr;
  }
}

// Static callback implementations
void Application::onProgressDirect(int progress) {
  if (s_instance && s_instance->m_currentUI) {
    DirectModeUI *ui = static_cast<DirectModeUI *>(s_instance->m_currentUI);
    ui->onProgress(progress);
  }
}

void Application::onProgressWeb(int progress) {
  if (s_instance) {
    s_instance->m_server.sendEvent(String(progress), "progress");
  }

  if (s_instance && s_instance->m_currentUI) {
    WebModeUI *ui = static_cast<WebModeUI *>(s_instance->m_currentUI);
    ui->onProgress(progress);
  }
}

void Application::onImageCompleteDirect() {
  if (s_instance && s_instance->m_currentUI) {
    DirectModeUI *ui = static_cast<DirectModeUI *>(s_instance->m_currentUI);
    ui->onImageComplete();
  }
}

void Application::onImageCompleteWeb() {
  if (s_instance) {
    s_instance->m_server.sendEvent(s_instance->m_imageBuffer.toPGMBase64(),
                                   "image");
  }
}
