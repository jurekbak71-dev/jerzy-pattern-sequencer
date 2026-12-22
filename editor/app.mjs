import {History, freshProject, makeUnique, newPattern, nextId, place, readProject} from './project.mjs';
import {Transport} from './transport.mjs';
import {exportMpcPattern} from './mpc-export.mjs';

const $ = id => document.getElementById(id);
const canvas = $('canvas');
const ctx = canvas.getContext('2d');
const velocityLane = $('velocity-lane');
const velocityCtx = velocityLane.getContext('2d');
let velocityDrag;
const ruler = 30;
const gutter = 92;
const pitchNames = ['C', 'C♯', 'D', 'D♯', 'E', 'F', 'F♯', 'G', 'G♯', 'A', 'A♯', 'B'];
const clamp = (x, min, max) => Math.min(Math.max(x, min), max);

let history = new History(freshProject());
let patternId = history.project.patterns[0].id;
let selectedId;
let mode = 'piano';
let cursor = 0;
let drag;
let lastTap;
let midi;

const current = () => history.project.patterns.find(p => p.id === patternId) ?? history.project.patterns[0];
const entries = () => mode === 'piano' ? current().notes : history.project.clips;
const selected = () => entries().find(item => item.id === selectedId);
const config = () => ({
  dx: Number($('zoom-x').value), dy: Number($('zoom-y').value),
  x: Number($('scroll-x').value), y: Number($('scroll-y').value)
});
const message = text => { $('message').textContent = text; };
const transport = new Transport(() => ['port-a', 'port-b'].map(id => midi?.outputs.get($(id).value)));

function transact(action) {
  try {
    transport.stop();
    history.edit(action);
    refresh();
    return true;
  } catch (error) {
    message(error.message);
    return false;
  }
}

function trackRow(item, view) {
  return mode === 'piano' ? view.y - item.pitch : item.lane - view.y;
}

function rect(item, view) {
  return {x: gutter + (item.start - view.x) * view.dx, y: ruler + trackRow(item, view) * view.dy,
    w: item.length * view.dx - 3, h: view.dy - 4};
}

