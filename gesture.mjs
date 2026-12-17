export function swipeDirection(dx, dy, threshold = 23) {
  const x = Math.abs(dx), y = Math.abs(dy);
  if (Math.max(x, y) < threshold) return null;
  if (x >= y) return dx < 0 ? 2 : 3;
  return dy < 0 ? 0 : 1;
}
