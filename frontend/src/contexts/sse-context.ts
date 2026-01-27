import { createContext } from 'react';

export interface SSEContextType {
  eventSource: EventSource | null;
  isConnected: boolean;
  error: string | null;
}

export const SSEContext = createContext<SSEContextType | null>(null);
