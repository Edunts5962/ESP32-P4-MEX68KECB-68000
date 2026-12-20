import { WASI, File, OpenFile, ConsoleStdout, PreopenDirectory } from '@bjorn3/browser_wasi_shim';

function record(type, address, bytes = []) {
    const fields = [bytes.length + 3, address >>> 8, address & 255, ...bytes];
    const sum = fields.reduce((total, value) => total + value, 0);
    fields.push((~sum) & 255);
    return 'S' + type + fields.map(value => value.toString(16).padStart(2, '0')).join('').toUpperCase();
}

function objectToSRecord(data, explicitEntry) {
    if (data[0] !== 0x89 || data[1] !== 0x14) throw new Error('Invalid AS object');
    const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
    const used = new Set();
    const lines = [];
    let first = 0x8000;
    let cursor = 2;
    while (cursor < data.length && data[cursor] !== 0) {
        if (data[cursor++] !== 1 || cursor + 6 > data.length) throw new Error('Invalid segment');
        const address = view.getUint32(cursor, true);
        const count = view.getUint16(cursor + 4, true);
        cursor += 6;
        if (count && (address < 0x900 || address + count > 0x8000 || cursor + count > data.length)) {
            throw new Error('Segment en dehors de la RAM utilisateur / Segment outside user RAM');
        }
        if (count) first = Math.min(first, address);
        for (let offset = 0; offset < count; offset += 32) {
            const size = Math.min(32, count - offset);
            const start = address + offset;
            for (let i = start; i < start + size; ++i) {
                if (used.has(i)) throw new Error('Segments superposés / Overlapping segments');
                used.add(i);
            }
            lines.push(record(1, start, data.subarray(cursor + offset, cursor + offset + size)));
        }
        cursor += count;
    }
    const entry = explicitEntry ?? first;
    if ((entry & 1) || !used.has(entry) || !used.has(entry + 1)) {
        throw new Error('Point d’entrée hors du code / Entry outside assembled code');
    }
    const srecord = lines.sort().join('\n') + '\n' + record(9, entry) + '\n';
    if (srecord.length > 24576) throw new Error('S-Record > 24 Kio');
    return {srecord, entry, bytes: used.size};
}

export async function assemble(source, start, entry, wasmBinary) {
    const bits = wasmBinary ?? await (await fetch('/assembler.wasm')).arrayBuffer();
    const module = await WebAssembly.compile(bits);
    const messages = [];
    const input = new File(new TextEncoder().encode('    ORG $' + start.toString(16) + '\n' + source + '\n'));
    const object = new File([]);
    const files = new Map([['program.asm', input], ['program.p', object], ['program.lst', new File([])]]);
    const wasi = new WASI(['asm', '-l', 'program.lst', '-c', '-p', '-i', 'program.asm', '-o', 'program.p'], [], [
        new OpenFile(new File([])),
        ConsoleStdout.lineBuffered(msg => messages.push(msg)),
        ConsoleStdout.lineBuffered(msg => messages.push(msg)),
        new PreopenDirectory('.', files)
    ]);
    const instance = await WebAssembly.instantiate(module, {wasi_snapshot_preview1: wasi.wasiImport});
    if (wasi.start(instance) !== 0) throw new Error(messages.join('\n') || 'Assembler error');
    return {...objectToSRecord(object.data, entry), messages, listing: new TextDecoder().decode(files.get('program.lst').data)};
}

if (typeof self !== 'undefined' && typeof self.postMessage === 'function') {
    self.onmessage = async event => {
        try {
            const {source, start, entry} = event.data;
            self.postMessage({result: await assemble(source, start, entry)});
        } catch (error) {
            self.postMessage({error: String(error.message ?? error)});
        }
    };
}
