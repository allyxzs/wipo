import test from 'node:test';
import assert from 'node:assert/strict';
import {EMPTY,normalizePixels,togglePixel} from '../web/model.mjs';
test('pixel é endereçado por linha e coluna', () => {
  const edited = togglePixel(EMPTY, 1, 2);
  assert.equal(edited[10], '1');
  assert.equal(togglePixel(edited, 1, 2), EMPTY);
});
test('desenhos inválidos são rejeitados', () => {
  assert.throws(() => normalizePixels('101'), /64 pixels/);
  assert.throws(() => togglePixel(EMPTY, 8, 0), /fora da matriz/);
});
