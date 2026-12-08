export const SIZE = 8;
export function normalizePixels(value) {
  if (typeof value !== 'string' || !/^[01]{64}$/.test(value)) throw new Error('O desenho precisa ter exatamente 64 pixels.');
  return value;
}
export function togglePixel(pixels, row, col) {
  normalizePixels(pixels);
  if (!Number.isInteger(row) || !Number.isInteger(col) || row < 0 || row >= SIZE || col < 0 || col >= SIZE) throw new Error('Pixel fora da matriz.');
  const i = row * SIZE + col;
  return pixels.slice(0, i) + (pixels[i] === '1' ? '0' : '1') + pixels.slice(i + 1);
}
export const EMPTY = '0'.repeat(64);
