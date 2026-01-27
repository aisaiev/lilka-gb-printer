# Lilka Game Boy Printer

![Demo](./media/image_1.png)

Game Boy Printer emulator implementation for the [Lilka](https://lilka.dev) v2. This project captures images sent from Game Boy Camera or other Game Boy Printer compatible games, displays them on the Lilka screen, saves to SD card, and provides a web interface for wireless image reception and viewing.<br>It also supports printing images and text to a real Game Boy Printer.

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
- ✅ **Print to Game Boy Printer** - Send images and text to the Game Boy Printer
- ✅ **Text printing** - Type text in the browser and print it on Game Boy Printer with:
  - Adjustable font size (8-24px)
  - Text alignment (left, center, right, justify)
  - Word wrap or character split modes
  - Automatic line wrapping and pagination
- ✅ **Print density control** (0-127) - Adjust darkness of printed output
- ✅ Real-time Server-Sent Events (SSE) for live progress updates
- ✅ Automatic image conversion to PNG format
- ✅ Upload and print custom images from your computer
- ✅ Print test banner for troubleshooting
- ✅ Direct image download from browser
- ✅ Modern React-based UI with shadcn/ui components and Tailwind CSS
- ✅ Responsive design for desktop and mobile devices

## Hardware Requirements

- **Lilka v2** ESP32 device
- **Game Boy** (DMG, Pocket, Color, or Advance)
- **Game Boy Link Cable** (standard 6-pin link cable)
- **Level Shifter** (5V to 3.3V, 4-channel) - Required for voltage conversion
- **Micro SD card** (optional, for saving images in direct mode)
- **WiFi Access Point** (optional, for web mode)
- **Game Boy Printer** (optional, for printing from web interface on Game Boy Printer)

## Wiring

### Option 1: Receiving from Game Boy (Direct Mode / Web Mode Receive)

Connect the Game Boy Link Cable to the Lilka extension port via a four-channel 5V to 3.3V level shifter:

```
Game Boy Link Cable  ->  Level Shifter  ->  Lilka ESP32
Pin 1 (VCC 5V)       ->  HV  -> LV      ->  3.3V (Extension Port)
Pin 2 (SIN)          ->  HV1 -> LV1     ->  GPIO 21 (Extension Port)
Pin 3 (SCK)          ->  HV3 -> LV3     ->  GPIO 48 (Extension Port)
Pin 4 (SOUT)         ->  HV2 -> LV2     ->  GPIO 47 (Extension Port)
Pin 6 (GND)          ->  GND -> GND     ->  GND (Extension Port)
```

![Wiring](/media/wiring_option_1.png)


### Option 2: Printing on Game Boy Printer (Web Mode Print)

Connect the Game Boy Printer Link Cable to the Lilka via a four-channel 5V to 3.3V level shifter, DC step-up to 5v, Arduino Pro Mini and P-MOSFET for power control

![Wiring](/media/wiring_option_2.png)

**Important Notes:**
- Pin 5 (SD) is not used in this project
- Level shifter is **required** - direct connection will damage the ESP32
- Use the Lilka extension port for all connections

For Option 2:
- **Arduino Pro Mini** is used to interface with the Game Boy Printer
- **DC-DC Step-Up Converter** is required to provide stable 5V power to the Arduino Pro Mini
- **P-MOSFET is required** to control Arduino Pro Mini power. Used IRF4905 or equivalent.
- The Lilka acts as the master device when printing to a real Game Boy Printer

## 3D Printed Enclosure

The `stl/` folder contains 3D printable files for a custom adapter enclosure

### Files

- **`top.stl`** - Top cover of the enclosure for Option 1
- **`bottom.stl`** - Bottom base of the enclosure for Option 1
- **`top2.stl`** - Top cover of enclosure for Option 2
- **`bottom2.stl`** - Bottom base of enclosure for Option 2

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
5. Open a web browser on any device connected to the same WiFi network
6. Navigate to the displayed IP address (e.g., `http://192.168.1.100`)
7. The web interface will load with two tabs: **Receive Images** and **Print Images**

#### Receiving Images from Game Boy
1. Click on the **"Receive Images"** tab
2. On your Game Boy initiate a print
3. Progress indicator will appear on the page
4. Once complete, the image appears on the page
5. Click **"Save"** to download individual images, or **"Save All"** to download all images

#### Printing to Real Game Boy Printer
1. Connect a real Game Boy Printer as described in Option 2 of the Wiring section
2. Click on the **"Print Images"** tab
3. Adjust **Print Density** slider (0-127) to control darkness (64 is normal)
4. Choose from three printing options:
   
   **Option A: Upload and Print Custom Image**
   - Click **"Choose Image"**
   - Select any image file from your computer
   - Image will be automatically converted to Game Boy format (160px wide, 4 shades of gray)
   - Click **"Print Image"** to send to the printer
   
   **Option B: Print Text**
   - Enter text in the textarea
   - Adjust **Font Size** (8-24px) using +/- buttons
   - Select **Text Alignment**: Left, Center, Right, or Justify
   - Toggle **Word Wrap**: "Wrap" keeps words intact, "Split" allows mid-word breaks
   - Click **"Print"** to send text to the printer
   
   **Option C: Print Test Image**
   - Click **"Print Test Image"** at the bottom
   - Useful for verifying printer connection and testing density settings

**Web Interface Features:**
- Real-time progress updates via Server-Sent Events (SSE)
- Automatic image conversion from PGM to PNG in receive mode
- Automatic image conversion from any format to Game Boy Printer format
- Image history (multiple images in one session)
- Responsive design for mobile and desktop
- No page refresh required
- Live print progress tracking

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

3. **GbpPrinterOutput** (`gbp_printer_output.h/cpp`)
   - Implements Game Boy Printer master mode
   - Sends commands to real Game Boy Printer
   - UART1 communication (GPIO 43/44) at 115200 baud
   - P-MOSFET power control (GPIO 14) for Arduino power management
   - Print density control (0x00-0x7F)
   - Progress tracking with SSE event callbacks
   - Handles test image, custom images, and text printing
   - Sequential packet transmission with delays

4. **UI Managers** (`ui_manager.h/cpp`)
   - **DirectModeUI**: Progress dialogs, image display, save button handling
   - **WebModeUI**: Connection info display with IP address
   - Clean separation from business logic

5. **Application** (`application.h/cpp`)
   - Orchestrates all components
   - Manages mode transitions (menu → direct/web → menu)
   - WiFi setup and server lifecycle
   - Coordinates callbacks between protocol, printer output, and UI

6. **Web Server** (`gbp_server.h/cpp`)
   - AsyncWebServer for HTTP requests
   - Server-Sent Events (SSE) for real-time updates
   - Print endpoints:
     - `/print-test` - Print test image
     - `/print-image` - Upload and print custom images (multipart/form-data)
   - Density parameter support via URL query strings
   - Callback system for printer operations
   - Static asset serving

#### Web Frontend (React + TypeScript)

   - Built with Vite for fast development
   - React 19 with TypeScript for type safety
   - Shadcn UI components for modern, accessible interface
   - Tailwind CSS for styling
   - Two-tab interface: Receive Images and Print Images
   - Real-time EventSource API for SSE connection
   - Client-side image processing:
     - Canvas API for text rendering with Floyd-Steinberg dithering
     - Image scaling and format conversion to Game Boy tiles
     - Support for custom fonts, alignment, and word wrapping
   - Print controls:
     - Density slider (0-127)
     - Font size adjuster (8-24px)
     - Text alignment buttons (left/center/right/justify)
     - Word wrap toggle (wrap/split)
     - File upload for custom images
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
├── src/                        # ESP32 firmware source
│   ├── application.cpp         # Main application coordinator
│   ├── gbp_pkt.cpp             # Packet parsing implementation
│   ├── gbp_printer_output.cpp  # Printer output to real GB Printer
│   ├── gbp_serial_io.cpp       # Serial communication & interrupts
│   ├── gbp_server.cpp          # Web server & SSE handling + print endpoints
│   ├── image_buffer.cpp        # Image storage & PNG encoding
│   ├── main.cpp                # Main application logic & menu
│   ├── printer_protocol.cpp    # GB protocol & serial I/O
│   ├── ui_manager.cpp          # UI components (Direct/Web modes)
│   └── wifi_config.cpp         # WiFi credential management
├── include/                    # Header files
│   ├── application.h           # Application coordinator interface
│   ├── gameboy_printer_protocol.h  # Protocol constants
│   ├── gbp_cbuff.h             # Circular buffer for serial data
│   ├── gbp_pkt.h               # Packet parser interface
│   ├── gbp_printer_output.h    # Printer output interface
│   ├── gbp_serial_io.h         # Serial I/O interface
│   ├── gbp_server.h            # Web server interface
│   ├── gbp_web_assets.h        # Embedded web assets (auto-generated)
│   ├── image_buffer.h          # Image buffer & encoding interface
│   ├── printer_protocol.h      # Protocol handler interface
|   ├── ui_manager.h            # UI manager interfaces
│   └── wifi_config.h           # WiFi configuration
├── frontend/                   # React web application
│   ├── src/
│   │   ├── App.tsx             # Main application component
│   │   ├── contexts/
│   │   │   ├── SSEContext.tsx        # SSE Provider component
│   │   │   └── sse-context.ts        # SSE Context definition
│   │   ├── hooks/
│   │   │   ├── useGameBoyPrinter.ts  # Image reception hook
│   │   │   ├── usePrintProgress.ts   # Print progress hook
│   │   │   └── useSSE.ts             # Shared SSE connection
│   │   └── components/
│   │       ├── PrintImagesTab.tsx    # Print interface
│   │       ├── ReceiveImagesTab.tsx  # Image reception interface
│   │       └── ui/                   # Shadcn UI components
│   ├── package.json        # NPM dependencies
│   ├── vite.config.ts      # Vite build configuration
│   └── postbuild-assets.js # Asset embedding script
├── arduino/                # Arduino sketch for GB Printer bridge
│   └── Arduino_interface.ino  # Serial bridge for printer communication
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

### Printing to Game Boy Printer not working
- Verify Arduino bridge is uploaded and running (check Arduino serial monitor at 115200 baud)
- Ensure P-MOSFET is wired correctly for power control (GPIO 14)
- Check that UART1 pins (GPIO 43/44) are connected
- Test with "Print Test Image" first to verify basic connectivity
- Verify Game Boy Printer has fresh batteries and thermal paper
- Check serial monitor for printer status responses
- Try adjusting print density (lower values = lighter, higher = darker)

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

### Text printing issues
- If text is cut off, reduce font size or enable word wrap
- For very long text, it will be split across multiple packets automatically
- Characters not printing correctly: Ensure monospace font is being used
- Alignment issues: Try different alignment modes or adjust font size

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