function paint() {
  const box = canvas.getBoundingClientRect();
  const scale = window.devicePixelRatio || 1;
  const w = box.width;
  const h = box.height;
  const width = Math.round(w * scale);
  const height = Math.round(h * scale);
  if (canvas.width !== width || canvas.height !== height) {
    canvas.width = width;
    canvas.height = height;
  }
  ctx.setTransform(scale, 0, 0, scale, 0, 0);
  ctx.fillStyle = '#11171b';
  ctx.fillRect(0, 0, w, h);
  ctx.font = '12px system-ui';
  ctx.textBaseline = 'middle';
  const view = config();
  const rows = Math.ceil((h - ruler) / view.dy);
  const columns = Math.ceil((w - gutter) / view.dx);
  const pattern = current();
  ctx.save();
  ctx.beginPath();
  ctx.rect(gutter, ruler, Math.max(w - gutter, 0), Math.max(h - ruler, 0));
  ctx.clip();
  for (let row = 0; row < rows; row++) {
    const pitch = view.y - row;
    const black = pitch >= 0 && pitchNames[pitch % 12].includes('♯');
    ctx.fillStyle = mode === 'piano' ? (black ? '#151d23' : '#1c262b') : (row % 2 ? '#202930' : '#192227');
    ctx.fillRect(gutter, ruler + row * view.dy, w - gutter, view.dy - 1);
  }
  if (mode === 'piano') {
    ctx.fillStyle = '#101417a8';
    const end = gutter + (pattern.length - view.x) * view.dx;
    ctx.fillRect(end, ruler, w - end, h - ruler);
  }
  for (let col = 0; col <= columns; col++) {
    const strong = (view.x + col) % 4 === 0;
    ctx.fillStyle = strong ? '#46565d' : '#303b40';
    ctx.fillRect(gutter + col * view.dx, ruler, 1, h - ruler);
  }

  for (const item of entries()) {
    const actual = drag?.item?.id === item.id && drag.preview ? drag.preview : item;
    const {x, y, w: itemWidth, h: itemHeight} = rect(actual, view);
    if (x + itemWidth < gutter || x > w || y + itemHeight < ruler || y > h) continue;
    const source = mode === 'piano' ? pattern : history.project.patterns.find(p => p.id === item.pattern);
    const color = source.color;
    ctx.fillStyle = color;
    ctx.globalAlpha = item.id === selectedId ? 1 : mode === 'piano' ? 0.45 + item.velocity / 240 : 0.75;
    ctx.fillRect(x + 2, y + 2, itemWidth, itemHeight);
    ctx.globalAlpha = 1;
    ctx.fillStyle = '#102623';
    const label = mode === 'piano' ? (pattern.drumMap[actual.pitch] ?? pitchName(actual.pitch)) : source.name;
    ctx.fillText(label, x + 7, y + itemHeight / 2 + 2, Math.max(1, itemWidth - 16));
    ctx.fillRect(x + itemWidth - 3, y + 6, 2, Math.max(1, itemHeight - 8));
  }

  const playhead = transport.position ?? cursor;
  const px = gutter + (playhead - view.x) * view.dx;
  ctx.fillStyle = '#fcdd93';
  ctx.fillRect(px, ruler, transport.position === null ? 1 : 2, h - ruler);
  ctx.restore();

  ctx.fillStyle = '#1c252a';
  ctx.fillRect(0, 0, w, ruler - 1);
  ctx.fillStyle = '#95a8ad';
  ctx.fillText(mode === 'piano' ? 'Nuta' : 'Ścieżka', 12, 15);
  for (let col = 0; col < columns; col++) {
    const step = view.x + col;
    if (step % 4 !== 0) continue;
    ctx.fillStyle = step % 16 === 0 ? '#f0f3f0' : '#9babb0';
    ctx.fillText(step % 16 === 0 ? String(step / 16 + 1) : `${Math.floor(step / 16) + 1}.${step % 16 / 4 + 1}`,
      gutter + col * view.dx + 5, 15);
  }
  for (let row = 0; row < rows; row++) {
    const pitch = view.y - row;
    const lane = view.y + row;
    const drum = pattern.drumMap[pitch];
    const label = mode === 'piano' ? (pitch >= 0 ? (drum ?? pitchName(pitch)) : '') : lane < 16 ? `Ścieżka ${lane + 1}` : '';
    ctx.fillStyle = mode === 'piano' && label.includes('♯') ? '#172026' : '#29363c';
    ctx.fillRect(0, ruler + row * view.dy, gutter - 1, view.dy - 1);
    ctx.fillStyle = drum && mode === 'piano' ? pattern.color : '#d6e0e0';
    ctx.fillText(label, 10, ruler + (row + 0.5) * view.dy, gutter - 18);
  }
  paintVelocity(view);
}

function paintVelocity(view) {
  if (mode !== 'piano') return;
  const {width, height} = velocityLane.getBoundingClientRect();
  const scale = window.devicePixelRatio || 1;
  const w = Math.round(width * scale);
  const h = Math.round(height * scale);
  if (velocityLane.width !== w || velocityLane.height !== h) {
    velocityLane.width = w;
    velocityLane.height = h;
  }
  velocityCtx.setTransform(scale, 0, 0, scale, 0, 0);
  velocityCtx.fillStyle = '#192227';
  velocityCtx.fillRect(0, 0, width, height);
  velocityCtx.fillStyle = '#95a8ad';
  velocityCtx.font = '12px system-ui';
  velocityCtx.fillText('Velocity', 12, 24);
  for (const note of current().notes) {
    const x = gutter + (note.start - view.x) * view.dx;
    if (x < gutter || x >= width) continue;
    const value = velocityDrag?.id === note.id ? velocityDrag.value : note.velocity;
    const bar = value / 127 * (height - 8);
    velocityCtx.fillStyle = note.id === selectedId ? '#fbd78c' : current().color;
    velocityCtx.fillRect(x + 2, height - bar, Math.min(12, view.dx - 3), bar);
  }
}

function changeVelocity(event) {
  const box = velocityLane.getBoundingClientRect();
  velocityDrag.value = clamp(Math.round((box.bottom - event.clientY) / (box.height - 8) * 127), 1, 127);
  $('velocity').value = velocityDrag.value;
  paint();
}

