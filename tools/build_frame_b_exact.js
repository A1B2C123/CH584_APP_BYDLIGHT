// Build Frame B byte-by-byte with explicit verification
// Output: Exact hex string with length verification

function toHex(b) { return b.toString(16).padStart(2,'0').toUpperCase(); }

const frame = [];

// === HEADER (11 bytes) ===
frame.push(0xA9); // [0]
frame.push(0xCE); // [1]
frame.push(0x31); // [2]
console.log(`[0-2] Header: ${toHex(frame[0])} ${toHex(frame[1])} ${toHex(frame[2])}`);

frame.push(0x10); // [3] Version
console.log(`[3] Ver: ${toHex(frame[3])}`);

frame.push(0x02); // [4] BizID
console.log(`[4] BizID: ${toHex(frame[4])}`);

frame.push(0x00); // [5] Flags
console.log(`[5] Flags: ${toHex(frame[5])}`);

frame.push(0x02); // [6] SeqID
console.log(`[6] SeqID: ${toHex(frame[6])}`);

// Opcode 0x2001 BIG-ENDIAN
frame.push(0x20); // [7] High byte
frame.push(0x01); // [8] Low byte
console.log(`[7-8] Opcode: ${toHex(frame[7])} ${toHex(frame[8])} = 0x${((frame[7]<<8)|frame[8]).toString(16).padStart(4,'0')}`);

// === PAYLOAD STARTS AT OFFSET 11 ===
const payloadStartIdx = frame.length; // Should be 11
console.log(`\nPayload starts at index: ${payloadStartIdx}`);

// --- TLV 1: Nonce_GW ---
console.log(`\n--- TLV 1: Nonce_GW ---`);
frame.push(0x01); // Type
console.log(`[${frame.length-1}] Type: ${toHex(frame[frame.length-1])}`);
frame.push(0x00); // Length high byte
frame.push(0x10); // Length low byte = 16
console.log(`[${frame.length-2},${frame.length-1}] Len: ${toHex(frame[frame.length-2])} ${toHex(frame[frame.length-1])} = ${((frame[frame.length-2]<<8)|frame[frame.length-1])}`);

// Nonce value (16 bytes) - use fixed test value
const nonce = [0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9];
for (let b of nonce) {
    frame.push(b);
}
console.log(`Nonce (${nonce.length} bytes): ${nonce.map(toHex).join('')}`);

// --- TLV 2: PUB_GW_EPH ---
console.log(`\n--- TLV 2: PUB_GW_EPH ---`);
frame.push(0x0D); // Type
console.log(`[${frame.length-1}] Type: ${toHex(frame[frame.length-1])}`);
frame.push(0x00); // Length high byte
frame.push(0x21); // Length low byte = 33
console.log(`[${frame.length-2},${frame.length-1}] Len: ${toHex(frame[frame.length-2])} ${toHex(frame[frame.length-1])} = ${((frame[frame.length-2]<<8)|frame[frame.length-1])}`);

// Public key (33 bytes compressed P-256)
const pubkey = [0x03,0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,
                0xBC,0xE6,0xE1,0x39,0xA6,0x75,0x30,0x85,0xA3,0xAC,
                0x77,0xFB,0x14,0x4A,0x25,0x3C,0xA4,0x0B,0xFC,0x18,
                0x0B,0x5D,0x0E];
for (let b of pubkey) {
    frame.push(b);
}
console.log(`Pubkey (${pubkey.length} bytes): ${pubkey.map(toHex).join('')}`);

// --- TLV 3: Suites ---
console.log(`\n--- TLV 3: Suites ---`);
frame.push(0x0F); // Type
console.log(`[${frame.length-1}] Type: ${toHex(frame[frame.length-1])}`);
frame.push(0x00); // Length high byte
frame.push(0x01); // Length low byte = 1
console.log(`[${frame.length-2},${frame.length-1}] Len: ${toHex(frame[frame.length-2])} ${toHex(frame[frame.length-1])}`);
frame.push(0x01); // Value = AES-256-GCM
console.log(`Value: ${toHex(frame[frame.length-1])}`);

