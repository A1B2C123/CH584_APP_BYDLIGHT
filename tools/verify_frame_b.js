// Generate EXACT frame with byte-by-byte verification
// This script outputs the exact hex and verifies length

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

console.log("=".repeat(70));
console.log("FRAME B - BYTE-BYTE CONSTRUCTION");
console.log("=".repeat(70));

// === Build Payload Step by Step ===
const payloadB = [];

// TLV 1: Nonce_GW (Type=0x01, Length=16, Value=16 bytes)
console.log("\n--- TLV 1: Nonce_GW ---");
payloadB.push(0x01); // Type
console.log(`  [${payloadB.length-1}] Type: 0x01`);
payloadB.push(0x00, 0x10); // Length BE = 16
console.log(`  [${payloadB.length-2},${payloadB.length-1}] Len: 0x00 0x10 (16)`);
const nonceGW = [0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9];
for (let b of nonceGW) { payloadB.push(b); }
console.log(`  Nonce_GW: ${nonceGW.map(b=>b.toString(16).padStart(2,'0').toUpperCase()).join('')}`);
console.log(`  TLV1 size: ${3 + nonceGW.length} bytes`);

// TLV 2: PUB_GW_EPH (Type=0x0D, Length=33, Value=33 bytes)
console.log("\n--- TLV 2: PUB_GW_EPH ---");
payloadB.push(0x0D); // Type
console.log(`  [${payloadB.length-1}] Type: 0x0D`);
payloadB.push(0x00, 0x21); // Length BE = 33
console.log(`  [${payloadB.length-2},${payloadB.length-1}] Len: 0x00 0x21 (33)`);
const pubGWEPH = [0x03,0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,
                  0xBC,0xE6,0xE1,0x39,0xA6,0x75,0x30,0x85,0xA3,0xAC,
                  0x77,0xFB,0x14,0x4A,0x25,0x3C,0xA4,0x0B,0xFC,0x18,
                  0x0B,0x5D,0x0E];
for (let b of pubGWEPH) { payloadB.push(b); }
console.log(`  PUB_GW_EPH: ${pubGWEPH.map(b=>b.toString(16).padStart(2,'0').toUpperCase()).join('')}`);
console.log(`  TLV2 size: ${3 + pubGWEPH.length} bytes`);

// TLV 3: Suites (Type=0x0F, Length=1, Value=1 byte)
console.log("\n--- TLV 3: Suites ---");
payloadB.push(0x0F); // Type
console.log(`  [${payloadB.length-1}] Type: 0x0F`);
payloadB.push(0x00, 0x01); // Length BE = 1
console.log(`  [${payloadB.length-2},${payloadB.length-1}] Len: 0x00 0x01 (1)`);
payloadB.push(0x01); // Value = AES-256-GCM
console.log(`  Value: 0x01`);
console.log(`  TLV3 size: ${3 + 1} bytes`);

console.log(`\n=== TOTAL PAYLOAD: ${payloadB.length} bytes ===`);

// Calculate CRC
const crcB = crc16Modbus(payloadB);
console.log(`CRC16: 0x${crcB.toString(16).padStart(4,'0').toUpperCase()}`);

// PayLen = payload + CRC
const payLenB = payloadB.length + 2;
console.log(`PayLen (payload + CRC): ${payLenB} (0x${payLenB.toString(16).padStart(4,'0').toUpperCase()})`);

// Total frame
const totalLen = 11 + payLenB + 1;
console.log(`Total frame length: ${totalLen} bytes`);

// === Build Complete Frame ===
const frameB = [];
// Header (3 bytes)
frameB.push(0xA9, 0xCE, 0x31);
// Version (1 byte)
frameB.push(0x10);
// BizID (1 byte)
frameB.push(0x02);
// Flags (1 byte)
frameB.push(0x00);
// SeqID (1 byte)
frameB.push(0x02);
// Opcode (2 bytes BE)
frameB.push(0x20, 0x01); // 0x2001
// PayLen (2 bytes BE)
frameB.push((payLenB >> 8) & 0xFF, payLenB & 0xFF); // Should be 0x003D
// Payload
for (let b of payloadB) frameB.push(b);
// CRC (2 bytes BE)
frameB.push((crcB >> 8) & 0xFF, crcB & 0xFF);
// Tail (1 byte)
frameB.push(0x4E);

console.log(`\n=== FINAL FRAME B: ${frameB.length} bytes ===`);
const hexStr = frameB.map(b => b.toString(16).padStart(2,'0').toUpperCase()).join('');
console.log(hexStr);
console.log(`\nHex string length: ${hexStr.length} characters (${frameB.length} bytes)`);

// Verification
console.log(`\n=== VERIFICATION ===`);
console.log(`[7-8] Opcode:   ${frameB[7].toString(16).padStart(2,'0')} ${frameB[8].toString(16).padStart(2,'0')} → 0x${((frameB[7]<<8)|frameB[8]).toString(16).padStart(4,'0')} (expect 0x2001)`);
console.log(`[9-10] PayLen:  ${frameB[9].toString(16).padStart(2,'0')} ${frameB[10].toString(16).padStart(2,'0')} → ${((frameB[9]<<8)|frameB[10])} (expect ${payLenB})`);
console.log(`Total check: 11 + ${((frameB[9]<<8)|frameB[10])} + 1 = ${11+((frameB[9]<<8)|frameB[10])+1} (actual: ${frameB.length})`);
console.log(`Last 4 chars: ...${hexStr.slice(-4)} (should end with CRC + 4E)`);
