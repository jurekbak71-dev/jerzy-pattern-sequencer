#include "song_engine.hpp"
#include <cassert>
#include <vector>
using namespace jerzy;
int main() {
    Song song;
    auto drum = song.createPattern("Drums", 16, 0, 0);
    auto bass = song.createPattern("Bass", 12, 1, 1);
    song.addNote(drum, 0, 4, 36, 110);
    song.addNote(drum, 4, 4, 38, 90);
    song.addNote(bass, 0, 10, 48, 100);
    song.addNote(bass, 10, 2, 43, 95);
    auto first = song.place(drum, 0, 32, 0);
    auto linked = song.place(drum, 32, 32, 0);
    song.place(bass, 4, 28, 1);
    assert(song.addNote(drum, 8, 2, 42, 70));
    auto occurrences = song.events(32, 44);
    assert(occurrences.size() >= 3);
    auto unique = song.makeUnique(linked);
    assert(unique != drum);
    assert(song.addNote(unique, 12, 2, 46, 80));
    assert(song.pattern(first).notes.size() == 3);
    assert(song.pattern(linked).notes.size() == 4);
    Song copy = song;
    assert(copy.pattern(linked).notes.size() == 4);
    std::vector<Message> out;
    SongScheduler sequencer;
    auto emit = [&](Message m) { out.push_back(m); };
    sequencer.process({true, 0, .1, 0, 0}, song, emit);
    assert(out.size() == 1 && out[0].data1 == 36);
    sequencer.process({true, .1, .2, 0, 0}, song, emit);
    assert(out.size() == 1);
    sequencer.process({false, .3, .1, 0, 0}, song, emit);
    assert(out.size() == 2 && out.back().status == 0x80);
    assert(song.events(4000, 4004).empty());
}