// === CALCULATE PAYLOAD INFO ===
const payloadEndIdx = frame.length;
const payloadLen = payloadEndIdx - payloadStartIdx;
console.log(`\n=== Payload: ${payloadLen} bytes (index ${payloadStartIdx} to ${payloadEndIdx-1}) ===`);

// Calculate CRC16 on payload
function crc16Modbus(data) {
    let crc = 0xFFFF;
    for (let byte of data) {
        crc ^= byte;
        for (let i = 0; i < 8; i++) {
            if (crc & 1) crc = (crc >>> 1) ^ 0xA001;
            else crc = crc >>> 1;
        }
    }
    return crc & 0xFFFF;
}

const payloadBytes = frame.slice(payloadStartIdx);
const crcVal = crc16Modbus(payloadBytes);
console.log(`CRC16 of payload: 0x${crcVal.toString(16).padStart(4,'0').toUpperCase()}`);

// PayLen field (at offset 9-10) = payload + CRC(2)
const payLen = payloadLen + 2;
console.log(`PayLen (payload+CRC): ${payLen} (0x${payLen.toString(16).padStart(4,'0').toUpperCase()})`);

// Write PayLen at offset 9-10
frame[9] = (payLen >> 8) & 0xFF;
frame[10] = payLen & 0xFF;
console.log(`[9-10] PayLen updated: ${toHex(frame[9])} ${toHex(frame[10])} = ${payLen}`);

// Append CRC (BIG-ENDIAN)
frame.push((crcVal >> 8) & 0xFF);  // High byte
frame.push(crcVal & 0xFF);         // Low byte
console.log(`CRC bytes: ${toHex(frame[frame.length-2])} ${toHex(frame[frame.length-1])}`);

// Append Tail
frame.push(0x4E);
console.log(`Tail: ${toHex(frame[frame.length-1])}`);

// === FINAL VERIFICATION ===
const totalLen = frame.length;
console.log(`\n${'='.repeat(70)}`);
console.log(`FINAL FRAME: ${totalLen} bytes`);
console.log(`${'='.repeat(70)}`);

// Verify structure
console.log(`\nStructure verification:`);
console.log(`  Header:       [0-2]   (3 bytes)`);
console.log(`  Ver:          [3]     (1 byte)`);
console.log(`  BizID:        [4]     (1 byte)`);
console.log(`  Flags:        [5]     (1 byte)`);
console.log(`  SeqID:        [6]     (1 byte)`);
console.log(`  Opcode:       [7-8]   (2 bytes)`);
console.log(`  PayLen:       [9-10]  (2 bytes) = ${payLen}`);
console.log(`  Payload:      [11-${10+payloadLen}] (${payloadLen} bytes)`);
console.log(`  CRC:          [${11+payloadLen}-${12+payloadLen}] (2 bytes)`);
console.log(`  Tail:         [${totalLen-1}] (1 byte)`);
console.log(`  Total calc:   11 + ${payLen} + 1 = ${11+payLen+1}`);
console.log(`  Actual len:   ${totalLen}`);
console.log(`  Match: ${totalLen === 11+payLen+1 ? '✅ YES!' : '❌ NO!'}`);

// Output final hex string
const hexStr = frame.map(toHex).join('');
console.log(`\n${'='.repeat(70)}`);
console.log(`HEX STRING (${hexStr.length} chars = ${totalLen} bytes):`);
console.log(`${'='.repeat(70)}`);
console.log(hexStr);

// Byte-by-byte display (for easy comparison with device dump)
console.log(`\n${'='.repeat(70)}`);
console.log(`BYTE-BYTE DISPLAY (compare with device dump):`);
console.log(`${'='.repeat(70)}`);
let line = '';
for (let i = 0; i < frame.length; i++) {
    line += toHex(frame[i]) + ' ';
    if ((i + 1) % 16 === 0 || i === frame.length - 1) {
        console.log(`[${i.toString().padStart(3,'')}] ${line}`);
        line = '';
    }
}
