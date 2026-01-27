import { useEffect, useState } from 'react';
import type { ReactNode } from 'react';
import { SSEContext } from './sse-context';

export function SSEProvider({ children }: { children: ReactNode }) {
  const [eventSource, setEventSource] = useState<EventSource | null>(null);
  const [isConnected, setIsConnected] = useState(false);
  const [error, setError] = useState<string | null>(null);

  useEffect(() => {
    const es = new EventSource('/events');

    es.onopen = () => {
      console.log('%cSSE Connected', 'color: green; font-weight: bold');
      setEventSource(es);
      setIsConnected(true);
      setError(null);
    };

    es.onerror = (err) => {
      console.error('%cSSE Error', 'color: red; font-weight: bold', err);
      setIsConnected(false);
      setError('Connection to server lost');
    };

    return () => {
      es.close();
      setEventSource(null);
      setIsConnected(false);
    };
  }, []);

  return (
    <SSEContext.Provider value={{ eventSource, isConnected, error }}>
      {children}
    </SSEContext.Provider>
  );
}
