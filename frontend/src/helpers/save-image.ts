import { downloadPng } from 'pgmts/browser';
import type { PngResult } from 'pgmts';

function padZero(n: number): string {
  return n.toString().padStart(2, '0');
}

function generateImageName(): string {
  const now = new Date();
  const year = now.getFullYear();
  const month = padZero(now.getMonth() + 1);
  const day = padZero(now.getDate());
  const hours = padZero(now.getHours());
  const minutes = padZero(now.getMinutes());
  const seconds = padZero(now.getSeconds());
  const ms = now.getMilliseconds().toString().padStart(3, '0');

  return `image_${year}${month}${day}_${hours}${minutes}${seconds}_${ms}.png`;
}

export function saveImage(pngResult: PngResult): void {
  const filename = generateImageName();
  downloadPng(pngResult, filename);
}
