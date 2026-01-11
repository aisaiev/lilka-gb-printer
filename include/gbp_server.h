#include <Arduino.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <WiFi.h>

class GbpServer {
public:
  GbpServer();
  void start();
  void sendEvent(const String &message, const char *event);

private:
  AsyncWebServer *server;
  AsyncEventSource *events;
  bool active = false;

  void handleRoot(AsyncWebServerRequest *request);
  void handleJS(AsyncWebServerRequest *request);
  void handleCSS(AsyncWebServerRequest *request);
  void handleIcon(AsyncWebServerRequest *request);
  void handleNotFound(AsyncWebServerRequest *request);
};
