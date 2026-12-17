import createEngine from './engine.mjs';
import {decodeBoard, encodeBoard} from './format.mjs';
import {swipeDirection} from './gesture.mjs';

const $ = id => document.getElementById(id);
const board = $('board'), viewport = $('viewport');
const samples = [
  '###########',
  '#/ D# D   #',
  '# # # ### #',
  '#   @  #  #',
  '### #D #! #',
  '#   #  +  #',
  '###########'
];
let level = decodeBoard('7 11\n' + samples.join('\n'));
let edited = false;
let engine, playing = false, tool = '#', pointer = null, last = null;
let outcome = 0, giftTimer, swipe;
const giftMessages = ['', 'קיבלתם 20 נקודות!', 'קיבלתם 50 נקודות!',
  'קיבלתם עוד חיים!', 'קיבלתם עוד שני חיים!',
  'איזה באסה, המתנה ריקה. לפחות הקופסה יפה!'];
const styles = {' ': 'empty', '/': 'digger', '!': 'monster', D: 'gem', '#': 'wall', '@': 'stone', '+': 'gift'};
const names = {' ': 'מחק', '/': 'דיגר', '!': 'מפלצת', D: 'יהלום', '#': 'קיר', '@': 'אבן', '+': 'מתנה'};
const keys = new Map([['ArrowUp',0], ['ArrowDown',1], ['ArrowLeft',2], ['ArrowRight',3], [' ',4]]);
const text = (id, value) => { $(id).textContent = value; };
const metric = code => engine._digger_metric(code);
const cellsFromGame = () => engine.ccall('digger_cells', 'string', [], []).split('');

function clearGift() {
  clearTimeout(giftTimer);
  $('gift-toast').hidden = true;
}
function showGift(code) {
  if (!giftMessages[code]) return;
  clearGift();
  const toast = $('gift-toast');
  toast.textContent = giftMessages[code];
  toast.dataset.reward = code;
  toast.hidden = false;
  giftTimer = setTimeout(clearGift, 2800);
}

function setMode(play) {
  clearGift();
  playing = play;
  $('play-side').hidden = !play; $('edit-side').hidden = play;
  $('restart').hidden = !play;
  $('play').setAttribute('aria-pressed', play);
  $('edit').setAttribute('aria-pressed', !play);
  board.classList.toggle('editing', !play);
  viewport.classList.toggle('play-touch', play);
  swipe = null;
  text('stage-label', play ? 'מצב משחק' : 'מצב עריכה');
  text('stage-title', edited ? 'השלב שלכם' : 'מכרה היהלומים');
}
function layout() {
  board.style.setProperty('--cols', level.cols);
  board.style.setProperty('--board-width', Math.max(140, Math.min(740, level.cols * 55)) + 'px');
  board.style.setProperty('--board-min', level.cols * (playing ? 10 : 22) + 'px');
  fitBoard();
  $('rows').value = level.rows; $('columns').value = level.cols;
  if (board.childElementCount !== level.cells.length) {
    const grid = document.createDocumentFragment();
    for (let i = 0; i < level.cells.length; ++i) {
      const tile = document.createElement('span');
      tile.dataset.cell = i; grid.append(tile);
    }
    board.replaceChildren(grid);
  }
}
function fitBoard() {
  const height = viewport.clientHeight - 16;
  if (height > 0) {
    const widthForHeight = Math.floor(height * level.cols / level.rows);
    board.style.setProperty('--height-fit', widthForHeight + 'px');
  }
}
new ResizeObserver(fitBoard).observe(viewport);

function render() {
  const cells = playing ? cellsFromGame() : level.cells;
  for (let i = 0; i < cells.length; ++i) {
    const name = 'tile ' + styles[cells[i]];
    const tile = board.children[i];
    if (tile.className !== name) tile.className = name;
  }
  if (!playing) return;
  ['score','lives','diamonds','stones'].forEach((id, n) => text(id, metric(n)));
  outcome = metric(4);
  for (const button of document.querySelectorAll('[data-move]')) button.disabled = outcome >= 2;
  text('notice', [
    'אספו את כל היהלומים והיזהרו מהמפלצות.',
    'מפלצת תפסה אותך. ירדו לך חיים.',
    'ניצחת! יהלומים שנאספו: ' + metric(5) + '.',
    'נגמרו החיים. אפשר ללחוץ ״מחדש״ או לחזור לעורך.'
  ][outcome]);
}
function start() {
  if (!engine) return;
  if (!engine.ccall('digger_start', 'number', ['number','number','string'],
                    [level.rows, level.cols, level.cells.join('')])) {
    edit('כדי לשחק, הניחו דיגר אחד על הלוח.');
    return;
  }
  setMode(true); layout(); render();
}
function edit(message) {
  setMode(false); layout(); render();
  text('notice', message || 'בחרו כלי ולחצו או גררו על הלוח.');
}
function choose(value) {
  tool = value;
  for (const b of $('tools').children) b.setAttribute('aria-pressed', b.dataset.tool === value);
}
function paint(index, value) {
  if (index < 0 || index >= level.cells.length) return;
  if (value === '/') {
    const old = level.cells.indexOf('/');
    if (old !== -1) level.cells[old] = ' ';
  }
  level.cells[index] = value;
  if (!edited) { edited = true; text('stage-title','השלב שלכם'); }
  text('notice','השינויים נשארים בלוח עד שסוגרים את הדף. אפשר לשמור לקובץ.');
}
function paintLine(from, to, value) {
  let x = from % level.cols, y = Math.floor(from / level.cols);
  const x1 = to % level.cols, y1 = Math.floor(to / level.cols);
  const dx = Math.abs(x1 - x), sx = Math.sign(x1 - x), dy = -Math.abs(y1 - y), sy = Math.sign(y1 - y);
  let err = dx + dy;
  for (;;) {
    paint(y * level.cols + x, value);
    if (x === x1 && y === y1) break;
    const twice = 2 * err;
    if (twice >= dy) { err += dy; x += sx; }
    if (twice <= dx) { err += dx; y += sy; }
  }
  render();
}
const indexAt = element => element?.closest('[data-cell]')?.parentElement === board ?
  Number(element.closest('[data-cell]').dataset.cell) : -1;

