
#include "gbp_server.h"
#include "gbp_web_assets.h"

GbpServer::GbpServer()
    : m_printTestBannerCallback(nullptr), m_printImageDataCallback(nullptr),
      m_setPrintDensityCallback(nullptr) {}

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
    server->on("/print-test", HTTP_POST,
               [this](AsyncWebServerRequest *request) {
                 this->handlePrintTestBanner(request);
               });

    // Handle custom image printing with upload handler (for
    // multipart/form-data)
    server->on(
        "/print-image", HTTP_POST,
        [this](AsyncWebServerRequest *request) {
          // Request complete handler - will be called by handlePrintImage when
          // final=true
        },
        [this](AsyncWebServerRequest *request, const String &filename,
               size_t index, uint8_t *data, size_t len, bool final) {
          this->handlePrintImage(request, filename, index, data, len, final);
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

void GbpServer::setPrintTestBannerCallback(PrintTestBannerCallback callback) {
  m_printTestBannerCallback = callback;
}

void GbpServer::setPrintImageDataCallback(PrintImageDataCallback callback) {
  m_printImageDataCallback = callback;
}

void GbpServer::setPrintDensityCallback(SetPrintDensityCallback callback) {
  m_setPrintDensityCallback = callback;
}

void GbpServer::handlePrintTestBanner(AsyncWebServerRequest *request) {
  Serial.println("Received request to print test banner");

  if (!m_printTestBannerCallback || !m_setPrintDensityCallback) {
    request->send(
        500, "application/json",
        "{\"success\":false,\"message\":\"Printer callback not set\"}");
    return;
  }

  // Get density from URL query parameter (default to 64 if not provided)
  uint8_t density = 64;
  if (request->hasParam("density")) {
    int densityValue = request->getParam("density")->value().toInt();
    Serial.printf("Test banner: Received density parameter from URL: %d\n",
                  densityValue);
    if (densityValue >= 0 && densityValue <= 127) {
      density = (uint8_t)densityValue;
    }
  } else {
    Serial.println("Test banner: No density parameter, using default 64");
  }

  Serial.printf("Test banner: Setting print density to: %d (0x%02X)\n", density,
                density);
  // Set print density before printing
  m_setPrintDensityCallback(density);

  // Send immediate response
  request->send(
      200, "application/json",
      "{\"success\":true,\"message\":\"Test banner printing started\"}");

  // Process printing asynchronously to avoid watchdog timeout
  xTaskCreate(
      [](void *params) {
        auto callback = (std::function<bool()> *)params;

        Serial.println("Starting async test banner print task");
        bool success = (*callback)();

        if (success) {
          Serial.println("Async test banner print completed successfully");
        } else {
          Serial.println("Async test banner print failed");
        }

        delete callback;
        vTaskDelete(NULL);
      },
      "test_banner_task",
      8192, // Stack size
      new std::function<bool()>(m_printTestBannerCallback),
      1, // Priority
      NULL);
}

void GbpServer::handlePrintImage(AsyncWebServerRequest *request,
                                 const String &filename, size_t index,
                                 uint8_t *data, size_t len, bool final) {
  // Accumulate binary data directly from multipart upload
  static uint8_t *imageBuffer = nullptr;
  static size_t bufferSize = 0;
  static size_t totalReceived = 0;
  static uint8_t densityParam = 64; // Store density parameter

  if (index == 0) {
    // First chunk - allocate buffer (estimate max size)
    if (imageBuffer != nullptr) {
      delete[] imageBuffer;
    }
    // Allocate buffer for large images/text
    imageBuffer = new uint8_t[MAX_IMAGE_BUFFER_SIZE];
    bufferSize = 0;
    totalReceived = 0;
    densityParam = 64; // Reset to default

    // Debug: List all parameters
    Serial.printf("Request has %d params\n", request->params());
    for (int i = 0; i < request->params(); i++) {
      const AsyncWebParameter *p = request->getParam(i);
      Serial.printf(
          "  Param[%d]: name='%s', value='%s', isPost=%d, isFile=%d\n", i,
          p->name().c_str(), p->value().c_str(), p->isPost(), p->isFile());
    }

    // Get density from URL query parameter (not form data)
    if (request->hasParam("density")) {
      int densityValue = request->getParam("density")->value().toInt();
      Serial.printf("Received density parameter from URL: %d\n", densityValue);
      if (densityValue >= 0 && densityValue <= 127) {
        densityParam = (uint8_t)densityValue;
      }
    } else {
      Serial.println("WARNING: No density parameter in URL, using default 64");
    }

    Serial.printf("Starting image upload: %s (density will be: %d/0x%02X)\n",
                  filename.c_str(), densityParam, densityParam);
  }

  // Copy chunk to buffer
  if (imageBuffer != nullptr && (bufferSize + len) <= MAX_IMAGE_BUFFER_SIZE) {
    memcpy(imageBuffer + bufferSize, data, len);
    bufferSize += len;
    totalReceived += len;
  } else if (imageBuffer != nullptr) {
    Serial.printf(
        "WARNING: Buffer overflow prevented! bufferSize=%d, len=%d, limit=%d\n",
        bufferSize, len, MAX_IMAGE_BUFFER_SIZE);
  }

  // Check if this is the final chunk
  if (final) {
    Serial.printf("Received complete image data: %d bytes\n", bufferSize);

    if (!m_printImageDataCallback || !m_setPrintDensityCallback) {
      request->send(
          500, "application/json",
          "{\"success\":false,\"message\":\"Print image callback not set\"}");
      if (imageBuffer != nullptr) {
        delete[] imageBuffer;
        imageBuffer = nullptr;
      }
      bufferSize = 0;
      totalReceived = 0;
      return;
    }

    Serial.printf("Using stored density parameter: %d (0x%02X)\n", densityParam,
                  densityParam);
    // Set print density
    m_setPrintDensityCallback(densityParam);

    if (imageBuffer == nullptr || bufferSize == 0) {
      request->send(
          400, "application/json",
          "{\"success\":false,\"message\":\"No image data received\"}");
      bufferSize = 0;
      totalReceived = 0;
      return;
    }

    // Send HTTP response immediately to avoid blocking async_tcp
    request->send(
        200, "application/json",
        "{\"success\":true,\"message\":\"Image queued for printing\"}");

    // Create a copy of the image data for async processing
    uint8_t *imageCopy = new uint8_t[bufferSize];
    memcpy(imageCopy, imageBuffer, bufferSize);
    size_t imageSize = bufferSize;

    // Cleanup upload buffer
    delete[] imageBuffer;
    imageBuffer = nullptr;
    bufferSize = 0;
    totalReceived = 0;

    // Define task parameter structure
    struct TaskParams {
      PrintImageDataCallback callback;
      uint8_t *data;
      size_t size;
    };

    // Create task parameters
    TaskParams *taskParams = new TaskParams();
    taskParams->callback = m_printImageDataCallback;
    taskParams->data = imageCopy;
    taskParams->size = imageSize;

    // Process printing asynchronously to avoid blocking the web server
    xTaskCreate(
        [](void *params) {
          TaskParams *p = (TaskParams *)params;

          Serial.printf("Starting async print task for %d bytes\n", p->size);
          bool success = p->callback(p->data, p->size);

          if (success) {
            Serial.println("Async print completed successfully");
          } else {
            Serial.println("Async print failed");
          }

          delete[] p->data;
          delete p;
          vTaskDelete(NULL);
        },
        "print_task",
        8192, // Stack size
        taskParams,
        1, // Priority
        NULL);
  }
}