velocityLane.onpointerdown = event => {
  const view = config();
  const x = event.clientX - velocityLane.getBoundingClientRect().left;
  if (x < gutter) return;
  const step = Math.floor((x - gutter) / view.dx) + view.x;
  const note = selected()?.start === step ? selected() : current().notes.find(note => note.start === step);
  if (!note) return;
  selectedId = note.id;
  velocityDrag = {id: note.id, value: note.velocity};
  velocityLane.setPointerCapture(event.pointerId);
  updateSelection();
  changeVelocity(event);
};
velocityLane.onpointermove = event => { if (velocityDrag) changeVelocity(event); };
velocityLane.onpointercancel = () => { velocityDrag = undefined; updateSelection(); paint(); };
velocityLane.onpointerup = () => {
  if (!velocityDrag) return;
  const {id, value} = velocityDrag;
  velocityDrag = undefined;
  transact(song => { song.patterns.find(p => p.id === patternId).notes.find(n => n.id === id).velocity = value; });
};

function pitchName(pitch) {
  return pitchNames[pitch % 12] + (Math.floor(pitch / 12) - 1);
}

function refresh() {
  const pattern = current();
  patternId = pattern.id;
  const buttons = history.project.patterns.map(p => {
    const button = document.createElement('button');
    button.textContent = p.name;
    button.style.setProperty('--clip-color', p.color);
    button.setAttribute('aria-pressed', String(p.id === patternId));
    button.onclick = () => {
      patternId = p.id;
      selectedId = undefined;
      transport.stop();
      refresh();
    };
    return button;
  });
  $('patterns').replaceChildren(...buttons);
  for (const field of ['name', 'length', 'color', 'channel', 'port']) $(field).value = pattern[field];
  $('bpm').value = history.project.bpm;
  $('piano').setAttribute('aria-pressed', String(mode === 'piano'));
  $('playlist').setAttribute('aria-pressed', String(mode === 'playlist'));
  $('scroll-x').max = mode === 'piano' ? Math.max(0, pattern.length - 1) : 4095;
  $('scroll-y').max = mode === 'piano' ? 127 : 15;
  updateSelection();
  paint();
}

function updateSelection() {
  const item = selected();
  $('unique').disabled = mode !== 'playlist' || !item;
  $('mpc-export').disabled = mode === 'playlist' && !item;
  $('copy').disabled = !item;
  $('delete').disabled = !item;
  $('vel-label').hidden = mode !== 'piano';
  velocityLane.hidden = mode !== 'piano';
  if (item && mode === 'piano') $('velocity').value = item.velocity;
}

function switchMode(next) {
  if (next === mode) return;
  transport.stop();
  mode = next;
  selectedId = undefined;
  cursor = 0;
  $('scroll-x').value = 0;
  $('scroll-y').max = mode === 'piano' ? 127 : 15;
  $('scroll-y').value = mode === 'piano' ? 49 : 0;
  message(mode === 'piano' ? 'Dotknij siatki, aby dodać nutę.' :
    'Dotknij siatki, aby wstawić pattern. Dotknij klipu dwukrotnie, aby go edytować.');
  refresh();
}

function point(event) {
  const box = canvas.getBoundingClientRect();
  return {x: event.clientX - box.left, y: event.clientY - box.top};
}

canvas.onpointerdown = event => {
  if (event.button !== 0 || drag) return;
  const pos = point(event);
  const view = config();
  if (pos.x < gutter) return;
  if (pos.y < ruler) {
    transport.stop();
    cursor = Math.floor(view.x + (pos.x - gutter) / view.dx);
    paint();
    return;
  }
  const item = entries().slice().reverse().find(item => {
    const r = rect(item, view);
    return pos.x >= r.x && pos.x <= r.x + r.w + 2 && pos.y >= r.y && pos.y <= r.y + r.h + 2;
  });
  const col = Math.floor(view.x + (pos.x - gutter) / view.dx);
  const row = Math.floor((pos.y - ruler) / view.dy);
  const pitch = view.y - row;
  const lane = view.y + row;
  if (item) {
    selectedId = item.id;
    const size = rect(item, view);
    drag = {pos, view, item, resize: pos.x >= size.x + size.w - 10};
    canvas.setPointerCapture(event.pointerId);
    updateSelection();
    paint();
  } else if (mode === 'piano' && col < current().length && pitch >= 0) {
    transact(song => {
      selectedId = nextId(song);
      song.patterns.find(p => p.id === patternId).notes.push({
        id: selectedId, start: col, pitch, length: 1, velocity: Number($('velocity').value)
      });
    });
  } else if (mode === 'playlist' && lane < 16) {
    transact(song => { selectedId = place(song, patternId, col, lane).id; });
  }
};

