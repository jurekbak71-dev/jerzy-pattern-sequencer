const MAX_STEPS = 4096;
const MAX_PATTERNS = 256;
const MAX_CLIPS = 1024;
const MAX_NOTES = 4096;
const integer = (value, min, max) => Number.isInteger(value) && value >= min && value <= max;
const array = (value, max) => Array.isArray(value) && value.length <= max;
const text = (value, max) => typeof value === 'string' && value.length > 0 && value.length <= max;
const palette = ['#52d7b1', '#79a7ff', '#f7be76', '#ed95b1', '#b9a2ff'];

export function freshProject() {
  const song = {version: 1, bpm: 120, patterns: [], clips: []};
  const drums = newPattern(song, 'Perkusja');
  drums.drumMap = {36: 'Kick', 38: 'Snare', 42: 'Hi-Hat', 46: 'Open Hat'};
  for (const [start, pitch, velocity] of [[0, 36, 112], [4, 38, 101], [8, 36, 105], [12, 38, 108],
      [2, 42, 70], [6, 42, 78], [10, 42, 72], [14, 46, 90]]) {
    drums.notes.push({id: nextId(song), start, pitch, length: 1, velocity});
  }
  const bass = newPattern(song, 'Bas');
  bass.channel = 2;
  for (const [start, pitch, length] of [[0, 36, 3], [4, 36, 2], [7, 43, 2], [10, 39, 3]]) {
    bass.notes.push({id: nextId(song), start, pitch, length, velocity: 94});
  }
  place(song, drums.id, 0, 0);
  place(song, bass.id, 0, 1);
  return song;
}

export function nextId(song) {
  let max = 0;
  for (const pattern of song.patterns) {
    max = Math.max(max, pattern.id);
    for (const note of pattern.notes) max = Math.max(max, note.id);
  }
  for (const clip of song.clips) max = Math.max(max, clip.id);
  return max + 1;
}

export function newPattern(song, name = 'Nowy pattern') {
  if (song.patterns.length >= MAX_PATTERNS) throw Error('Osiągnięto limit patternów.');
  const result = {id: nextId(song), name, color: palette[song.patterns.length % palette.length],
    length: 16, port: 0, channel: 1, drumMap: {}, notes: []};
  song.patterns.push(result);
  return result;
}

export function place(song, id, start, lane) {
  const pattern = song.patterns.find(p => p.id === id);
  if (!pattern || song.clips.length >= MAX_CLIPS || start + pattern.length > MAX_STEPS) {
    throw Error('Blok wykracza poza granice projektu.');
  }
  const clip = {id: nextId(song), pattern: id, start, length: pattern.length, lane};
  song.clips.push(clip);
  return clip;
}

export function makeUnique(song, clipId) {
  const clip = song.clips.find(c => c.id === clipId);
  if (!clip) throw Error('Brak wybranego bloku.');
  const source = song.patterns.find(p => p.id === clip.pattern);
  const target = newPattern(song, source.name.slice(0, 48) + ' • kopia');
  const id = target.id;
  Object.assign(target, structuredClone(source), {id, name: target.name});
  let noteId = nextId(song);
  for (const note of target.notes) note.id = noteId++;
  clip.pattern = id;
  return target;
}

// Return occurrences intersecting a half-open range in sixteenth-note units.
export function occurrences(song, start, end, selectedPattern) {
  const patterns = new Map(song.patterns.map(p => [p.id, p]));
  const pattern = patterns.get(selectedPattern);
  const clips = pattern ? [{pattern: pattern.id, start: 0, length: pattern.length}] : song.clips;
  const output = [];
  for (const clip of clips) {
    const limit = clip.start + clip.length;
    if (clip.start >= end || limit <= start) continue;
    const source = patterns.get(clip.pattern);
    const first = Math.max(0, Math.floor((start - clip.start) / source.length) - 1);
    for (let base = clip.start + first * source.length; base < Math.min(end, limit); base += source.length) {
      for (const note of source.notes) {
        const on = base + note.start;
        const off = Math.min(on + note.length, limit);
        if (on < off && on < end && off > start) output.push({...note, start: on, end: off, port: source.port, channel: source.channel});
      }
    }
  }
  return output.sort((a, b) => a.start - b.start);
}

export function readProject(raw) {
  if (raw.length > 2_000_000) throw Error('Plik projektu jest za duży.');
  const song = JSON.parse(raw);
  if (song?.version !== 1 || !integer(song.bpm, 20, 300) ||
      !array(song.patterns, MAX_PATTERNS) || !song.patterns.length || !array(song.clips, MAX_CLIPS)) {
    throw Error('Nieobsługiwana wersja lub błędny nagłówek projektu.');
  }
  const ids = new Set();
  const patternIds = new Set();
  const unique = id => {
    if (!integer(id, 1, Number.MAX_SAFE_INTEGER - 1_000_000) || ids.has(id)) return false;
    ids.add(id);
    return true;
  };
  let noteCount = 0;
  for (const p of song.patterns) {
    if (!p || !unique(p.id) || !text(p.name, 64) || !/^#[0-9a-f]{6}$/i.test(p.color) ||
        !integer(p.length, 1, 256) || !integer(p.port, 0, 1) || !integer(p.channel, 1, 16) ||
        !p.drumMap || typeof p.drumMap !== 'object' || Array.isArray(p.drumMap) ||
        !Object.entries(p.drumMap).every(([key, name]) => /^(0|[1-9][0-9]*)$/.test(key) &&
          integer(Number(key), 0, 127) && text(name, 32)) || !array(p.notes, MAX_NOTES)) {
      throw Error('Błędne dane patternu.');
    }
    patternIds.add(p.id);
    noteCount += p.notes.length;
    if (noteCount > MAX_NOTES) throw Error('Osiągnięto limit nut.');
    for (const n of p.notes) {
      if (!n || !unique(n.id) || !integer(n.start, 0, p.length - 1) || !integer(n.length, 1, p.length - n.start) ||
          !integer(n.pitch, 0, 127) || !integer(n.velocity, 1, 127)) throw Error('Błędne dane nuty.');
    }
  }
  for (const c of song.clips) {
    if (!c || !unique(c.id) || !patternIds.has(c.pattern) || !integer(c.start, 0, MAX_STEPS - 1) ||
        !integer(c.length, 1, MAX_STEPS - c.start) || !integer(c.lane, 0, 15)) throw Error('Błędne dane bloku.');
  }
  return song;
}

export class History {
  #past = [];
  #future = [];
  constructor(project) { this.project = project; }

  edit(update) {
    const draft = structuredClone(this.project);
    update(draft);
    const validated = readProject(JSON.stringify(draft));
    if (JSON.stringify(this.project) === JSON.stringify(validated)) return;
    if (this.#past.length === 32) this.#past.shift();
    this.#past.push(this.project);
    this.#future = [];
    this.project = validated;
  }

  undo() {
    if (!this.#past.length) return;
    this.#future.push(this.project);
    this.project = this.#past.pop();
  }

  redo() {
    if (!this.#future.length) return;
    this.#past.push(this.project);
    this.project = this.#future.pop();
  }
}
