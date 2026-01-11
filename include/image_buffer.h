#ifndef IMAGE_BUFFER_H
#define IMAGE_BUFFER_H

#include <Arduino.h>

class ImageBuffer {
public:
  enum ImageFormat {
    FORMAT_PGM, // Portable Gray Map (uncompressed)
    FORMAT_PNG  // PNG (compressed)
  };

  static constexpr uint16_t WIDTH = 160;
  static constexpr uint16_t MAX_HEIGHT = 200;

  ImageBuffer();

  // Image buffer management
  void reset();
  void decodeTile(const uint8_t *tileData, int tileX, int tileY);
  void setPalette(uint8_t palette) { m_palette = palette; }

  // Getters
  uint16_t getHeight() const { return m_height; }
  uint16_t getTileCount() const { return m_tileCount; }
  const uint8_t *getBuffer() const { return m_buffer; }
  bool isReady() const { return m_ready; }

  // State management
  void setReady(bool ready) { m_ready = ready; }
  void incrementTileCount() { m_tileCount++; }

  // Display and export
  void display();
  String toPGMBase64() const;
  bool saveToSD(const char *directory = "/gb-printer",
                ImageFormat format = FORMAT_PNG);
  bool saveToPNG(const char *directory = "/gb-printer");
  bool saveToPGM(const char *directory = "/gb-printer");

  // Get last saved filename
  const char *getLastSavedFilename() const { return m_lastSavedFilename; }

private:
  uint8_t m_buffer[WIDTH * MAX_HEIGHT];
  uint16_t m_height;
  uint16_t m_tileCount;
  uint8_t m_palette;
  bool m_ready;
  uint16_t m_fileCounter;
  char m_lastSavedFilename[48];

  void updateHeight(int tileY);
};

#endif // IMAGE_BUFFER_H
