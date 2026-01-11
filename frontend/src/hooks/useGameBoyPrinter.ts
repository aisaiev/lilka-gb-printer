import { useEffect, useState, useCallback } from 'react';
import type { PrintedImage } from '@/types/image';
import { readPgm, convertToPng } from 'pgmts/browser';
import { MESSAGES } from '@/constants/ui';

import type { PngResult } from 'pgmts';

async function convertBase64PgmToPng(base64Data: string): Promise<PngResult> {
  // Convert base64 to Uint8Array
  const binary = atob(base64Data);
  const buffer = new Uint8Array(binary.length);
  for (let i = 0; i < binary.length; i++) {
    buffer[i] = binary.charCodeAt(i);
  }

  // Parse PGM and convert to PNG using pgmts
  const pgmData = await readPgm(buffer);
  return await convertToPng(pgmData);
}

function pngResultToDataUrl(pngResult: PngResult): string {
  const pngBase64 = btoa(String.fromCharCode(...pngResult.data));
  return `data:image/png;base64,${pngBase64}`;
}

export function useGameBoyPrinter() {
  const [images, setImages] = useState<PrintedImage[]>([]);
  const [progress, setProgress] = useState(0);
  const [error, setError] = useState<string | null>(null);

  const handleImageEvent = useCallback(async (data: string): Promise<void> => {
    try {
      const pngResult = await convertBase64PgmToPng(data);
      const imgDataUrl = pngResultToDataUrl(pngResult);

      const newImage: PrintedImage = {
        id: Date.now(),
        pngResult,
        dataUrl: imgDataUrl,
      };

      setImages((prevImages) => [...prevImages, newImage]);
      console.log(
        `%c${MESSAGES.IMAGE_PROCESSED}`,
        'color: green; font-weight: bold',
      );
    } catch (err) {
      const errorMessage =
        err instanceof Error ? err.message : 'Failed to process image';
      setError(errorMessage);
      console.error(
        '%cImage processing error:',
        'color: red; font-weight: bold',
        err,
      );
    }
  }, []);

  useEffect(() => {
    const eventSource = new EventSource('/events');

    eventSource.onopen = () => {
      console.log(
        `%c${MESSAGES.SERVER_CONNECTED}`,
        'color: green; font-weight: bold',
      );
      setError(null);
    };

    eventSource.onerror = (event) => {
      console.error(
        `%c${MESSAGES.ERROR_EVENT_SOURCE}`,
        'color: red; font-weight: bold',
        event,
      );
      setError('Connection to Lilka lost');
    };

    eventSource.addEventListener('progress', (event: MessageEvent<string>) => {
      const progressValue = Number(event.data);
      if (!isNaN(progressValue)) {
        setProgress(progressValue);
      }
    });

    eventSource.addEventListener('image', (event: MessageEvent<string>) => {
      void handleImageEvent(event.data);
    });

    return () => {
      eventSource.close();
    };
  }, [handleImageEvent]);

  return { images, progress, error };
}
