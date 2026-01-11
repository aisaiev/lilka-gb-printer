#include "ui_manager.h"

// DirectModeUI Implementation
DirectModeUI::DirectModeUI(ImageBuffer &imageBuffer)
    : m_imageBuffer(imageBuffer), m_progressDialog(nullptr),
      m_progressCanvas(nullptr), m_shouldExit(false) {}

DirectModeUI::~DirectModeUI() {
  if (m_progressDialog) {
    delete m_progressDialog;
    delete m_progressCanvas;
  }
}

void DirectModeUI::show() { showWaitingScreen(); }

void DirectModeUI::showWaitingScreen() {
  lilka::display.fillScreen(lilka::colors::Black);
  lilka::display.setFont(FONT_8x13);
  lilka::display.setTextSize(2);
  lilka::display.setTextColor(lilka::colors::Arylide_yellow);

  int16_t x1, y1;
  uint16_t w, h;

  const char *line1 = "Start printing";
  const char *line2 = "on Game Boy";

  lilka::display.getTextBounds(line1, 0, 0, &x1, &y1, &w, &h);
  lilka::display.setCursor((lilka::display.width() - w) / 2,
                           (lilka::display.height() / 2) - 10);
  lilka::display.print(line1);

  lilka::display.getTextBounds(line2, 0, 0, &x1, &y1, &w, &h);
  lilka::display.setCursor((lilka::display.width() - w) / 2,
                           (lilka::display.height() / 2) + 20);
  lilka::display.print(line2);

  lilka::display.setFont(u8g2_font_open_iconic_app_4x_t);
  lilka::display.setTextSize(1);
  lilka::display.setTextColor(lilka::colors::Blue_green);
  lilka::display.setCursor(lilka::display.width() / 2 - 20,
                           (lilka::display.height() / 2) + 70);
  lilka::display.write(0x40);

  lilka::display.setFont(FONT_10x20);
}

void DirectModeUI::update() {
  lilka::State state = lilka::controller.getState();

  if (state.start.justPressed && m_imageBuffer.isReady()) {
    handleSaveButton();
  }

  if (state.b.justPressed) {
    m_shouldExit = true;
  }
}

void DirectModeUI::onProgress(int progress) {
  if (progress == 0) {
    // Start of new image - create progress dialog
    lilka::display.fillScreen(lilka::display.color565(0, 0, 0));
    m_progressCanvas =
        new lilka::Canvas(lilka::display.width(), lilka::display.height());
    m_progressCanvas->fillScreen(lilka::colors::Black);
    m_progressDialog =
        new lilka::ProgressDialog("Receiving image", "Loading...");
    m_progressDialog->setProgress(0);
    m_progressDialog->draw(m_progressCanvas);
    lilka::display.drawCanvas(m_progressCanvas);
  } else if (m_progressDialog) {
    m_progressDialog->setProgress(progress);
    m_progressDialog->draw(m_progressCanvas);
    lilka::display.drawCanvas(m_progressCanvas);
  }
}

void DirectModeUI::onImageComplete() {
  if (m_progressDialog) {
    m_progressDialog->setProgress(100);
    m_progressDialog->setMessage("Complete!");
    m_progressDialog->draw(m_progressCanvas);
    lilka::display.drawCanvas(m_progressCanvas);
    delay(500);

    delete m_progressDialog;
    delete m_progressCanvas;
    m_progressDialog = nullptr;
    m_progressCanvas = nullptr;
  }

  m_imageBuffer.display();
}

void DirectModeUI::handleSaveButton() {
  if (!lilka::fileutils.isSDAvailable()) {
    lilka::Alert alert("SD Card Error",
                       "SD card is not available. Cannot save image!");
    alert.draw(&lilka::display);
    while (!alert.isFinished()) {
      alert.update();
    }
  } else if (m_imageBuffer.saveToSD()) {
    char message[80];
    // Show /sd/gb-printer path to user
    char userPath[64];
    snprintf(userPath, sizeof(userPath), "/sd%s",
             m_imageBuffer.getLastSavedFilename());
    snprintf(message, sizeof(message), "Saved as:\n%s", userPath);
    lilka::Alert alert("Image saved", message);
    alert.draw(&lilka::display);
    while (!alert.isFinished()) {
      alert.update();
    }
  } else {
    lilka::Alert alert("Error", "Failed to save image to SD card!");
    alert.draw(&lilka::display);
    while (!alert.isFinished()) {
      alert.update();
    }
  }

  m_imageBuffer.display();
}

// WebModeUI Implementation
WebModeUI::WebModeUI(const IPAddress &ip) : m_ip(ip), m_shouldExit(false) {}

void WebModeUI::show() {
  lilka::Canvas canvas;
  canvas.fillScreen(0);

  int16_t x1, y1;
  uint16_t w, h;

  // Title
  canvas.setTextSize(2);
  canvas.setTextColor(canvas.color565(255, 150, 50));
  canvas.getTextBounds("Web Mode", 0, 0, &x1, &y1, &w, &h);
  canvas.setCursor((canvas.width() - w) / 2, 40);
  canvas.print("Web Mode");

  // Instructions
  canvas.setTextSize(1);
  canvas.setTextColor(canvas.color565(200, 200, 200));
  canvas.getTextBounds("Open browser on", 0, 0, &x1, &y1, &w, &h);
  canvas.setCursor((canvas.width() - w) / 2, 90);
  canvas.print("Open browser on");

  canvas.getTextBounds("same WiFi network:", 0, 0, &x1, &y1, &w, &h);
  canvas.setCursor((canvas.width() - w) / 2, 110);
  canvas.print("same WiFi network:");

  String ipText = "http://" + m_ip.toString();
  canvas.setTextColor(canvas.color565(255, 255, 100));
  canvas.getTextBounds(ipText.c_str(), 0, 0, &x1, &y1, &w, &h);
  canvas.setCursor((canvas.width() - w) / 2, 150);
  canvas.print(ipText);

  canvas.setTextSize(1);
  canvas.setTextColor(canvas.color565(150, 150, 150));
  canvas.getTextBounds("Press B to cancel", 0, 0, &x1, &y1, &w, &h);
  canvas.setCursor((canvas.width() - w) / 2, 200);
  canvas.print("Press B to cancel");

  lilka::display.drawCanvas(&canvas);
}

void WebModeUI::update() {
  lilka::State state = lilka::controller.getState();
  if (state.b.justPressed) {
    m_shouldExit = true;
  }
}

void WebModeUI::onProgress(int progress) {
  // Progress is handled via web server events in web mode
  // This is just a placeholder if we want to show status on device too
}
