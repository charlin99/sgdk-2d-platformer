// Original title theme for Alfie. Run: node tools/compose-title.cjs
// VGM targets YM2612 only; PSG and DAC remain available for game effects.
const fs = require('node:fs');
const path = require('node:path');
const clock = 7670454, fps = 60, framesPerStep = 8;
const musicBoostDb = 9, carrierBoost = 12; // Carrier TL: 0.75 dB per step.
const bars = 24, steps = bars * 16, totalFrames = steps * framesPerStep;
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
// A playful C-major theme: A / A variation / B / A return, in 24 bars.
// Each melody tuple is [sixteenth-note position, MIDI pitch, duration].
const chords = [
  [48,52,55], [43,47,50], [45,48,52], [40,43,47],
  [41,45,48], [48,52,55], [38,41,45], [43,47,50]
];
const melody = [
  [[0,76,1.5],[2,79,1.5],[4,81,2.5],[7,79,.7],[8,76,2],[11,74,.7],[12,72,3]],
  [[0,74,1.5],[2,76,1.5],[4,79,3],[8,74,1.5],[10,71,1.5],[12,67,3]],
  [[0,72,1.5],[2,76,1.5],[4,81,3],[8,79,1.5],[10,76,1.5],[12,72,3]],
  [[0,71,1.5],[2,74,1.5],[4,79,3],[8,76,2],[11,74,.7],[12,71,3]],
  [[0,69,1.5],[2,72,1.5],[4,77,3],[8,76,1.5],[10,74,1.5],[12,72,3]],
  [[0,76,1.5],[2,79,1.5],[4,84,3],[8,79,2],[11,76,.7],[12,72,3]],
  [[0,74,1.5],[2,77,1.5],[4,81,3],[8,79,1.5],[10,77,1.5],[12,74,3]],
  [[0,71,1.5],[2,74,1.5],[4,79,2.5],[8,77,1.5],[10,74,1.5],[12,71,1.5]]
];
const bridge = [
  [[0,81,3],[4,79,1.5],[6,77,1.5],[8,76,3],[12,72,3]],
  [[0,79,3],[4,76,1.5],[6,74,1.5],[8,72,3],[12,76,3]],
  [[0,77,1.5],[2,81,1.5],[4,84,3],[8,81,3],[12,77,3]],
  [[0,79,3],[4,77,1.5],[6,74,1.5],[8,71,3],[12,74,3]]
];
for (let bar = 0; bar < bars; bar++) {
  const isBridge = bar >= 8 && bar < 16;
  const index = isBridge ? [4,5,6,7][bar%4] : bar%8;
  const chord = chords[index], start = bar*16;
  // Short, alternating bass steps suggest a kitten's bouncy walk.
  for (const beat of [0,4,8,12])
    note(start+beat, 0, chord[0]-12+(beat%8===4?7:0), 2.5, .65);
  // Gentle offbeat chord rolls leave space around the tune.
  for (const beat of [2,6,10,14]) {
    note(start+beat, 2, chord[1]+12, 1.1, .23);
    note(start+beat, 3, chord[2]+12, 1.1, .23);
  }
  const phrase = isBridge ? bridge[bar%4] : melody[index];
  for (const [step,pitch,length] of phrase) note(start+step,1,pitch,length,.55);
  // Small answering bells in the final reprise, never doubling every note.
  if (bar >= 16 && bar%2===0) {
    note(start+7,4,chord[2]+24,.65,.14);
    note(start+15,4,chord[1]+24,.65,.14);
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
    const levels = ch === 0 ? [42,32,48,40] : ch === 1 ? [42,32,48,40] : ch === 4 ? [37,53,44,60] : [49,48,54,54];
    write(ch,0x40+offset, ch === 5 ? 127 : Math.max(0, levels[op] - (op === 1 || op === 3 ? carrierBoost : 0)));
    write(ch,0x50+offset,31);
    write(ch,0x60+offset,ch === 0 ? 11 : ch === 1 ? 10 : 16);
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
fs.writeFileSync(path.join(directory,'alfie_title.vgm'),Buffer.concat([header,Buffer.from(bytes)]));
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
fs.writeFileSync(path.join(directory,'alfie_title_preview.wav'),wav);
console.log(`Original Alfie title loop: ${totalFrames/fps}s, 112.5 BPM, ${bars} bars. VGM and approximate WAV preview written.`);