for (const symbol of ['/', '!', 'D', '#', '@', '+', ' ']) {
  const btn = document.createElement('button'), icon = document.createElement('span');
  btn.type='button'; btn.className='tool'; btn.dataset.tool=symbol;
  icon.className = 'sprite ' + (symbol === ' ' ? 'erase' : styles[symbol]);
  if (symbol === ' ') icon.textContent = '×';
  icon.setAttribute('aria-hidden','true');
  btn.append(icon, document.createTextNode(names[symbol]));
  btn.addEventListener('click', () => choose(symbol)); $('tools').append(btn);
}
choose('#');
function turn(direction) {
  if (!playing || outcome >= 2) return;
  engine._digger_turn(direction); render(); showGift(metric(6));
}
$('play').onclick = start; $('restart').onclick = start; $('edit').onclick = () => edit();
for (const b of document.querySelectorAll('[data-move]'))
  b.onclick = () => turn(Number(b.dataset.move));
window.addEventListener('keydown', event => {
  if (!playing || event.altKey || event.ctrlKey || event.metaKey) return;
  if (event.key === 'Escape') { event.preventDefault(); edit(); $('edit').focus(); return; }
  if (event.key === ' ' && event.target instanceof HTMLButtonElement) return;
  if (keys.has(event.key)) {
    event.preventDefault();
    if (!event.repeat) turn(keys.get(event.key));
  }
});
// One deliberate swipe means one turn, like one press on an arrow key.
viewport.addEventListener('pointerdown', e => {
  if (!playing || !e.isPrimary || !(e.pointerType === 'touch' ||
      e.pointerType === 'pen' || (e.pointerType === 'mouse' && e.button === 0))) return;
  swipe = {id:e.pointerId, x:e.clientX, y:e.clientY};
  viewport.setPointerCapture(e.pointerId);
});
viewport.addEventListener('pointerup', e => {
  if (swipe?.id !== e.pointerId) return;
  const move = swipeDirection(e.clientX - swipe.x, e.clientY - swipe.y);
  swipe = null;
  if (move !== null) turn(move);
});
for (const type of ['pointercancel','lostpointercapture'])
  viewport.addEventListener(type, e => {
    if (swipe?.id === e.pointerId) swipe = null;
  });

board.addEventListener('pointerdown', e => {
  if (playing || pointer || ![0,2].includes(e.button)) return;
  const index = indexAt(e.target);
  if (index < 0) return;
  e.preventDefault();
  pointer = {id:e.pointerId, tool:e.button === 2 ? ' ' : tool};
  last = index;
  board.setPointerCapture(e.pointerId);
  paintLine(index,index,pointer.tool);
});
board.addEventListener('pointermove', e => {
  if (e.pointerId !== pointer?.id) return;
  const index = indexAt(document.elementFromPoint(e.clientX,e.clientY));
  if (index < 0) {last = null; return;}
  if (last !== index) paintLine(last ?? index,index,pointer.tool);
  last = index;
});
for (const type of ['pointerup','pointercancel','lostpointercapture'])
  board.addEventListener(type,e => { if (e.pointerId === pointer?.id) {pointer=null;last=null;} });
board.addEventListener('contextmenu', e => {if (!playing) e.preventDefault();});
board.addEventListener('wheel', e => {
  if (playing || e.ctrlKey || !e.deltaY) return;
  e.preventDefault();
  const tools = ['/', '!', 'D', '#', '@', '+', ' '];
  choose(tools[(tools.indexOf(tool) + Math.sign(e.deltaY) + tools.length) % tools.length]);
},{passive:false});
$('dimensions').onsubmit = e => {
  e.preventDefault();
  const rows = Number($('rows').value), cols = Number($('columns').value);
  if (!Number.isInteger(rows) || !Number.isInteger(cols) || rows < 1 || rows > 100 || cols < 1 || cols > 100) return;
  level = {rows, cols, cells:Array(rows * cols).fill(' ')};
  edited = true; edit('נוצר לוח ריק. התחילו להניח פריטים.');
};
$('import').onclick = () => $('file').click();
$('file').onchange = async () => {
  const file = $('file').files[0]; if (!file) return;
  try {
    if (file.size > 40_000) throw Error('הקובץ גדול מדי עבור לוח אחד.');
    level = decodeBoard(await file.text()); edited = true; edit('הלוח נטען.');
  } catch(error) { text('notice',error.message); }
  finally {$('file').value='';}
};
$('export').onclick = () => {
  if (!level.cells.includes('/')) {text('notice','לפני השמירה צריך להוסיף דיגר ללוח.');return;}
  const url = URL.createObjectURL(new Blob([encodeBoard(level)],{type:'text/plain'}));
  const a = document.createElement('a'); a.href=url; a.download='Board.txt'; a.click();
  setTimeout(() => URL.revokeObjectURL(url),1000);
  text('notice','קובץ הלוח הורד.');
};
try {
  engine = await createEngine();
  $('play').disabled = $('edit').disabled = $('restart').disabled = false;
  start();
} catch (error) {
  text('notice','לא הצלחנו לטעון את המשחק. נסו לרענן את הדף.');
  console.error(error);
}
