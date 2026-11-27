// Original grassland theme for Alfie. Run: node tools/compose-grassland.cjs
// VGM targets YM2612 only; PSG and DAC remain available for game effects.
const fs = require('node:fs');
const path = require('node:path');
const clock = 7670454, fps = 60, framesPerStep = 7;
const musicBoostDb = 9, carrierBoost = 12; // Carrier TL: 0.75 dB per step.
const bars = 32, steps = bars * 16, totalFrames = steps * framesPerStep;
const events = Array.from({length: totalFrames}, () => []);
function reg(frame, channel, address, value) {
  events[frame].push(0x52 + Math.floor(channel / 3), address + channel % 3, value);
}
function key(frame, channel, on) {
  events[frame].push(0x52, 0x28, (on ? 0xf0 : 0) | (channel < 3 ? channel : channel + 1));
}
const score = [];
function note(step, channel, midi, length, gain = 1) {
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
  score.push({time:frame / fps, duration:(end-frame)/fps, hz, channel, gain});
}
// Sunny G major: an eight-bar hook, variation, bridge and final reprise.
// Tuples: sixteenth-note position, MIDI pitch, duration in sixteenths.
const chords = [
  [43,47,50], [38,42,45], [40,43,47], [36,40,43],
  [43,47,50], [45,48,52], [36,40,43], [38,42,45]
];
const melody = [
  [[0,79,1.5],[2,83,1.5],[4,86,2.5],[7,83,.7],[8,81,1.5],[10,79,1.5],[12,83,3]],
  [[0,81,1.5],[2,78,1.5],[4,74,2.5],[7,78,.7],[8,81,3],[12,78,3]],
  [[0,79,1.5],[2,83,1.5],[4,86,2.5],[7,83,.7],[8,88,1.5],[10,86,1.5],[12,83,3]],
  [[0,84,3],[4,83,1.5],[6,79,1.5],[8,76,3],[12,79,3]],
  [[0,79,1.5],[2,83,1.5],[4,86,2.5],[7,83,.7],[8,81,1.5],[10,79,1.5],[12,83,3]],
  [[0,81,1.5],[2,84,1.5],[4,88,3],[8,86,1.5],[10,84,1.5],[12,81,3]],
  [[0,84,1.5],[2,83,1.5],[4,79,3],[8,76,1.5],[10,79,1.5],[12,84,3]],
  [[0,81,1.5],[2,78,1.5],[4,74,3],[8,78,1.5],[10,81,1.5],[12,78,1.5]]
];
const bridgeChords = [3,0,5,1,3,2,5,1];
const bridge = [
  [[0,76,3],[4,79,3],[8,84,3],[12,83,1.5],[14,81,1.5]],
  [[0,83,3],[4,81,1.5],[6,79,1.5],[8,74,3],[12,79,3]],
  [[0,81,3],[4,84,3],[8,88,3],[12,86,1.5],[14,84,1.5]],
  [[0,86,3],[4,81,3],[8,78,3],[12,74,3]],
  [[0,84,3],[4,83,1.5],[6,79,1.5],[8,76,3],[12,79,3]],
  [[0,83,3],[4,86,3],[8,88,3],[12,86,3]],
  [[0,84,1.5],[2,88,1.5],[4,86,3],[8,84,1.5],[10,81,1.5],[12,76,3]],
  [[0,78,1.5],[2,81,1.5],[4,86,3],[8,84,1.5],[10,81,1.5],[12,78,1.5]]
];
for (let bar = 0; bar < bars; bar++) {
  const b = bar%8, isBridge = bar>=16 && bar<24;
  const chord = chords[isBridge ? bridgeChords[b] : b], start=bar*16;
  // A springy root/fifth bass and light offbeat harmony keep the pace friendly.
  for (const beat of [0,4,8,12])
    note(start+beat,0,chord[0]+(beat%8===4?7:0),2.6,.64);
  for (const beat of [2,6,10,14]) {
    note(start+beat,2,chord[1]+12,1.2,.25);
    note(start+beat,3,chord[2]+12,1.2,.25);
  }
  const phrase = isBridge ? bridge[b] : melody[b];
  for (const [step,pitch,length] of phrase) note(start+step,1,pitch,length,.58);
  // Birdlike answers vary the repeated hook without crowding the melody.
  if (!isBridge && bar>=8 && b%2===0) {
    note(start+6,4,chord[2]+24,.65,.17);
    note(start+14,4,chord[1]+24,.65,.17);
  } else if (isBridge) {
    note(start+6,4,chord[1]+24,1.3,.15);
    note(start+14,4,chord[2]+24,1.3,.15);
  }
}
const bytes = [];
function write(channel, address, value) { bytes.push(0x52 + Math.floor(channel/3), address + channel%3, value); }
bytes.push(0x52,0x22,0, 0x52,0x27,0, 0x52,0x2b,0);
for (let ch = 0; ch < 6; ch++) {
  bytes.push(0x52,0x28,ch < 3 ? ch : ch+1);
  write(ch,0xb0,4); // Two FM pairs, with operators 2 and 4 as carriers.
  write(ch,0xb4, ch === 2 ? 0x80 : ch === 3 ? 0x40 : 0xc0);
  for (let op = 0; op < 4; op++) {
    const offset = op*4;
    write(ch,0x30+offset, [1,1,ch === 4 ? 3 : 1,1][op]);
    const levels = ch === 0 ? [42,32,48,40] : ch === 1 ? [37,29,46,39] : ch === 4 ? [37,53,44,60] : [49,48,54,54];
    write(ch,0x40+offset, ch === 5 ? 127 : Math.max(0, levels[op] - (op === 1 || op === 3 ? carrierBoost : 0)));
    write(ch,0x50+offset,31);
    write(ch,0x60+offset,ch === 0 ? 11 : ch === 1 ? 9 : 16);
    write(ch,0x70+offset, ch === 0 ? 3 : 6);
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
fs.writeFileSync(path.join(directory,'alfie_grassland.vgm'),Buffer.concat([header,Buffer.from(bytes)]));
// An audition of the score using an approximate software FM voice.
// The game's actual timbre is determined by the YM2612 registers above.
const rate = 22050, samples = new Float32Array(Math.ceil(totalFrames/fps*rate));
for (const n of score) {
  const start = Math.round(n.time*rate), count = Math.min(samples.length-start, Math.ceil((n.duration+.18)*rate));
  for (let i=0;i<count;i++) {
    const t=i/rate, phase=2*Math.PI*n.hz*t;
    const env=Math.min(1,t/.005)*Math.exp(-t*(n.channel===0?2:6))*Math.exp(-Math.max(0,t-n.duration)*35);
    samples[start+i] += Math.sin(phase+Math.sin(phase*(n.channel===0?1:2))*Math.exp(-t*8)*1.6)*env*n.gain*.15*10**(musicBoostDb/20);
  }
}
const wav=Buffer.alloc(44+samples.length*2);
wav.write('RIFF'); wav.writeUInt32LE(wav.length-8,4); wav.write('WAVEfmt ',8);
wav.writeUInt32LE(16,16); wav.writeUInt16LE(1,20); wav.writeUInt16LE(1,22);
wav.writeUInt32LE(rate,24); wav.writeUInt32LE(rate*2,28); wav.writeUInt16LE(2,32); wav.writeUInt16LE(16,34);
wav.write('data',36); wav.writeUInt32LE(samples.length*2,40);
for(let i=0;i<samples.length;i++) wav.writeInt16LE(Math.round(Math.max(-1,Math.min(1,samples[i]))*32767),44+i*2);
fs.writeFileSync(path.join(directory,'alfie_grassland_preview.wav'),wav);
console.log(`Original Alfie grassland loop: ${totalFrames/fps}s, 128.571 BPM, ${bars} bars. VGM and approximate WAV preview written.`);
