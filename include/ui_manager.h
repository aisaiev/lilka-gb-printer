#ifndef UI_MANAGER_H
#define UI_MANAGER_H

#include "image_buffer.h"
#include "printer_protocol.h"
#include <Arduino.h>
#include <lilka.h>

// Base class for UI managers
class UIManager {
public:
  virtual ~UIManager() {}
  virtual void show() = 0;
  virtual void update() = 0;
  virtual bool shouldExit() const = 0;
};

// Direct mode UI - shows images directly on device
class DirectModeUI : public UIManager {
public:
  DirectModeUI(ImageBuffer &imageBuffer);
  ~DirectModeUI();

  void show() override;
  void update() override;
  bool shouldExit() const override { return m_shouldExit; }

  // Progress callbacks
  void onProgress(int progress);
  void onImageComplete();

private:
  ImageBuffer &m_imageBuffer;
  lilka::ProgressDialog *m_progressDialog;
  lilka::Canvas *m_progressCanvas;
  bool m_shouldExit;

  void showWaitingScreen();
  void handleSaveButton();
};

// Web mode UI - displays connection info and status
class WebModeUI : public UIManager {
public:
  WebModeUI(const IPAddress &ip);

  void show() override;
  void update() override;
  bool shouldExit() const override { return m_shouldExit; }

  // Progress callbacks
  void onProgress(int progress);

private:
  IPAddress m_ip;
  bool m_shouldExit;
};

#endif // UI_MANAGER_H
