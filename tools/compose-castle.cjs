// Original stage 3 score. Run: node tools/compose-castle.cjs
// VGM targets YM2612 only; PSG and DAC remain available for game effects.
const fs = require('node:fs');
const path = require('node:path');
const clock = 7670454, fps = 60, framesPerStep = 7;
const carrierBoost = 8; // Carrier TL: 0.75 dB per step.
const bars = 24, steps = bars * 16, totalFrames = steps * framesPerStep;
const events = Array.from({length: totalFrames}, () => []);
function reg(frame, channel, address, value) {
  events[frame].push(0x52 + Math.floor(channel / 3), address + channel % 3, value);
}
function key(frame, channel, on) {
  events[frame].push(0x52, 0x28, (on ? 0xf0 : 0) | (channel < 3 ? channel : channel + 1));
}
function note(step, channel, midi, length) {
  const frame = step * framesPerStep;
  const end = Math.min(totalFrames - 1, frame + Math.round(length * framesPerStep));
  const hz = 440 * 2 ** ((midi - 69) / 12);
  let block = 0, fnum;
  do { fnum = Math.round(hz * 144 * 2 ** 20 / (clock * 2 ** block)); if (fnum <= 2047) break; block++; } while (block < 7);
  key(frame, channel, false);
  reg(frame, channel, 0xa4, (block << 3) | (fnum >> 8));
  reg(frame, channel, 0xa0, fnum & 255);
  key(frame, channel, true);
  key(end, channel, false);
}
// A minor with a Dorian lift (F#) and an E-major cadence (G#).
// Each pair gives a MIDI pitch and a duration in sixteenth-note steps.
const themes = [
  [[69,2],[72,1],[74,1],[76,3],[72,1],[74,2],[71,2],[69,3]],
  [[67,2],[71,1],[72,1],[74,3],[71,1],[72,2],[69,2],[67,3]],
  [[66,2],[69,1],[71,1],[74,2],[76,2],[78,3],[74,2],[69,2]],
  [[71,2],[76,2],[80,3],[76,1],[74,2],[71,2],[68,3]],
  [[76,3],[79,1],[81,2],[79,2],[76,2],[74,2],[72,3]],
  [[74,2],[77,1],[76,1],[72,2],[69,2],[72,3],[74,2],[77,2]],
  [[78,2],[81,2],[79,1],[78,1],[74,2],[76,2],[74,2],[69,3]],
  [[71,2],[74,2],[76,2],[80,2],[83,3],[80,2],[76,2]],
  [[69,3],[76,1],[81,3],[79,1],[76,2],[74,2],[72,3]],
  [[71,2],[74,1],[79,1],[77,2],[74,2],[72,2],[71,2],[67,3]],
  [[69,2],[74,1],[78,1],[81,3],[78,1],[76,2],[74,2],[69,3]],
  [[71,2],[76,2],[74,2],[71,2],[68,4],[71,1],[76,2]]
];
const roots = [45,43,38,40,48,41,38,40,45,43,38,40];
const thirds = [3,4,4,4,4,4,4,4,3,4,4,4];
const order = [0,1,2,3,0,1,2,7,4,5,6,7,4,5,6,3,8,9,10,7,8,9,10,11];

for (const [bar, theme] of order.entries()) {
  const start = bar * 16;
  const root = roots[theme];
  const third = thirds[theme];
  const lute = [12,19,12+third,22,19,12+third,19,24];
  const brightSection = bar >= 8 && bar < 16;

  note(start, 0, root, 5);
  note(start+6, 0, root+7, 1.5);
  note(start+8, 0, root, 4);
  note(start+13, 0, root+12, 2);
  for (const [index, pitch] of lute.entries()) {
    note(start+index*2, 3, root+pitch, index % 2 ? 1 : 1.5);
  }
  note(start, 2, root+19, 6);
  note(start+8, 2, root+(brightSection ? 24+third : 12), 5);

  let beat = start;
  for (const [pitch, length] of themes[theme]) {
    note(beat, 1, pitch, length-.22);
    beat += length;
  }

  for (const hit of [0, 4, 8, 12, 15]) {
    note(start+hit, 4, hit % 8 === 0 ? 34 : 49, .45);
  }
}
const bytes = [];
function write(channel, address, value) { bytes.push(0x52 + Math.floor(channel/3), address + channel%3, value); }
bytes.push(0x52,0x22,0, 0x52,0x27,0, 0x52,0x2b,0);
for (let ch = 0; ch < 6; ch++) {
  bytes.push(0x52,0x28,ch < 3 ? ch : ch+1);
  write(ch,0xb0,4); // Two FM pairs, with operators 2 and 4 as carriers.
  write(ch,0xb4, ch === 2 ? 0x40 : ch === 3 ? 0x80 : 0xc0);
  for (let op = 0; op < 4; op++) {
    const offset = op*4;
    write(ch,0x30+offset, (ch === 4 ? [2,1,7,1] : [1,1,ch === 0 ? 1 : 2,1])[op]);
    const levels = ch === 0 ? [32,29,42,36] : ch === 1 ? [27,34,38,42] : ch === 2 ? [44,48,49,56] : ch === 3 ? [24,42,30,51] : [18,36,16,52];
    write(ch,0x40+offset, ch === 5 ? 127 : Math.max(0, levels[op] - (op === 1 || op === 3 ? carrierBoost : 0)));
    write(ch,0x50+offset,31);
    write(ch,0x60+offset,[9, 9, 6, 21, 28, 15][ch]);
    write(ch,0x70+offset, [3, 5, 3, 13, 20, 6][ch]);
    write(ch,0x80+offset,0x4a);
    write(ch,0x90+offset,0);
  }
}
for (const frame of events) bytes.push(...frame, 0x62);
bytes.push(0x66);
const header = Buffer.alloc(0x100);
header.write('Vgm '); header.writeUInt32LE(0x150,8);
header.writeUInt32LE(clock,0x2c); header.writeUInt32LE(60,0x24);
header.writeUInt32LE(totalFrames*735,0x18);
header.writeUInt32LE(0x100-0x1c,0x1c); header.writeUInt32LE(totalFrames*735,0x20);
header.writeUInt32LE(0x100-0x34,0x34);
header.writeUInt32LE(header.length+bytes.length-4,4);
const directory = path.join(__dirname,'../res/music');
fs.writeFileSync(path.join(directory,'castle.vgm'),Buffer.concat([header,Buffer.from(bytes)]));
