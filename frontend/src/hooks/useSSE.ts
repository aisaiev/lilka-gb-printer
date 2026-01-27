import { useContext } from 'react';
import { SSEContext } from '@/contexts/sse-context';

export interface SSEHookReturn {
  eventSource: EventSource | null;
  isConnected: boolean;
  error: string | null;
}

/**
 * Shared SSE connection hook
 * Uses SSEContext to get the shared EventSource connection
 * Multiple components can use this hook to share the same connection
 */
export function useSSE(): SSEHookReturn {
  const context = useContext(SSEContext);
  if (!context) {
    throw new Error('useSSE must be used within SSEProvider');
  }
  return context;
}
