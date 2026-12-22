import test from 'node:test';
import assert from 'node:assert/strict';
import {History, freshProject, makeUnique, readProject, occurrences} from '../editor/project.mjs';

test('copies on the arrangement share notes until Make Unique', () => {
  const song = freshProject();
  song.clips.push({...song.clips[0], id: 100, start: 16});
  song.patterns[0].notes.push({id: 101, start: 0, length: 4, pitch: 36, velocity: 127});
  assert.equal(occurrences(song, 16, 20).find(n => n.pitch === 36).start, 16);
  makeUnique(song, 100);
  song.patterns[0].notes.at(-1).pitch = 39;
  assert.equal(occurrences(song, 16, 20).some(n => n.pitch === 39), false);
  assert.equal(occurrences(song, 16, 20).some(n => n.pitch === 36), true);
  assert.deepEqual(readProject(JSON.stringify(song)), song);
});

test('trim clips without mutating notes and repeat a pattern with a different length', () => {
  const song = freshProject();
  song.patterns[0].length = 12;
  song.patterns[0].notes = [{id: 5, start: 0, length: 10, pitch: 36, velocity: 127}];
  song.clips = [{...song.clips[0], length: 15}];
  assert.deepEqual(occurrences(song, 0, 15).map(n => [n.start, n.end]), [[0, 10], [12, 15]]);
  assert.equal(song.patterns[0].notes[0].length, 10);
});

test('transactions are reversible and malformed or dangling projects are rejected', () => {
  const history = new History(freshProject());
  history.edit(p => { p.bpm = 98; });
  assert.equal(history.project.bpm, 98);
  history.undo();
  assert.equal(history.project.bpm, 120);
  history.redo();
  assert.equal(history.project.bpm, 98);
  assert.throws(() => readProject('{'));
  assert.throws(() => readProject(JSON.stringify({...freshProject(), version: 2})));
  const invalid = freshProject();
  invalid.clips[0].pattern = 99;
  assert.throws(() => readProject(JSON.stringify(invalid)));
});

test('browser transport sends exact selected MIDI channel and releases notes on stop', async () => {
  const {Transport} = await import('../editor/transport.mjs');
  const sent = [];
  const output = {id: 'test', state: 'connected', send: bytes => sent.push(bytes)};
  const project = freshProject();
  const bass = project.patterns[1];
  bass.port = 1;
  const transport = new Transport(() => [undefined, output]);
  transport.start(project, bass.id, 0, 1000);
  transport.tick(1001);
  assert.deepEqual(sent, [[0x91, 36, 94]]);
  assert(transport.position > 0);
  transport.tick(1400);
  assert.deepEqual(sent, [[0x91, 36, 94], [0x81, 36, 0]]);
  transport.start(project, bass.id, 4, 2000);
  transport.tick(2001);
  transport.stop();
  assert.deepEqual(sent.slice(-2), [[0x91, 36, 94], [0x81, 36, 0]]);
  assert.equal(transport.position, null);
});

test('MPC export preserves exact tick positions, duration, pitch, and velocity without changing the project', async () => {
  const {exportMpcPattern} = await import('../editor/mpc-export.mjs');
  const song = freshProject();
  const original = JSON.stringify(song);
  const p = song.patterns[1];
  const result = exportMpcPattern(song, {kind: 'pattern', id: p.id});
  assert.match(result.content, /"length":9223372036854775807,/);
  const {events} = JSON.parse(result.content).pattern;
  assert.equal(result.notes, 4);
  assert.equal(result.bars, 1);
  assert.deepEqual(events.map(n => [n.type, n.time, n.len, n['1'], Math.round(n['2']*127)]),
    p.notes.map(n => [2050, n.start*240, n.length*240, n.pitch, n.velocity]));
  assert.equal(JSON.stringify(song), original);
});

test('MPC arrangement export keeps gaps, stretches/repeats clips and truncates notes at clip ends', async () => {
  const {exportMpcPattern} = await import('../editor/mpc-export.mjs');
  const song = freshProject();
  const p = song.patterns[0];
  p.length = 12;
  p.notes = [{id: 5, start: 0, length: 10, pitch: 36, velocity: 127}];
  song.clips[0].start = 16;
  song.clips[0].length = 15;
  const r = exportMpcPattern(song, {kind:'lane', lane:0});
  assert.equal(r.bars, 2);
  assert.deepEqual(JSON.parse(r.content).pattern.events.map(n => [n.time,n.len]), [[3840,2400],[6720,720]]);
  assert.equal(r.notes,2);
  song.clips[1].lane=0;
  assert.throws(() => exportMpcPattern(song, {kind:'lane', lane:0}), /różne trasy/);
  assert.throws(() => exportMpcPattern(song, {kind:'lane', lane:15}), /pusta/);
  p.notes=[];
  assert.throws(() => exportMpcPattern(song, {kind:'pattern', id:p.id}), /Brak nut/);
});
