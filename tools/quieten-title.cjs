// Create a quieter VGM without changing timing, pitch or the original.
// Usage: node tools/quieten-title.cjs [input.vgm output.vgm TL-steps]
// YM2612 carrier TL: each step attenuates by approximately 0.75 dB.
const fs = require('node:fs');
const path = require('node:path');
const root = path.join(__dirname, '..');
const inputName = process.argv[2] || 'mad_bossa.vgm';
const outputName = process.argv[3] || 'mad_bossa_quiet.vgm';
const steps = Number(process.argv[4] || 4);
if (!Number.isInteger(steps) || steps < 0 || steps > 127) throw Error('Invalid attenuation');
if (inputName === outputName) throw Error('Preserve the input file');
const input = fs.readFileSync(path.join(root, 'res/music', inputName));
if (input.toString('ascii', 0, 4) !== 'Vgm ') throw Error('Expected uncompressed VGM');
const output = Buffer.from(input);
const events = [];
let end = false;
let psgVolume = false;
for (let p = (input.readUInt32LE(0x34) || 12) + 0x34; p < input.length;) {
    const cmd = input[p];
    if (cmd === 0x66) { end = true; break; }
    let size;
    if (cmd === 0x52 || cmd === 0x53) {
        events.push({ p, port: cmd - 0x52, reg: input[p + 1], value: input[p + 2] });
        size = 3;
    } else if (cmd === 0x50) {
        const value = input[p + 1];
        if (value & 0x80) psgVolume = !!(value & 0x10);
        if (psgVolume) output[p + 1] = (value & 0xf0) | Math.min(15, (value & 15) + Math.round(steps * 0.75 / 2));
        size = 2;
    } else if (cmd === 0x61) size = 3;
    else if (cmd === 0x62 || cmd === 0x63 || (cmd >= 0x70 && cmd <= 0x7f)) size = 1;
    else throw Error(`Unsupported VGM command 0x${cmd.toString(16)} at ${p}`);
    if (p + size > input.length) throw Error('Truncated command');
    p += size;
}
if (!end) throw Error('Missing end command');
// Register slot order is operator 1, 3, 2, 4.
const carriers = [[3], [3], [3], [3], [1, 3], [1, 2, 3], [1, 2, 3], [0, 1, 2, 3]];
const algorithms = Array(6).fill(null);
for (const e of events) {
    if (e.reg >= 0xb0 && e.reg <= 0xb2) {
        const ch = e.port * 3 + e.reg - 0xb0;
        if (algorithms[ch] === null) algorithms[ch] = e.value & 7;
    }
}
let changed = 0;
for (const e of events) {
    if (e.reg >= 0xb0 && e.reg <= 0xb2)
        algorithms[e.port * 3 + e.reg - 0xb0] = e.value & 7;
    if (e.reg === 0x2b && (e.value & 0x80)) throw Error('DAC requires separate attenuation');
    if (e.reg >= 0x40 && e.reg <= 0x4e && (e.reg & 3) !== 3) {
        const ch = e.port * 3 + (e.reg & 3);
        const alg = algorithms[ch];
        if (alg === null) throw Error(`Missing algorithm for channel ${ch}`);
        if (carriers[alg].includes((e.reg - 0x40) >> 2)) {
            output[e.p + 2] = Math.min(127, (e.value & 127) + steps);
            changed++;
        }
    }
}
fs.writeFileSync(path.join(root, 'res/music', outputName), output);
console.log(`Attenuated ${changed} carrier writes by approximately ${steps * 0.75} dB; input preserved.`);
