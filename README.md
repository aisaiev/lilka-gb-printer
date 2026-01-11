# Lilka Game Boy Printer

![Demo](./media/image_1.png)

Game Boy Printer emulator implementation for the [Lilka](https://lilka.dev) v2. This project captures images sent from Game Boy Camera or other Game Boy Printer compatible games, displays them on the Lilka screen, saves to SD card, and provides a web interface for wireless image reception and viewing.

## Quick Start

1. **Build the firmware:**
   ```bash
   cd frontend && npm install && npm run build && cd ..
   pio run -t upload
   ```

2. **Connect hardware:**
   - Wire Game Boy Link Cable → Level Shifter → Lilka Extension Port
   - See [Wiring](#wiring) section for detailed pinout

3. **Choose a mode:**
   - **Direct Mode**: Select "Direct Mode" → Connect link cable → Print from Game Boy
   - **Web Mode**: Select "Web Mode" → Connect link cable → Connect to WiFi → Open browser to device IP → Print from Game Boy

## Table of Contents

- [Features](#features)
- [Hardware Requirements](#hardware-requirements)
- [Wiring](#wiring)
- [3D Printed Enclosure](#3d-printed-enclosure)
- [Installation](#installation)
- [Usage](#usage)
- [Image Format](#image-format)
- [Technical Details](#technical-details)
- [Development](#development)
- [Troubleshooting](#troubleshooting)
- [Compatible Games](#compatible-games)
- [Credits](#credits)
- [License](#license)

## Features

### Direct Mode
- ✅ Captures Game Boy Printer data via link cable
- ✅ Real-time image display on Lilka's 280x240 screen
- ✅ Automatic image scaling to fit display
- ✅ Saves images to SD card in as PNG (compressed) or PGM (uncompressed).
- ✅ Progress indicator during image transfer
- ✅ Supports compression (works with all Game Boy Printer-compatible games)
- ✅ Supports Game Boy Camera and Game Boy Printer compatible games

### Web Mode
- ✅ Captures Game Boy Printer data via link cable
- ✅ Web-based interface for wireless image viewing
- ✅ Real-time Server-Sent Events (SSE) for live progress updates
- ✅ Automatic image conversion to PNG format
- ✅ Direct image download from browser
- ✅ Modern React-based UI with Tailwind CSS
- ✅ Responsive design for desktop and mobile devices

## Hardware Requirements

- **Lilka v2** ESP32 device
- **Game Boy** (DMG, Pocket, Color, or Advance)
- **Game Boy Link Cable** (standard 6-pin link cable)
- **Level Shifter** (5V to 3.3V, 4-channel) - Required for voltage conversion
- **Micro SD card** (optional, for saving images in direct mode)
- **WiFi Access Point** (optional, for web mode)

## Wiring

Connect the Game Boy Link Cable to the Lilka extension port via a four-channel 5V to 3.3V level shifter:

```
Game Boy Link Pin  ->  Level Shifter  ->  Lilka ESP32
Pin 1 (VCC 5V)     ->  HV  -> LV      ->  3.3V (Extension Port)
Pin 2 (SIN)        ->  HV1 -> LV1     ->  GPIO 21 (Extension Port)
Pin 3 (SCK)        ->  HV3 -> LV3     ->  GPIO 48 (Extension Port)
Pin 4 (SOUT)       ->  HV2 -> LV2     ->  GPIO 47 (Extension Port)
Pin 6 (GND)        ->  GND -> GND     ->  GND (Extension Port)
```

**Important Notes:**
- Pin 5 (SD) is not used in this project
- Level shifter is **required** - direct connection will damage the ESP32
- Use the Lilka extension port for all connections

![Wiring](/media/wiring.png)

## 3D Printed Enclosure

The `stl/` folder contains 3D printable files for a custom adapter enclosure that houses the level shifter and provides a clean connection between the Game Boy Link Cable and the Lilka.

### Files

- **`top.stl`** - Top cover of the enclosure
- **`bottom.stl`** - Bottom base with compartment for level shifter

## Installation

### Prerequisites

1. **Install PlatformIO** - [Download here](https://platformio.org/)
2. **Install Node.js** (v18+) - Required for building the web interface

### Building the Firmware

1. **Clone this repository:**
   ```bash
   git clone <repository-url>
   cd lilka-gb-printer
   ```

2. **Configure WiFi credentials** (for Web mode):
   
   WiFi must be configured in KeiraOS before using this firmware.

   1. Boot Lilka into KeiraOS
   2. Go to Settings
   3. Select your WiFi network and enter password
   4. Credentials are saved in Keira's storage

   The firmware will automatically use these saved credentials.

3. **Build the web frontend:**
   ```bash
   cd frontend
   npm install
   npm run build
   cd ..
   ```
   
   This compiles the React + TypeScript application and generates embedded assets in `include/gbp_web_assets.h`.

4. **Build and upload firmware:**
   ```bash
   pio run -t upload
   ```

5. **Monitor serial output** (optional):
   ```bash
   pio device monitor
   ```

## Usage

### Mode 1: Direct Mode

1. Run firmware from KeiraOS
2. Connect the Game Boy Link Cable as described in the wiring section
3. Select **"Direct Mode"** from the main menu
4. The screen will show "Start printing on Game Boy"
5. On your Game Boy initiate a print
6. The image will appear on the Lilka screen with a progress indicator
7. Press **Start button** to save the image to SD card
8. Press **B button** to return to the main menu

Images are saved to SD card as `/gb-printer/image_000.png`, `/gb-printer/image_001.png`, etc. PNG format by default for better compression.

### Mode 2: Web Mode

1. Run firmware from KeiraOS
2. Connect the Game Boy Link Cable as described in the wiring section
3. Select **"Web Mode"** from the main menu
4. Wait for WiFi connection, the device will display its IP address once connected
6. Open a web browser on any device connected to the same WiFi network
7. Navigate to the displayed IP address (e.g., `http://192.168.1.100`)
8. The web interface will load
9. On your Game Boy initiate a print
10. Progress indicator will appear on the page
11. Once complete, the image appears on the page
12. Click **"Save"** to save as PNG, or **"Save All"** to download all images

**Web Interface Features:**
- Real-time progress updates via Server-Sent Events (SSE)
- Automatic image conversion from PGM to PNG
- Image history (multiple images in one session)
- Responsive design for mobile and desktop
- No page refresh required

## Image Format

### PNG (Default)

Images are saved to SD card in **PNG format** by default, offering:
- **50-70% smaller file sizes** compared to uncompressed formats
- **Universal compatibility** - opens in all image viewers and editors
- **8-bit grayscale** encoding (LCT_GREY color type)
- **Lossless compression** - no quality degradation
- Standard Game Boy palette: white (255), light gray (168), dark gray (96), black (0)

**Typical file sizes** (160×180 pixels):
- PNG: ~8-15 KB (varies by content complexity)
- PGM: ~29 KB (uncompressed)

### PGM (Portable Gray Map)

The original PGM (Portable Gray Map) format is still supported as an alternative:
- Simple text-based header + binary grayscale pixel data
- 160 pixels wide (Game Boy Printer standard width)
- Variable height depending on the printed image
- 8-bit grayscale (256 shades: 0=black, 255=white)
- Standard Game Boy palette: white (255), light gray (168), dark gray (96), black (0)
- Can be enabled by changing `ImageBuffer::FORMAT_PNG` to `ImageBuffer::FORMAT_PGM`

**PGM File Structure:**
```
P5
160 144
255
[binary pixel data...]
```

## Technical Details

### Architecture

This project consists of two main components:

1. **ESP32 Firmware (C++/Arduino)**
   - Game Boy Printer protocol implementation
   - Serial communication handling via interrupts
   - Image buffer management and tile decoding
   - SD card storage
   - AsyncWebServer for HTTP requests
   - Server-Sent Events (SSE) for real-time updates

#### Firmware Components (C++/Arduino)

1. **ImageBuffer** (`image_buffer.h/cpp`)
   - Manages 160×200 grayscale image buffer
   - Handles Game Boy tile decoding (2bpp → 8-bit grayscale)
   - Applies Game Boy Printer palettes
   - Scales images for display
   - **PNG encoding** using LodePNG library
   - Native PGM format support
   - Base64 encoding for web transmission

2. **PrinterProtocol** (`printer_protocol.h/cpp`)
   - Encapsulates Game Boy Printer protocol handling
   - Interrupt-driven serial communication (ISR)
   - Packet parsing and validation
   - Command processing (INIT, DATA, PRINT, etc.)
   - Progress and completion callbacks

3. **UI Managers** (`ui_manager.h/cpp`)
   - **DirectModeUI**: Progress dialogs, image display, save button handling
   - **WebModeUI**: Connection info display
   - Clean separation from business logic

4. **Application** (`application.h/cpp`)
   - Orchestrates all components
   - Manages mode transitions (menu → direct/web → menu)
   - WiFi setup and server lifecycle
   - Coordinates callbacks between protocol and UI

5. **Web Server** (`gbp_server.h/cpp`)
   - AsyncWebServer for HTTP requests
   - Server-Sent Events (SSE) for real-time updates
   - Static asset serving

#### Web Frontend (React + TypeScript)

   - Built with Vite for fast development
   - React 19 with TypeScript for type safety
   - Shadcn UI and Tailwind CSS for styling
   - Real-time EventSource API for SSE
   - Client-side PGM to PNG conversion using pngts library
   - Embedded into firmware as C header files

### Game Boy Printer Protocol

The Game Boy Printer uses a packet-based protocol over the link cable:
- **Clock frequency**: 8 kHz (normal) or 16 kHz (double speed)
- **Packet structure**: Header (0x88 0x33) + Command + Length + Data + Checksum + Footer (0x00 0x00)
- **Commands**:
  - `INIT (0x01)`: Initialize printer
  - `DATA (0x04)`: Send image tile data
  - `PRINT (0x02)`: Execute print with margins/palette
  - `INQUIRY (0x0F)`: Status check
  - `BREAK (0x08)`: Cancel operation

### Image Processing

1. **Tile Decoding**: Game Boy sends 8×8 pixel tiles in 2bpp format (2 bits per pixel)
2. **Palette Application**: 2-bit values mapped to 8-bit grayscale using palette byte
3. **Buffer Assembly**: Tiles are arranged in image buffer (160 pixels wide)
4. **Compression**: Supports run-length encoding (automatically handled)
5. **Display Scaling**: Images scaled to fit Lilka's 280×240 screen
6. **Storage**: Raw PGM format for lossless grayscale preservation

### Hardware Communication

- **GPIO Interrupts**: Clock signal (GPIO 48) triggers interrupt for precise timing
- **Level Shifting**: 5V Game Boy signals converted to 3.3V ESP32 safe levels
- **Bidirectional SPI-like protocol**: Master (Game Boy) controls clock, slave (ESP32) responds
- **Status byte**: ESP32 sends acknowledgment status after each packet

### Web Server Architecture

- **AsyncWebServer**: Non-blocking HTTP server for ESP32
- **Server-Sent Events (SSE)**: Real-time unidirectional communication
- **Event Types**:
  - `progress`: Image transfer progress (0-100)
  - `image`: Base64-encoded PGM data
- **Static Asset Embedding**: HTML, CSS, JS bundled into firmware

### File Structure

```
lilka-gb-printer/
├── src/                     # ESP32 firmware source
│   ├── application.cpp      # Main application coordinator
│   ├── gbp_pkt.cpp          # Packet parsing implementation
│   ├── gbp_serial_io.cpp    # Serial communication & interrupts
│   ├── gbp_server.cpp       # Web server & SSE handling
│   ├── image_buffer.cpp     # Image storage & PNG encoding
│   ├── main.cpp             # Main application logic & menu
│   ├── printer_protocol.cpp # GB protocol & serial I/O
│   ├── ui_manager.cpp       # UI components (Direct/Web modes)
│   └── wifi_config.cpp      # WiFi credential management
├── include/                 # Header files
│   ├── application.h        # Application coordinator interface
│   ├── gameboy_printer_protocol.h  # Protocol constants
│   ├── gbp_cbuff.h         # Circular buffer for serial data
│   ├── gbp_pkt.h           # Packet parser interface
│   ├── gbp_serial_io.h     # Serial I/O interface
│   ├── gbp_server.h        # Web server interface
│   ├── gbp_web_assets.h    # Embedded web assets (auto-generated)
│   ├── image_buffer.h      # Image buffer & encoding interface
│   ├── printer_protocol.h  # Protocol handler interface
|   ├── ui_manager.h        # UI manager interfaces
│   └── wifi_config.h       # WiFi configuration (user-created)
├── frontend/               # React web application
│   ├── src/
│   │   ├── App.tsx         # Main application component
│   │   ├── hooks/
│   │   │   └── useGameBoyPrinter.ts  # SSE connection hook
│   │   └── components/     # UI components
│   ├── package.json        # NPM dependencies
│   ├── vite.config.ts      # Vite build configuration
│   └── postbuild-assets.js # Asset embedding script
├── stl/                    # 3D printable enclosure files
├── platformio.ini          # PlatformIO configuration
└── README.md               # This file
```

## Development

### Building the Frontend

```bash
cd frontend
npm install
npm run dev      # Start development server
npm run build    # Build for production
npm run lint     # Run ESLint
```

The build process:
1. Compiles TypeScript to JavaScript
2. Bundles with Vite
3. Runs `postbuild-assets.js` to convert HTML/CSS/JS to C header files
4. Generates `include/gbp_web_assets.h` with embedded assets

### Modifying the Firmware

1. Edit source files in `src/` or headers in `include/`
2. Build and upload:
   ```bash
   pio run -t upload
   ```
3. Monitor serial output for debugging:
   ```bash
   pio device monitor
   ```

1. **Data Reception**: Interrupt-driven serial communication captures bytes
2. **Packet Parsing**: Validates packets and extracts commands/data
3. **Tile Decoding**: Converts 2bpp Game Boy tile format to 8-bit grayscale
4. **Palette Application**: Applies the Game Boy's 4-shade palette
5. **Display Scaling**: Scales 160-width image to fit 280x240 screen
6. **File Saving**: Writes PGM format with proper headers

## Troubleshooting

### No data received
- Check wiring connections
- Ensure GPIO pins are correct (48, 47, 21)
- Verify level shifter is powered (3.3V on LV side, 5V on HV side)
- Check that level shifter channels are connected correctly
- Verify Game Boy is properly sending data (try with original printer if available)
- Check serial monitor for error messages

### SD card not detected
- Ensure SD card is properly inserted
- Format SD card as FAT32
- Check SD card is not write-protected

### Image appears corrupted
- Try re-sending the image from Game Boy
- Check for loose connections in link cable
- Verify power supply is stable
- Ensure level shifter is functioning properly

### Web interface not loading
- Verify WiFi connection is active (check serial monitor)
- Ensure you're on the same network as the Lilka device

### Images not appearing in web interface
- Check browser console for JavaScript errors
- Verify EventSource connection is established
- Ensure Game Boy is actually sending data (check serial monitor)
- Try refreshing the page

## Compatible Games

This emulator works with any Game Boy game that supports the Game Boy Printer:

- **Game Boy Camera**: Take photos and print them
- **Super Mario Bros. Deluxe**: Print high scores and images
- **Pokémon Gold/Silver/Crystal**: Print Pokédex, boxes, and more
- And many more...

## Credits

- **Original Arduino GB Printer Emulator**: [Brian Khuu (mofosyne)](https://github.com/mofosyne/arduino-gameboy-printer-emulator)
- **Lilka SDK**: [Lilka Dev](https://github.com/lilka-dev/sdk)
- **LodePNG Library**: [Lode Vandevenne](https://github.com/lvandeve/lodepng)
- **GB Printer Protocol Documentation**: Game Boy Programming Manual

## License

This project is licensed under the GNU General Public License v3.0 (GPL-3.0).

See the LICENSE file for details.
