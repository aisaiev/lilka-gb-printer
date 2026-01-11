export const UI_CONSTANTS = {
  IMAGE_CARD_WIDTH: 210,
  IMAGES_PER_ROW: 4,
  GAP_SIZE: 16, // 1rem = 16px
  PROGRESS_BAR_WIDTH: 256, // w-64 = 16rem = 256px
} as const;

export const MESSAGES = {
  WAITING: 'Start printing on Game Boy',
  LOADING: 'Loading...',
  SERVER_CONNECTED: '✔ Lilka connected',
  IMAGE_PROCESSED: '✔ Image received and processed',
  ERROR_EVENT_SOURCE: '✖ EventSource failed:',
} as const;
