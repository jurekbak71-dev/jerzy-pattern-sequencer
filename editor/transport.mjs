import {occurrences} from './project.mjs';

export class Transport {
  #active = new Map();
  #origin = 0;
  #sentTo = 0;
  #song;
  #pattern;
  #end = 0;
  #initial = false;
  position = null;

  constructor(outputs) { this.outputs = outputs; }

  start(song, selected, position, now) {
    this.stop();
    this.#song = song;
    this.#pattern = selected;
    const pattern = song.patterns.find(p => p.id === selected);
    this.#end = pattern?.length ?? Math.max(0, ...song.clips.map(c => c.start + c.length));
    if (position >= this.#end) return;
    this.#sentTo = position;
    this.#origin = now - position * this.#stepMs;
    this.#initial = true;
    this.position = position;
  }

  get #stepMs() { return 15000 / this.#song.bpm; }

  tick(now) {
    if (this.position === null) return;
    const end = Math.min(this.#end, (now - this.#origin) / this.#stepMs);
    if (end < this.#sentTo) return;
    const events = [];
    for (const note of occurrences(this.#song, this.#sentTo - 0.00001, end + 0.00001, this.#pattern)) {
      if (note.end > this.#sentTo && note.end <= end) events.push({time: note.end, on: false, note});
      if ((note.start > this.#sentTo || (this.#initial && note.end > this.#sentTo)) && note.start <= end) {
        events.push({time: Math.max(note.start, this.#sentTo), on: true, note});
      }
    }
    events.sort((a, b) => a.time - b.time || Number(a.on) - Number(b.on));
    for (const {on, note} of events) this.#send(note, on);
    this.#initial = false;
    this.#sentTo = end;
    this.position = end;
    if (end >= this.#end) this.stop();
  }

  #send(note, on) {
    const port = this.outputs()[note.port];
    if (!port) return;
    const channel = note.channel - 1;
    const key = JSON.stringify([port.id, channel, note.pitch]);
    const current = this.#active.get(key);
    if (on) {
      if (current) { current.count++; return; }
      port.send([0x90 | channel, note.pitch, note.velocity]);
      this.#active.set(key, {port, channel, pitch: note.pitch, count: 1});
    } else if (current && --current.count === 0) {
      port.send([0x80 | channel, note.pitch, 0]);
      this.#active.delete(key);
    }
  }

  stop() {
    this.position = null;
    for (const {port, channel, pitch} of this.#active.values()) {
      if (port.state === 'connected') port.send([0x80 | channel, pitch, 0]);
    }
    this.#active.clear();
  }
}
