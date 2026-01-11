
#include "gbp_server.h"
#include "gbp_web_assets.h"

GbpServer::GbpServer() {}

void GbpServer::start() {
  if (!active) {
    server = new AsyncWebServer(80);
    events = new AsyncEventSource("/events");
    server->on("/", HTTP_GET, [this](AsyncWebServerRequest *request) {
      this->handleRoot(request);
    });
    server->on("/index.js", HTTP_GET, [this](AsyncWebServerRequest *request) {
      this->handleJS(request);
    });
    server->on("/index.css", HTTP_GET, [this](AsyncWebServerRequest *request) {
      this->handleCSS(request);
    });
    server->on("/icon.svg", HTTP_GET, [this](AsyncWebServerRequest *request) {
      this->handleIcon(request);
    });
    server->onNotFound([this](AsyncWebServerRequest *request) {
      this->handleNotFound(request);
    });
    server->addHandler(events);
    server->begin();
    active = true;
  }
}

void GbpServer::handleRoot(AsyncWebServerRequest *request) {
  request->send(200, "text/html", GBP_HTML);
}

void GbpServer::handleJS(AsyncWebServerRequest *request) {
  request->send(200, "application/javascript", GBP_JS);
}

void GbpServer::handleCSS(AsyncWebServerRequest *request) {
  request->send(200, "text/css", GBP_CSS);
}

void GbpServer::handleIcon(AsyncWebServerRequest *request) {
  request->send(200, "image/svg+xml", GBP_ICON);
}

void GbpServer::handleNotFound(AsyncWebServerRequest *request) {
  request->redirect("/");
}

void GbpServer::sendEvent(const String &message, const char *event) {
  events->send(message.c_str(), event, millis());
}
