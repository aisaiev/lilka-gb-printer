import { useEffect, useState } from 'react';
import { useSSE } from './useSSE';

export interface PrintProgress {
  current: number;
  total: number;
  message: string;
  completed: boolean;
}

export interface UsePrintProgressReturn {
  printProgress: PrintProgress | null;
  isPrinting: boolean;
  setIsPrinting: (value: boolean) => void;
}

/**
 * Hook for listening to print progress events
 * Uses shared SSE connection and listens for "print-progress" events
 */
export function usePrintProgress(): UsePrintProgressReturn {
  const { eventSource } = useSSE();
  const [printProgress, setPrintProgress] = useState<PrintProgress | null>(
    null,
  );
  const [isPrinting, setIsPrinting] = useState(false);

  useEffect(() => {
    if (!eventSource) return;

    const handlePrintProgress = (event: MessageEvent<string>) => {
      try {
        const data: PrintProgress = JSON.parse(event.data);
        setPrintProgress(data);

        // Check for error messages
        if (data.message.startsWith('ERROR:')) {
          setIsPrinting(false);
          setTimeout(() => setPrintProgress(null), 100);
          return;
        }

        // Clear progress after completion and re-enable buttons
        if (data.completed) {
          setIsPrinting(false);
          setTimeout(() => setPrintProgress(null), 2000);
        }
      } catch (err) {
        console.error('Error parsing print progress event:', err);
      }
    };

    eventSource.addEventListener('print-progress', handlePrintProgress);

    return () => {
      eventSource.removeEventListener('print-progress', handlePrintProgress);
    };
  }, [eventSource]);

  return {
    printProgress,
    isPrinting,
    setIsPrinting,
  };
}