canvas.onpointermove = event => {
  if (!drag) return;
  const pos = point(event);
  const {item, view} = drag;
  const steps = Math.round((pos.x - drag.pos.x) / view.dx);
  const rows = Math.round((pos.y - drag.pos.y) / view.dy);
  const limit = mode === 'piano' ? current().length : 4096;
  if (!steps && !rows) {
    drag.preview = undefined;
  } else if (drag.resize) {
    drag.preview = {...item, length: clamp(item.length + steps, 1, limit - item.start)};
  } else {
    drag.preview = {...item, start: clamp(item.start + steps, 0, limit - item.length)};
    if (mode === 'piano') drag.preview.pitch = clamp(item.pitch - rows, 0, 127);
    else drag.preview.lane = clamp(item.lane + rows, 0, 15);
  }
  paint();
};

canvas.onpointercancel = () => { drag = undefined; paint(); };
canvas.onpointerup = () => {
  if (!drag) return;
  const {item, preview} = drag;
  drag = undefined;
  if (preview) {
    lastTap = undefined;
    transact(song => {
      const list = mode === 'piano' ? song.patterns.find(p => p.id === patternId).notes : song.clips;
      Object.assign(list.find(n => n.id === item.id), preview);
    });
  } else {
    const now = performance.now();
    if (mode === 'playlist' && lastTap?.id === item.id && now - lastTap.time < 400) {
      patternId = item.pattern;
      switchMode('piano');
      lastTap = undefined;
    } else {
      lastTap = {id: item.id, time: now};
    }
  }
};
canvas.onwheel = event => {
  event.preventDefault();
  const input = $(event.shiftKey || Math.abs(event.deltaX) > Math.abs(event.deltaY) ? 'scroll-x' : 'scroll-y');
  const direction = Math.sign(event.deltaX || event.deltaY);
  input.value = clamp(Number(input.value) + direction * (input.id === 'scroll-y' && mode === 'piano' ? -3 : 3),
    Number(input.min), Number(input.max));
  paint();
};

$('piano').onclick = () => switchMode('piano');
$('playlist').onclick = () => switchMode('playlist');
$('new').onclick = () => transact(song => { patternId = newPattern(song).id; selectedId = undefined; });
$('undo').onclick = () => { transport.stop(); history.undo(); refresh(); };
$('redo').onclick = () => { transport.stop(); history.redo(); refresh(); };
$('copy').onclick = () => {
  const item = selected();
  if (!item) return;
  transact(song => {
    const duplicate = {...item, id: nextId(song), start: item.start + item.length};
    const list = mode === 'piano' ? song.patterns.find(p => p.id === patternId).notes : song.clips;
    list.push(duplicate);
    selectedId = duplicate.id;
  });
};
$('unique').onclick = () => {
  if (mode === 'playlist' && selected()) transact(song => { patternId = makeUnique(song, selectedId).id; });
};
$('delete').onclick = () => {
  if (!selected()) return;
  transact(song => {
    if (mode === 'piano') {
      const p = song.patterns.find(p => p.id === patternId);
      p.notes = p.notes.filter(n => n.id !== selectedId);
    } else song.clips = song.clips.filter(c => c.id !== selectedId);
    selectedId = undefined;
  });
};
$('drum').onclick = () => {
  const note = prompt('Numer nuty MIDI (0–127)', selected()?.pitch ?? 36);
  if (note === null || !/^\d+$/.test(note) || Number(note) > 127) return;
  const key = String(Number(note));
  const name = prompt('Nazwa instrumentu. Pusta nazwa usuwa przypisanie.', current().drumMap[key] ?? '');
  if (name === null) return;
  transact(song => {
    const map = song.patterns.find(p => p.id === patternId).drumMap;
    if (name.trim()) map[key] = name.trim().slice(0, 32);
    else delete map[key];
  });
};
for (const id of ['name', 'length', 'color', 'channel', 'port']) {
  $(id).onchange = () => {
    const value = ['length', 'channel', 'port'].includes(id) ? Number($(id).value) : $(id).value.trim();
    const ok = transact(song => { song.patterns.find(p => p.id === patternId)[id] = value; });
    if (!ok) refresh();
  };
}
$('velocity').onchange = () => {
  if (mode === 'piano' && selected()) transact(song => {
    song.patterns.find(p => p.id === patternId).notes.find(n => n.id === selectedId).velocity = Number($('velocity').value);
  });
};
$('bpm').onchange = () => {
  if (!transact(song => { song.bpm = Number($('bpm').value); })) refresh();
};
for (const id of ['zoom-x', 'zoom-y', 'scroll-x', 'scroll-y']) $(id).oninput = paint;
$('play').onclick = () => transport.start(history.project, mode === 'piano' ? patternId : undefined, cursor, performance.now());
$('stop').onclick = () => { transport.stop(); paint(); };

