#include <Arduino.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>

// Configuration constants
static const size_t MAX_IMAGE_BUFFER_SIZE =
    64000; // ~100 packets of 640 bytes each

typedef std::function<bool()> PrintTestBannerCallback;
typedef std::function<bool(const uint8_t *, size_t)> PrintImageDataCallback;
typedef std::function<void(uint8_t)> SetPrintDensityCallback;

class GbpServer {
public:
  GbpServer();
  void start();
  void sendEvent(const String &message, const char *event);
  void setPrintTestBannerCallback(PrintTestBannerCallback callback);
  void setPrintImageDataCallback(PrintImageDataCallback callback);
  void setPrintDensityCallback(SetPrintDensityCallback callback);

private:
  AsyncWebServer *server;
  AsyncEventSource *events;
  PrintTestBannerCallback m_printTestBannerCallback;
  PrintImageDataCallback m_printImageDataCallback;
  SetPrintDensityCallback m_setPrintDensityCallback;
  bool active = false;

  void handleRoot(AsyncWebServerRequest *request);
  void handleJS(AsyncWebServerRequest *request);
  void handleCSS(AsyncWebServerRequest *request);
  void handleIcon(AsyncWebServerRequest *request);
  void handlePrintTestBanner(AsyncWebServerRequest *request);
  void handlePrintImage(AsyncWebServerRequest *request, const String &filename,
                        size_t index, uint8_t *data, size_t len, bool final);
  void handleNotFound(AsyncWebServerRequest *request);
};
