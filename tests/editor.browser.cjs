const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const {chromium} = require('playwright');

(async () => {
  const browser = await chromium.launch({
    ...(process.env.CHROMIUM ? {executablePath: process.env.CHROMIUM} : {}),
    args: ['--no-sandbox']
  });
  try {
    const page = await browser.newPage({viewport: {width: 1280, height: 800}, hasTouch: true});
    const errors = [];
    page.on('pageerror', error => errors.push(error.message));
    await page.goto(process.env.EDITOR_URL ?? 'http://127.0.0.1:8765');
    await page.locator('#name').waitFor();
    assert.equal(await page.locator('#name').inputValue(), 'Perkusja');
    const box = await page.locator('#canvas').boundingBox();
    const tap = (x, y) => page.touchscreen.tap(box.x + x, box.y + y);
    const drag = async (x, y, toX, toY) => {
      await page.mouse.move(box.x + x, box.y + y);
      await page.mouse.down();
      await page.mouse.move(box.x + toX, box.y + toY, {steps: 4});
      await page.mouse.up();
    };
    const exportSong = async () => {
      const [download] = await Promise.all([page.waitForEvent('download'), page.locator('#save').click()]);
      return JSON.parse(await fs.readFile(await download.path(), 'utf8'));
    };
    const [mpcDownload] = await Promise.all([page.waitForEvent('download'), page.locator('#mpc-export').click()]);
    assert.equal(mpcDownload.suggestedFilename(), 'Jerzy-Perkusja.mpcpattern');
    const mpcText = await fs.readFile(await mpcDownload.path(), 'utf8');
    assert(mpcText.includes('9223372036854775807'));
    assert.equal(JSON.parse(mpcText).pattern.events.length, 8);
    await tap(150, 70);
    await drag(150, 70, 192, 97);
    await drag(214, 97, 256, 97);
    let song = await exportSong();
    assert(song.patterns[0].notes.some(n => n.start === 2 && n.pitch === 47 && n.length === 2));
    await page.locator("#velocity-lane").click({position: {x: 179, y: 44}});
    assert((await exportSong()).patterns[0].notes.some(n => n.start === 2 && n.pitch === 47 && n.velocity < 96));
    await page.locator('#delete').click();
    assert.equal((await exportSong()).patterns[0].notes.length, 8);
    await page.locator('#undo').click();
    assert.equal((await exportSong()).patterns[0].notes.length, 9);
    await page.locator('#playlist').click();
    await tap(100, 40);
    const [laneDownload] = await Promise.all([page.waitForEvent('download'), page.locator('#mpc-export').click()]);
    assert.equal(laneDownload.suggestedFilename(), 'Jerzy-Playlist-1.mpcpattern');
    assert.equal(JSON.parse(await fs.readFile(await laneDownload.path(), 'utf8')).pattern.events.length, 9);
    await page.locator('#copy').click();
    song = await exportSong();
    assert.equal(song.clips[2].pattern, song.clips[0].pattern);
    await drag(780, 40, 822, 67);
    await page.locator('#unique').click();
    song = await exportSong();
    assert.equal(song.clips[2].start, 17);
    assert.equal(song.clips[2].lane, 1);
    assert.notEqual(song.clips[2].pattern, song.clips[0].pattern);
    await page.locator('#play').click();
    await page.waitForTimeout(300);
    await page.locator('#stop').click();
    await page.locator('#file').setInputFiles({
      name: 'project.json', mimeType: 'application/json', buffer: Buffer.from(JSON.stringify(song))
    });
    await page.waitForFunction(() => document.getElementById('message').textContent === 'Projekt otwarty.');
    assert.deepEqual(await exportSong(), song);
    assert.deepEqual(errors, []);
    console.log('Chromium 1280×800 PASS: touch, note drag/resize/velocity/delete, undo, linked clips, Make Unique, JSON import/export.');
  } finally { await browser.close(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