$('save').onclick = () => {
  const link = document.createElement('a');
  const url = URL.createObjectURL(new Blob([JSON.stringify(history.project, null, 2)], {type: 'application/json'}));
  link.href = url;
  link.download = 'jerzy-project.json';
  link.click();
  setTimeout(() => URL.revokeObjectURL(url), 1000);
};
$('mpc-export').onclick = () => {
  try {
    const selection = mode === 'piano' ? {kind: 'pattern', id: current().id} : {kind: 'lane', lane: selected()?.lane};
    const result = exportMpcPattern(history.project, selection);
    const link = document.createElement('a');
    const url = URL.createObjectURL(new Blob([result.content], {type: 'application/json'}));
    link.href = url;
    link.download = result.filename;
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
    message(`Eksport MPC: ${result.notes} nut, ${result.bars} taktów (4/4). Wczytaj do pustej ścieżki MPC.`);
  } catch (error) { message(error.message); }
};
$('open').onclick = () => $('file').click();
$('file').onchange = async () => {
  const [file] = $('file').files;
  if (!file) return;
  try {
    if (file.size > 2_000_000) throw Error('Plik projektu jest za duży.');
    const project = readProject(await file.text());
    transport.stop();
    history = new History(project);
    patternId = project.patterns[0].id;
    selectedId = undefined;
    cursor = 0;
    refresh();
    message('Projekt otwarty.');
  } catch (error) { message(error.message); }
  $('file').value = '';
};

function listMidi() {
  transport.stop();
  for (const [index, id] of ['port-a', 'port-b'].entries()) {
    const select = $(id);
    const previous = select.value;
    select.replaceChildren(new Option(`${index === 0 ? 'A' : 'B'} · brak`, ''), ...Array.from(midi.outputs.values(),
      output => new Option(output.name ?? output.id, output.id)));
    if (Array.from(select.options).some(option => option.value === previous)) select.value = previous;
  }
}
$('midi').onclick = async () => {
  try {
    if (!navigator.requestMIDIAccess) throw Error('Web MIDI jest niedostępne w tej przeglądarce.');
    midi = await navigator.requestMIDIAccess();
    midi.onstatechange = listMidi;
    listMidi();
    message(midi.outputs.size ? 'Wybierz urządzenia MIDI dla portów A i B.' : 'Brak dostępnych wyjść MIDI.');
  } catch (error) { message(error.message); }
};
for (const id of ['port-a', 'port-b']) $(id).onchange = () => transport.stop();
document.addEventListener('visibilitychange', () => { if (document.hidden) transport.stop(); });
window.addEventListener('pagehide', () => transport.stop());
new ResizeObserver(paint).observe(canvas);
function frame(now) {
  if (transport.position !== null) {
    try { transport.tick(now); } catch (error) { transport.stop(); message(error.message); }
    paint();
  }
  requestAnimationFrame(frame);
}
$('scroll-y').value = 49;
refresh();
requestAnimationFrame(frame);
