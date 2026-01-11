import './App.css';

import type { PrintedImage } from './types/image';
import { Progress } from '@/components/ui/progress';
import { Card, CardContent, CardFooter } from '@/components/ui/card';
import { Button } from '@/components/ui/button';
import { saveImage } from '@/helpers/save-image';
import { useGameBoyPrinter } from '@/hooks/useGameBoyPrinter';
import { UI_CONSTANTS, MESSAGES } from '@/constants/ui';

function App() {
  const { images, progress, error } = useGameBoyPrinter();
  const isImageLoading = progress > 0 && progress < 100;

  const maxWidth =
    UI_CONSTANTS.IMAGES_PER_ROW * UI_CONSTANTS.IMAGE_CARD_WIDTH +
    (UI_CONSTANTS.IMAGES_PER_ROW - 1) * UI_CONSTANTS.GAP_SIZE;

  const handleSaveAll = (): void => {
    images.forEach((img) => saveImage(img.pngResult));
  };

  const handleSaveImage = (img: PrintedImage): void => {
    saveImage(img.pngResult);
  };

  return (
    <div className="flex flex-col h-full">
      <header className="mb-6">
        <h1 className="text-center text-4xl font-bold">
          Lilka Game Boy Printer
        </h1>
      </header>
      <main className="grow flex flex-col justify-center items-center">
        {error && (
          <div className="mb-4 p-4 bg-red-100 dark:bg-red-900/30 text-red-800 dark:text-red-200 rounded-md">
            <p className="font-semibold">Error: {error}</p>
          </div>
        )}

        {!isImageLoading && !images.length && (
          <p className="text-2xl font-semibold text-center">
            {MESSAGES.WAITING}
          </p>
        )}

        {isImageLoading && (
          <div className="flex flex-col items-center">
            <Progress className="w-64 mb-4" value={progress} />
            <p>{MESSAGES.LOADING}</p>
          </div>
        )}

        {!isImageLoading && images.length > 1 && (
          <Button
            type="button"
            className="mb-4 cursor-pointer"
            onClick={handleSaveAll}
          >
            Save All ({images.length})
          </Button>
        )}

        {!isImageLoading && images.length > 0 && (
          <div
            className="flex flex-wrap gap-4 justify-center"
            style={{ maxWidth: `${maxWidth}px` }}
          >
            {images.map((img, index) => (
              <Card key={img.id}>
                <CardContent>
                  <img
                    src={img.dataUrl}
                    alt={`Game Boy Print ${index + 1}`}
                    loading="lazy"
                  />
                </CardContent>
                <CardFooter>
                  <Button
                    type="button"
                    className="w-full cursor-pointer"
                    onClick={() => handleSaveImage(img)}
                  >
                    Save
                  </Button>
                </CardFooter>
              </Card>
            ))}
          </div>
        )}
      </main>
    </div>
  );
}

export default App;
