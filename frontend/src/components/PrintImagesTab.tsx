import { Button } from '@/components/ui/button';
import { ButtonGroup } from '@/components/ui/button-group';
import { Progress } from '@/components/ui/progress';
import { Slider } from '@/components/ui/slider';
import {
  InputGroup,
  InputGroupAddon,
  InputGroupButton,
  InputGroupTextarea,
  InputGroupInput,
} from '@/components/ui/input-group';
import { useState, useRef } from 'react';
import {
  TextAlignCenterIcon,
  TextAlignEndIcon,
  TextAlignJustifyIcon,
  TextAlignStartIcon,
  Upload,
} from 'lucide-react';
import { usePrintProgress } from '@/hooks/usePrintProgress';

export function PrintImagesTab() {
  const { printProgress, isPrinting, setIsPrinting } = usePrintProgress();
  const [printMessage, setPrintMessage] = useState<string | null>(null);
  const [selectedImage, setSelectedImage] = useState<string | null>(null);
  const [imageFile, setImageFile] = useState<File | null>(null);
  const [printDensity, setPrintDensity] = useState<number>(64); // Default 0x40
  const [textInput, setTextInput] = useState<string>('');
  const [textAlign, setTextAlign] = useState<
    'left' | 'center' | 'right' | 'justify'
  >('left');
  const [fontSize, setFontSize] = useState<number>(12);
  const [wordWrap, setWordWrap] = useState<boolean>(true);
  const fileInputRef = useRef<HTMLInputElement>(null);

  // Update print message when there's an error in progress
  if (printProgress?.message.startsWith('ERROR:') && !printMessage) {
    setPrintMessage(`✗ ${printProgress.message}`);
  }

  const handlePrintTestBanner = async (): Promise<void> => {
    setIsPrinting(true);
    setPrintMessage(null);

    try {
      const response = await fetch(`/print-test?density=${printDensity}`, {
        method: 'POST',
      });

      const data = await response.json();

      if (!data.success) {
        setPrintMessage(`✗ Error: ${data.message}`);
        console.error('Print failed:', data.message);
        setIsPrinting(false);
      }
    } catch (err) {
      const errorMessage = err instanceof Error ? err.message : 'Unknown error';
      setPrintMessage(`✗ Failed to send print command: ${errorMessage}`);
      console.error('Print request failed:', err);
      setIsPrinting(false);
    } finally {
      // Clear message after 5 seconds
      setTimeout(() => setPrintMessage(null), 5000);
    }
  };

  const processImageForPrinter = async (file: File): Promise<Uint8Array> => {
    return new Promise((resolve, reject) => {
      const img = new Image();
      const canvas = document.createElement('canvas');
      const ctx = canvas.getContext('2d');

      if (!ctx) {
        reject(new Error('Failed to get canvas context'));
        return;
      }

      img.onload = () => {
        // Game Boy Printer specs: 160 pixels wide, unlimited height
        const targetWidth = 160;

        // Scale to fit width while maintaining aspect ratio
        const scaleFactor = targetWidth / img.width;
        const scaledHeight = img.height * scaleFactor;

        // Round up to nearest multiple of 8 (tile height)
        const targetHeight = Math.ceil(scaledHeight / 8) * 8;

        canvas.width = targetWidth;
        canvas.height = targetHeight;

        // Draw and scale image - fill with white first, then draw scaled image
        ctx.fillStyle = 'white';
        ctx.fillRect(0, 0, targetWidth, targetHeight);
        ctx.drawImage(img, 0, 0, targetWidth, scaledHeight);

        // Get image data
        const imageData = ctx.getImageData(0, 0, targetWidth, targetHeight);
        const pixels = imageData.data;

        // Convert to grayscale first
        const grayscale = new Float32Array(targetWidth * targetHeight);
        for (let i = 0; i < targetWidth * targetHeight; i++) {
          const pixelIndex = i * 4;
          const r = pixels[pixelIndex];
          const g = pixels[pixelIndex + 1];
          const b = pixels[pixelIndex + 2];
          grayscale[i] = 0.299 * r + 0.587 * g + 0.114 * b;
        }

        // Apply Floyd-Steinberg dithering for better detail preservation
        const quantized = new Uint8Array(targetWidth * targetHeight);
        for (let y = 0; y < targetHeight; y++) {
          for (let x = 0; x < targetWidth; x++) {
            const i = y * targetWidth + x;
            const oldGray = grayscale[i];

            // Quantize to 4 levels (0, 1, 2, 3)
            const newGray = Math.round((oldGray / 255) * 3);
            quantized[i] = newGray;

            // Calculate error
            const error = oldGray - (newGray * 255) / 3;

            // Distribute error to neighboring pixels (Floyd-Steinberg)
            if (x + 1 < targetWidth) {
              grayscale[i + 1] += (error * 7) / 16;
            }
            if (y + 1 < targetHeight) {
              if (x > 0) {
                grayscale[i + targetWidth - 1] += (error * 3) / 16;
              }
              grayscale[i + targetWidth] += (error * 5) / 16;
              if (x + 1 < targetWidth) {
                grayscale[i + targetWidth + 1] += (error * 1) / 16;
              }
            }
          }
        }

        // Convert to 2-bit Game Boy tiles
        // Each tile is 8x8 pixels = 16 bytes
        const tilesX = targetWidth / 8; // 20 tiles
        const tilesY = targetHeight / 8;
        const tileData: number[] = [];

        for (let tileY = 0; tileY < tilesY; tileY++) {
          for (let tileX = 0; tileX < tilesX; tileX++) {
            // Process each 8x8 tile
            for (let y = 0; y < 8; y++) {
              let byte1 = 0;
              let byte2 = 0;

              for (let x = 0; x < 8; x++) {
                const pixelX = tileX * 8 + x;
                const pixelY = tileY * 8 + y;
                const pixelIndex = pixelY * targetWidth + pixelX;

                // Get quantized value (0-3)
                const colorValue = 3 - quantized[pixelIndex]; // Invert for Game Boy

                // Game Boy tile format: 2 bits per pixel, stored in two bytes
                const bitPos = 7 - x;
                if (colorValue & 1) byte1 |= 1 << bitPos;
                if (colorValue & 2) byte2 |= 1 << bitPos;
              }

              tileData.push(byte1, byte2);
            }
          }
        }

        resolve(new Uint8Array(tileData));
      };

      img.onerror = () => {
        reject(new Error('Failed to load image'));
      };

      img.src = URL.createObjectURL(file);
    });
  };

  const handleFileSelect = (event: React.ChangeEvent<HTMLInputElement>) => {
    const file = event.target.files?.[0];
    if (file) {
      setImageFile(file);
      const reader = new FileReader();
      reader.onload = (e) => {
        setSelectedImage(e.target?.result as string);
      };
      reader.readAsDataURL(file);
      setPrintMessage(null);
    }
  };

  const processTextForPrinter = (
    text: string,
    align: 'left' | 'center' | 'right' | 'justify',
    fontSizeInput: number,
    wrapWords: boolean,
  ): Uint8Array => {
    const canvas = document.createElement('canvas');
    const ctx = canvas.getContext('2d');

    if (!ctx) {
      throw new Error('Failed to get canvas context');
    }

    // Game Boy Printer specs: 160 pixels wide
    const targetWidth = 160;
    const lineHeight = Math.ceil(fontSizeInput * 1.3); // Dynamic line height based on font size
    const padding = 8;

    // Set up font
    ctx.font = `${fontSizeInput}px monospace`;

    // Calculate text dimensions with word wrapping
    // Handle newlines in the input text
    const paragraphs = text.split('\n');
    const lines: string[] = [];

    for (const paragraph of paragraphs) {
      if (!paragraph.trim()) {
        // Empty line
        lines.push('');
        continue;
      }

      if (wrapWords) {
        // Wrap mode: normal word wrapping
        const words = paragraph.split(' ');
        let currentLine = '';

        for (const word of words) {
          const testLine = currentLine ? `${currentLine} ${word}` : word;
          const metrics = ctx.measureText(testLine);

          if (metrics.width > targetWidth - padding * 2) {
            if (currentLine) {
              lines.push(currentLine);
              currentLine = word;
            } else {
              // Word itself is too long, push it anyway
              lines.push(word);
              currentLine = '';
            }
          } else {
            currentLine = testLine;
          }
        }

        if (currentLine) {
          lines.push(currentLine);
        }
      } else {
        // Split mode: split text character by character at line boundaries
        let currentLine = '';

        for (const char of paragraph) {
          const testLine = currentLine + char;
          const metrics = ctx.measureText(testLine);

          if (metrics.width > targetWidth - padding * 2) {
            if (currentLine) {
              lines.push(currentLine);
            }
            currentLine = char;
          } else {
            currentLine = testLine;
          }
        }

        if (currentLine) {
          lines.push(currentLine);
        }
      }
    }

    // Calculate canvas height (round up to multiple of 8)
    const textHeight = lines.length * lineHeight + padding * 2;
    const targetHeight = Math.ceil(textHeight / 8) * 8;

    canvas.width = targetWidth;
    canvas.height = targetHeight;

    // Fill with white background
    ctx.fillStyle = 'white';
    ctx.fillRect(0, 0, targetWidth, targetHeight);

    // Draw text with alignment
    ctx.fillStyle = 'black';
    ctx.font = `${fontSizeInput}px monospace`;
    ctx.textBaseline = 'top';

    lines.forEach((line, i) => {
      const y = padding + i * lineHeight;

      if (align === 'left') {
        ctx.fillText(line, padding, y);
      } else if (align === 'center') {
        const metrics = ctx.measureText(line);
        const x = (targetWidth - metrics.width) / 2;
        ctx.fillText(line, x, y);
      } else if (align === 'right') {
        const metrics = ctx.measureText(line);
        const x = targetWidth - metrics.width - padding;
        ctx.fillText(line, x, y);
      } else if (align === 'justify') {
        // Justify text by adding space between words
        const words = line.trim().split(/\s+/);
        if (words.length === 1) {
          // Single word, align left
          ctx.fillText(line, padding, y);
        } else {
          const totalTextWidth = words.reduce(
            (sum, word) => sum + ctx.measureText(word).width,
            0,
          );
          const availableSpace = targetWidth - padding * 2 - totalTextWidth;
          const spaceBetweenWords = availableSpace / (words.length - 1);

          let x = padding;
          words.forEach((word) => {
            ctx.fillText(word, x, y);
            x += ctx.measureText(word).width + spaceBetweenWords;
          });
        }
      }
    });

    // Get image data and convert to grayscale/dithered format
    const imageData = ctx.getImageData(0, 0, targetWidth, targetHeight);
    const pixels = imageData.data;

    // Convert to grayscale
    const grayscale = new Float32Array(targetWidth * targetHeight);
    for (let i = 0; i < targetWidth * targetHeight; i++) {
      const pixelIndex = i * 4;
      const r = pixels[pixelIndex];
      const g = pixels[pixelIndex + 1];
      const b = pixels[pixelIndex + 2];
      grayscale[i] = 0.299 * r + 0.587 * g + 0.114 * b;
    }

    // Apply Floyd-Steinberg dithering
    const quantized = new Uint8Array(targetWidth * targetHeight);
    for (let y = 0; y < targetHeight; y++) {
      for (let x = 0; x < targetWidth; x++) {
        const i = y * targetWidth + x;
        const oldGray = grayscale[i];

        const newGray = Math.round((oldGray / 255) * 3);
        quantized[i] = newGray;

        const error = oldGray - (newGray * 255) / 3;

        if (x + 1 < targetWidth) {
          grayscale[i + 1] += (error * 7) / 16;
        }
        if (y + 1 < targetHeight) {
          if (x > 0) {
            grayscale[i + targetWidth - 1] += (error * 3) / 16;
          }
          grayscale[i + targetWidth] += (error * 5) / 16;
          if (x + 1 < targetWidth) {
            grayscale[i + targetWidth + 1] += (error * 1) / 16;
          }
        }
      }
    }

    // Convert to 2-bit Game Boy tiles (same as image processing)
    const tilesX = targetWidth / 8;
    const tilesY = targetHeight / 8;
    const tileData: number[] = [];

    for (let tileY = 0; tileY < tilesY; tileY++) {
      for (let tileX = 0; tileX < tilesX; tileX++) {
        for (let y = 0; y < 8; y++) {
          let byte1 = 0;
          let byte2 = 0;

          for (let x = 0; x < 8; x++) {
            const pixelX = tileX * 8 + x;
            const pixelY = tileY * 8 + y;
            const pixelIndex = pixelY * targetWidth + pixelX;

            const colorValue = 3 - quantized[pixelIndex];

            const bitPos = 7 - x;
            if (colorValue & 1) byte1 |= 1 << bitPos;
            if (colorValue & 2) byte2 |= 1 << bitPos;
          }

          tileData.push(byte1, byte2);
        }
      }
    }

    const result = new Uint8Array(tileData);
    return result;
  };

  const handlePrintText = async (): Promise<void> => {
    if (!textInput.trim()) {
      setPrintMessage('✗ Please enter some text first');
      return;
    }

    setIsPrinting(true);
    setPrintMessage(null);

    try {
      // Process text to Game Boy format
      const tileData = processTextForPrinter(
        textInput,
        textAlign,
        fontSize,
        wordWrap,
      );

      // Send as binary data
      const formData = new FormData();
      const blob = new Blob([tileData as BlobPart], {
        type: 'application/octet-stream',
      });
      formData.append('image', blob, 'text.bin');

      const response = await fetch(`/print-image?density=${printDensity}`, {
        method: 'POST',
        body: formData,
      });

      const data = await response.json();

      if (!data.success) {
        setPrintMessage(`✗ Error: ${data.message}`);
        console.error('Print failed:', data.message);
        setIsPrinting(false);
      }
    } catch (err) {
      const errorMessage = err instanceof Error ? err.message : 'Unknown error';
      setPrintMessage(`✗ Failed to print text: ${errorMessage}`);
      console.error('Print request failed:', err);
      setIsPrinting(false);
    } finally {
      setTimeout(() => setPrintMessage(null), 5000);
    }
  };

  const handlePrintCustomImage = async (): Promise<void> => {
    if (!imageFile) {
      setPrintMessage('✗ Please select an image first');
      return;
    }

    setIsPrinting(true);
    setPrintMessage(null);

    try {
      // Process image to Game Boy format
      const tileData = await processImageForPrinter(imageFile);

      // Send as binary data using FormData (more efficient than base64+JSON)
      const formData = new FormData();
      const blob = new Blob([tileData as BlobPart], {
        type: 'application/octet-stream',
      });
      formData.append('image', blob, 'image.bin');

      const response = await fetch(`/print-image?density=${printDensity}`, {
        method: 'POST',
        body: formData,
      });

      const data = await response.json();

      if (!data.success) {
        setPrintMessage(`✗ Error: ${data.message}`);
        console.error('Print failed:', data.message);
        setIsPrinting(false);
      }
    } catch (err) {
      const errorMessage = err instanceof Error ? err.message : 'Unknown error';
      setPrintMessage(`✗ Failed to print image: ${errorMessage}`);
      console.error('Print request failed:', err);
      setIsPrinting(false);
    } finally {
      setTimeout(() => setPrintMessage(null), 5000);
    }
  };

  return (
    <div className="w-full max-w-2xl">
      {/* <h2 className="text-2xl font-bold mt-6 mb-6 text-center">
        Print on Game Boy Printer
      </h2> */}

      {printMessage && (
        <div
          className={`mb-4 p-4 rounded-md ${
            printMessage.startsWith('✓')
              ? 'bg-green-100 dark:bg-green-900/30 text-green-800 dark:text-green-200'
              : 'bg-red-100 dark:bg-red-900/30 text-red-800 dark:text-red-200'
          }`}
        >
          <p className="font-semibold">{printMessage}</p>
        </div>
      )}

      {printProgress && (
        <div className="flex flex-col items-center gap-2 m-4">
          <Progress
            value={(printProgress.current / printProgress.total) * 100}
          />
          <p>{printProgress.message}</p>
        </div>
      )}

      <div className="flex flex-col items-center gap-6">
        <div className="w-full p-6 rounded-lg border">
          <label className="block text-sm font-medium mb-2">
            Print Density: {printDensity} (0x
            {printDensity.toString(16).toUpperCase().padStart(2, '0')})
          </label>
          <Slider
            value={[printDensity]}
            onValueChange={(value) => setPrintDensity(value[0])}
            min={0}
            max={127}
            step={1}
            className="mb-2"
            disabled={isPrinting}
          />
          <div className="flex justify-between text-xs text-muted-foreground">
            <span>Lighter (0)</span>
            <span>Normal (64)</span>
            <span>Darker (127)</span>
          </div>
        </div>

        <div className="w-full border rounded-lg p-20">
          <p className="text-sm text-muted-foreground mb-4 text-center">
            Upload any image - it will be converted to Game Boy format
          </p>

          <input
            ref={fileInputRef}
            type="file"
            accept="image/*"
            onChange={handleFileSelect}
            className="hidden"
          />

          <div className="flex flex-col items-center gap-4">
            {selectedImage && (
              <div className="relative border rounded p-2">
                <img
                  src={selectedImage}
                  alt="Selected"
                  className="max-w-full max-h-64 object-contain"
                />
              </div>
            )}

            <div className="flex gap-2">
              <Button
                type="button"
                variant="outline"
                onClick={() => fileInputRef.current?.click()}
                disabled={isPrinting}
                className="cursor-pointer"
              >
                <Upload className="mr-2 h-4 w-4" />
                Choose Image
              </Button>

              {selectedImage && (
                <Button
                  type="button"
                  onClick={handlePrintCustomImage}
                  disabled={isPrinting || !imageFile}
                  className="cursor-pointer"
                >
                  {isPrinting ? 'Printing...' : 'Print Image'}
                </Button>
              )}
            </div>
          </div>
        </div>

        <div className="w-full">
          <p className="text-sm text-muted-foreground mb-4 text-center">
            Or enter text to print
          </p>

          <div className="flex flex-col gap-4">
            <div className="flex items-baseline flex-wrap gap-4 mb-2">
              <div>
                <label
                  htmlFor="font-size-input"
                  className="block text-sm font-medium mb-2"
                >
                  Font Size
                </label>
                <InputGroup>
                  <InputGroupInput
                    type="number"
                    id="font-size-input"
                    name="fontSize"
                    value={fontSize}
                    onChange={(e) => {
                      const value = parseInt(e.target.value);
                      if (!isNaN(value) && value >= 8 && value <= 24) {
                        setFontSize(value);
                      }
                    }}
                    min={8}
                    max={24}
                    disabled={isPrinting}
                    className="text-center [appearance:textfield] [&::-webkit-outer-spin-button]:appearance-none [&::-webkit-inner-spin-button]:appearance-none"
                  />
                  <InputGroupButton
                    onClick={() => setFontSize(Math.max(8, fontSize - 1))}
                    disabled={isPrinting || fontSize <= 8}
                    size="sm"
                  >
                    −
                  </InputGroupButton>
                  <InputGroupButton
                    onClick={() => setFontSize(Math.min(24, fontSize + 1))}
                    disabled={isPrinting || fontSize >= 24}
                    size="sm"
                  >
                    +
                  </InputGroupButton>
                </InputGroup>
              </div>

              <div>
                <label className="block text-sm font-medium mb-2">
                  Text Alignment
                </label>
                <ButtonGroup id="text-align-group">
                  <Button
                    type="button"
                    variant={textAlign === 'left' ? 'default' : 'outline'}
                    size="sm"
                    onClick={() => setTextAlign('left')}
                    disabled={isPrinting}
                    className={
                      textAlign === 'left' ? 'border border-transparent' : ''
                    }
                  >
                    <TextAlignStartIcon></TextAlignStartIcon>
                  </Button>
                  <Button
                    type="button"
                    variant={textAlign === 'center' ? 'default' : 'outline'}
                    size="sm"
                    onClick={() => setTextAlign('center')}
                    disabled={isPrinting}
                    className={
                      textAlign === 'center' ? 'border border-transparent' : ''
                    }
                  >
                    <TextAlignCenterIcon></TextAlignCenterIcon>
                  </Button>
                  <Button
                    type="button"
                    variant={textAlign === 'right' ? 'default' : 'outline'}
                    size="sm"
                    onClick={() => setTextAlign('right')}
                    disabled={isPrinting}
                    className={
                      textAlign === 'right' ? 'border border-transparent' : ''
                    }
                  >
                    <TextAlignEndIcon></TextAlignEndIcon>
                  </Button>
                  <Button
                    type="button"
                    variant={textAlign === 'justify' ? 'default' : 'outline'}
                    size="sm"
                    onClick={() => setTextAlign('justify')}
                    disabled={isPrinting}
                    className={
                      textAlign === 'justify' ? 'border border-transparent' : ''
                    }
                  >
                    <TextAlignJustifyIcon></TextAlignJustifyIcon>
                  </Button>
                </ButtonGroup>
              </div>

              <div>
                <label className="block text-sm font-medium mb-2">
                  Word Wrap
                </label>
                <ButtonGroup>
                  <Button
                    type="button"
                    variant={wordWrap ? 'default' : 'outline'}
                    size="sm"
                    onClick={() => setWordWrap(true)}
                    disabled={isPrinting}
                    className={wordWrap ? 'border border-transparent' : ''}
                  >
                    Wrap
                  </Button>
                  <Button
                    type="button"
                    variant={!wordWrap ? 'default' : 'outline'}
                    size="sm"
                    onClick={() => setWordWrap(false)}
                    disabled={isPrinting}
                    className={!wordWrap ? 'border border-transparent' : ''}
                  >
                    Split
                  </Button>
                </ButtonGroup>
              </div>
            </div>

            <InputGroup>
              <InputGroupTextarea
                id="text-input"
                name="text"
                value={textInput}
                onChange={(e) => setTextInput(e.target.value)}
                placeholder="Type your text here..."
                disabled={isPrinting}
              />
              <InputGroupAddon align="block-end">
                <InputGroupButton
                  variant="default"
                  size="sm"
                  onClick={handlePrintText}
                  disabled={isPrinting || !textInput.trim()}
                  className="ml-auto cursor-pointer"
                >
                  {isPrinting ? 'Printing...' : 'Print'}
                </InputGroupButton>
              </InputGroupAddon>
            </InputGroup>
          </div>
        </div>

        <div className="w-full border-t pt-6">
          <p className="text-sm text-center text-muted-foreground mb-4">
            Or test your printer connection with a test image
          </p>
          <div className="flex justify-center">
            <Button
              type="button"
              size="lg"
              variant="outline"
              className="cursor-pointer"
              onClick={handlePrintTestBanner}
              disabled={isPrinting}
            >
              {isPrinting ? 'Printing...' : 'Print Test Image'}
            </Button>
          </div>
        </div>
      </div>
    </div>
  );
}
