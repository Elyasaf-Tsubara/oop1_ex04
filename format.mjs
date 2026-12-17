export const symbols = ' /!D#@+';
export function decodeBoard(text) {
  const lines = text.replace(/^\uFEFF/, '').replace(/\r\n/g, '\n').split('\n');
  const header = lines.shift()?.trim().match(/^(\d+)\s+(\d+)$/);
  if (!header) throw Error('בשורה הראשונה צריכות להופיע מידות הלוח.');
  const rows = Number(header[1]), cols = Number(header[2]);
  if (rows < 1 || rows > 100 || cols < 1 || cols > 100)
    throw Error('מידות הלוח צריכות להיות בין 1 ל־100.');
  if (lines.length === rows + 1 && lines.at(-1) === '') lines.pop();
  if (lines.length !== rows || lines.some(line => line.length !== cols))
    throw Error('מספר השורות או רוחב השורות אינם תואמים למידות.');
  const cells = lines.join('').split('');
  if (cells.some(cell => !symbols.includes(cell)) ||
      cells.filter(cell => cell === '/').length > 1)
    throw Error('בלוח יש תו לא מוכר או יותר משחקן אחד.');
  return {rows, cols, cells};
}
export function encodeBoard({rows, cols, cells}) {
  const lines = Array.from({length: rows}, (_, y) =>
    cells.slice(y * cols, (y + 1) * cols).join(''));
  return [rows + ' ' + cols, ...lines].join('\n') + '\n';
}
