#include "image_buffer.h"
#include <SD.h>
#include <base64.h>
#include <lilka.h>
#include <lodepng.h>

ImageBuffer::ImageBuffer()
    : m_height(0), m_tileCount(0), m_palette(0xE4), m_ready(false),
      m_fileCounter(0) {
  memset(m_buffer, 255, sizeof(m_buffer));
  m_lastSavedFilename[0] = '\0';
}

void ImageBuffer::reset() {
  m_height = 0;
  m_tileCount = 0;
  m_ready = false;
  memset(m_buffer, 255, sizeof(m_buffer));
}

void ImageBuffer::decodeTile(const uint8_t *tileData, int tileX, int tileY) {
  // Each tile is 8x8 pixels, 16 bytes (2 bits per pixel)
  for (int y = 0; y < 8; y++) {
    uint8_t byte1 = tileData[y * 2];
    uint8_t byte2 = tileData[y * 2 + 1];

    for (int x = 0; x < 8; x++) {
      int bit = 7 - x;
      uint8_t pixel = ((byte1 >> bit) & 1) | (((byte2 >> bit) & 1) << 1);

      // Apply palette (convert 2-bit to grayscale using palette)
      uint8_t shade = (m_palette >> (pixel * 2)) & 0x03;
      // Game Boy Printer palette: 0=lightest, 3=darkest
      const uint8_t palette_values[4] = {255, 168, 96, 0};
      uint8_t grayscale = palette_values[shade];

      int bufferPos = (tileY + y) * WIDTH + (tileX + x);
      if (bufferPos < WIDTH * MAX_HEIGHT) {
        m_buffer[bufferPos] = grayscale;
      }
    }
  }

  updateHeight(tileY);
}

void ImageBuffer::updateHeight(int tileY) {
  uint16_t newHeight = tileY + 8;
  if (newHeight > m_height) {
    m_height = newHeight;
  }
}

void ImageBuffer::display() {
  if (m_height == 0)
    return;

  // Create canvas for better performance
  lilka::Canvas canvas(lilka::display.width(), lilka::display.height());
  canvas.fillScreen(lilka::colors::Black);

  // Scale image to fit screen
  int displayWidth = lilka::display.width();
  int displayHeight = lilka::display.height();

  // Calculate scaling factor
  float scaleX = (float)displayWidth / WIDTH;
  float scaleY = (float)displayHeight / m_height;
  float scale = (scaleX < scaleY) ? scaleX : scaleY;

  int scaledWidth = (int)(WIDTH * scale);
  int scaledHeight = (int)(m_height * scale);
  int offsetX = (displayWidth - scaledWidth) / 2;
  int offsetY = (displayHeight - scaledHeight) / 2;

  // Draw scaled image to canvas
  for (int y = 0; y < scaledHeight; y++) {
    for (int x = 0; x < scaledWidth; x++) {
      int srcX = (int)(x / scale);
      int srcY = (int)(y / scale);

      if (srcX >= 0 && srcX < WIDTH && srcY >= 0 && srcY < m_height) {
        uint8_t gray = m_buffer[srcY * WIDTH + srcX];
        uint16_t color = canvas.color565(gray, gray, gray);
        canvas.drawPixel(offsetX + x, offsetY + y, color);
      }
    }
  }

  // Transfer canvas to display in one operation
  lilka::display.drawCanvas(&canvas);
}

String ImageBuffer::toPGMBase64() const {
  if (m_height == 0)
    return String("");

  // Construct PGM header
  String pgmHeader = "P5\n";
  pgmHeader += String(WIDTH) + " " + String(m_height) + "\n255\n";
  size_t headerLen = pgmHeader.length();
  size_t imageLen = WIDTH * m_height;
  size_t totalLen = headerLen + imageLen;

  uint8_t *pgmData = (uint8_t *)malloc(totalLen);
  if (!pgmData)
    return String("");

  memcpy(pgmData, pgmHeader.c_str(), headerLen);
  memcpy(pgmData + headerLen, m_buffer, imageLen);
  String base64Str = base64::encode(pgmData, totalLen);
  free(pgmData);

  return base64Str;
}

bool ImageBuffer::saveToSD(const char *directory, ImageFormat format) {
  if (format == FORMAT_PNG) {
    return saveToPNG(directory);
  } else {
    return saveToPGM(directory);
  }
}

bool ImageBuffer::saveToPNG(const char *directory) {
  if (m_height == 0)
    return false;

  // Create directory if it doesn't exist
  if (!SD.exists(directory)) {
    SD.mkdir(directory);
  }

  // Find next available filename
  char filename[48];
  while (true) {
    snprintf(filename, sizeof(filename), "%s/image_%03d.png", directory,
             m_fileCounter);
    if (!SD.exists(filename))
      break;
    m_fileCounter++;
    if (m_fileCounter > 999) {
      Serial.println("Error: Too many images saved");
      return false;
    }
  }

  // Encode PNG in memory
  unsigned char *png = nullptr;
  size_t pngSize = 0;

  unsigned error = lodepng_encode_memory(&png, &pngSize, m_buffer, WIDTH,
                                         m_height, LCT_GREY, 8);

  if (error) {
    Serial.print("PNG encoding error: ");
    Serial.println(lodepng_error_text(error));
    if (png)
      free(png);
    return false;
  }

  // Write PNG to SD card
  File file = SD.open(filename, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to open file for writing");
    free(png);
    return false;
  }

  file.write(png, pngSize);
  file.close();
  free(png);

  Serial.print("PNG saved: ");
  Serial.println(filename);
  Serial.print("Size: ");
  Serial.print(pngSize);
  Serial.println(" bytes");

  // Store filename for display
  strncpy(m_lastSavedFilename, filename, sizeof(m_lastSavedFilename) - 1);
  m_lastSavedFilename[sizeof(m_lastSavedFilename) - 1] = '\0';

  m_fileCounter++;
  return true;
}

bool ImageBuffer::saveToPGM(const char *directory) {
  if (m_height == 0)
    return false;

  // Create directory if it doesn't exist
  if (!SD.exists(directory)) {
    SD.mkdir(directory);
  }

  // Find next available filename
  char filename[48];
  while (true) {
    snprintf(filename, sizeof(filename), "%s/image_%03d.pgm", directory,
             m_fileCounter);
    if (!SD.exists(filename))
      break;
    m_fileCounter++;
    if (m_fileCounter > 999) {
      Serial.println("Error: Too many images saved");
      return false;
    }
  }

  File file = SD.open(filename, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to open file for writing");
    return false;
  }

  // Write PGM header (P5 = binary grayscale)
  file.println("P5");
  file.print(WIDTH);
  file.print(" ");
  file.println(m_height);
  file.println("255");

  // Write pixel data
  file.write(m_buffer, WIDTH * m_height);
  file.close();

  Serial.print("PGM saved: ");
  Serial.println(filename);

  // Store filename for display
  strncpy(m_lastSavedFilename, filename, sizeof(m_lastSavedFilename) - 1);
  m_lastSavedFilename[sizeof(m_lastSavedFilename) - 1] = '\0';

  m_fileCounter++;
  return true;
}
