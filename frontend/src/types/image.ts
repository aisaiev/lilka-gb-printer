import type { PngResult } from 'pgmts';

export type PrintedImage = {
  id: number;
  pngResult: PngResult;
  dataUrl: string;
};
