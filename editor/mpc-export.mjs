import {readProject, occurrences} from './project.mjs';

// MPC stores note events in 960 pulses per quarter note. This editor uses
// sixteenth-note cells, so no rounding of positions or durations is required.
const TICKS_PER_STEP = 240;
const MAX_EXPORT_NOTES = 65536;

export function exportMpcPattern(song, selection) {
  const validated = readProject(JSON.stringify(song));
  let notes, steps, name;
  if (selection?.kind === 'pattern') {
    const pattern = validated.patterns.find(p => p.id === selection.id);
    if (!pattern) throw Error('Wybierz pattern.');
    steps = pattern.length;
    name = pattern.name;
    notes = pattern.notes.map(n => ({...n, end: n.start + n.length}));
  } else if (selection?.kind === 'lane') {
    const lane = selection.lane;
    if (!Number.isInteger(lane) || lane < 0 || lane > 15) throw Error('Wybierz ścieżkę Playlist.');
    const clips = validated.clips.filter(c => c.lane === lane);
    if (!clips.length) throw Error('Ta ścieżka Playlist jest pusta.');
    const patterns = new Map(validated.patterns.map(p => [p.id, p]));
    const routes = new Set(clips.map(c => {
      const p = patterns.get(c.pattern);
      return p.port + ':' + p.channel;
    }));
    if (routes.size !== 1) throw Error('Ścieżka zawiera różne trasy MIDI. Rozdziel je przed eksportem.');
    let estimate = 0;
    for (const clip of clips) {
      const p = patterns.get(clip.pattern);
      estimate += Math.ceil(clip.length / p.length) * p.notes.length;
      if (estimate > MAX_EXPORT_NOTES) throw Error('Za dużo nut na jednej ścieżce do eksportu.');
    }
    steps = Math.max(...clips.map(c => c.start + c.length));
    name = 'Playlist-' + (lane + 1);
    notes = occurrences({...validated, clips}, 0, steps);
  } else {
    throw Error('Wybierz pattern lub klip w Playlist.');
  }
  if (!notes.length) throw Error('Brak nut. Eksport pustego patternu zablokowany.');
  const events = notes.sort((a,b) => a.start-b.start || a.pitch-b.pitch || a.end-b.end).map(n => ({
    type: 2050,
    time: n.start * TICKS_PER_STEP,
    len: (n.end - n.start) * TICKS_PER_STEP,
    1: n.pitch,
    2: Math.fround(n.velocity / 127),
    3: 0,
    mod: 0,
    modVal: 0.5
  }));
  // The format uses a signed 64-bit length sentinel; a JS Number would round it.
  // Emit the exact integer as JSON text, not a quoted string.
  const content = '{"pattern":{"length":9223372036854775807,"events":' + JSON.stringify(events) + '}}\n';
  const safeName = name.replace(/[^\p{L}\p{N} _-]/gu, '_').trim() || 'Pattern';
  return {content, filename: 'Jerzy-' + safeName + '.mpcpattern', notes: events.length, bars: Math.ceil(steps / 16)};
}
