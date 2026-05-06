// Generate correct BLE test frames with BIG-ENDIAN byte order
// Run: node gen_correct_frames.js

function crc16Modbus(data) {
    let crc = 0xFFFF;
    for (let byte of data) {
        crc ^= byte;
        for (let i = 0; i < 8; i++) {
            if (crc & 1) {
                crc = (crc >>> 1) ^ 0xA001;
            } else {
                crc = crc >>> 1;
            }
        }
    }
    return crc & 0xFFFF;
}

function buildFrame(seq, opcode, flags, payload) {
    const payCrcLen = payload.length + 2; // payload + CRC
    const frameLen = 11 + payCrcLen + 1; // header + payload+crc + tail
    const frame = Buffer.alloc(frameLen);

    // Header
    frame[0] = 0xA9;
    frame[1] = 0xCE;
    frame[2] = 0x31;

    // Version
    frame[3] = 0x10;

    // BizID
    frame[4] = 0x02;

    // Flags
    frame[5] = flags;

    // SeqID
    frame[6] = seq & 0xFF;

    // Opcode BIG-ENDIAN ✅
    frame[7] = (opcode >> 8) & 0xFF;   // High byte first
    frame[8] = opcode & 0xFF;          // Low byte second

    // Payload Length BIG-ENDIAN ✅
    frame[9] = (payCrcLen >> 8) & 0xFF;  // High byte first
    frame[10] = payCrcLen & 0xFF;         // Low byte second

    // Payload
    if (payload.length > 0) {
        payload.copy(frame, 11);
    }

    // CRC16 BIG-ENDIAN ✅
    const crc = crc16Modbus(payload);
    const crcOffset = 11 + payload.length;
    frame[crcOffset] = (crc >> 8) & 0xFF;     // High byte first
    frame[crcOffset + 1] = crc & 0xFF;        // Low byte second

    // Tail
    frame[frameLen - 1] = 0x4E;

    return frame;
}

console.log("=".repeat(70));
console.log("FRAME A: QUERY_CAP (Opcode: 0x2000)");
console.log("=".repeat(70));

const payloadA = Buffer.from([0x0F, 0x00, 0x01, 0x01]); // Suites TLV
const frameA = buildFrame(1, 0x2000, 0x00, payloadA);

console.log(`Length: ${frameA.length} bytes`);
console.log(`Hex: ${frameA.toString('hex').toUpperCase()}`);
console.log();
console.log("Verification:");
console.log(`  [7-8] Opcode:  ${frameA[7].toString(16).padStart(2,'0')} ${frameA[8].toString(16).padStart(2,'0')}  (expect: 20 00)`);
console.log(`         Value: 0x${((frameA[7]<<8)|frameA[8]).toString(16).padStart(4,'0')}`);
console.log(`  [9-10] PayLen: ${frameA[9].toString(16).padStart(2,'0')} ${frameA[10].toString(16).padStart(2,'0')}  (expect: 00 06)`);
console.log();

console.log("=".repeat(70));
console.log("FRAME B: GW_INIT_CHL (Opcode: 0x2001) ⭐");
console.log("=".repeat(70));

const nonceGW = Buffer.from([
    0x91, 0x52, 0x1B, 0x46, 0x37, 0x26, 0x77, 0xE7,
    0x7E, 0x90, 0x6A, 0xE8, 0x76, 0x3B, 0xF6, 0xD9
]);

const pubGWEPH = Buffer.from([
    0x03, 0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47, 0xF8,
    0xBC, 0xE6, 0xE1, 0x39, 0xA6, 0x75, 0x30, 0x85, 0xA3, 0xAC,
    0x77, 0xFB, 0x14, 0x4A, 0x25, 0x3C, 0xA4, 0x0B, 0xFC, 0x18,
    0x0B, 0x5D, 0x0E
]);

// Build TLV payload
const payloadBParts = [];
// TLV 1: Nonce_GW (Type=0x01, Len=16 BE)
payloadBParts.push(Buffer.from([0x01, 0x00, 0x10]));
payloadBParts.push(nonceGW);
// TLV 2: PUB_GW_EPH (Type=0x0D, Len=33 BE)
payloadBParts.push(Buffer.from([0x0D, 0x00, 0x21]));
payloadBParts.push(pubGWEPH);
// TLV 3: Suites (Type=0x0F, Len=1 BE)
payloadBParts.push(Buffer.from([0x0F, 0x00, 0x01, 0x01]));

const payloadB = Buffer.concat(payloadBParts);
const frameB = buildFrame(2, 0x2001, 0x00, payloadB);

console.log(`Length: ${frameB.length} bytes`);
console.log(`Hex: ${frameB.toString('hex').toUpperCase()}`);
console.log();
console.log("Verification:");
console.log(`  [7-8] Opcode:  ${frameB[7].toString(16).padStart(2,'0')} ${frameB[8].toString(16).padStart(2,'0')}  (expect: 20 01) ⭐`);
console.log(`         Value: 0x${((frameB[7]<<8)|frameB[8]).toString(16).padStart(4,'0')}`);
console.log(`  [9-10] PayLen: ${frameB[9].toString(16).padStart(2,'0')} ${frameB[10].toString(16).padStart(2,'0')}`);
const paylenValB = (frameB[9]<<8)|frameB[10];
console.log(`         Value: ${paylenValB} (should be ${payloadB.length}+2=${payloadB.length+2})`);
console.log(`  Total length check: 11 + ${paylenValB} + 1 = ${11+paylenValB+1} (actual: ${frameB.length})`);
console.log();

console.log("=".repeat(70));
console.log("FRAME C: AUTH_RESULT (Opcode: 0x2006)");
console.log("=".repeat(70));

const payloadC = Buffer.from([0x10, 0x00, 0x01, 0x01]); // Auth Result TLV
const frameC = buildFrame(3, 0x2006, 0x00, payloadC);

console.log(`Length: ${frameC.length} bytes`);
console.log(`Hex: ${frameC.toString('hex').toUpperCase()}`);
console.log();
console.log(`  [7-8] Opcode:  ${frameC[7].toString(16).padStart(2,'0')} ${frameC[8].toString(16).padStart(2,'0')}  (expect: 20 06)`);

console.log();
console.log("=".repeat(70));
console.log("✅ 正确的测试帧（复制到 nRF Connect）");
console.log("=".repeat(70));
console.log();
console.log(`📌 Frame A - QUERY_CAP:`);
console.log(`   ${frameA.toString('hex').toUpperCase()}`);
console.log();
console.log(`📌 Frame B - GW_INIT_CHL ⭐:`);
console.log(`   ${frameB.toString('hex').toUpperCase()}`);
console.log();
console.log(`📌 Frame C - AUTH_RESULT:`);
console.log(`   ${frameC.toString('hex').toUpperCase()}`);
console.log();
console.log("=".repeat(70));
console.log("🔑 关键：所有2字节字段都是大端序（高字节在前）！");
console.log("   例：0x2000 → '20 00' ✓  |  0x0006 → '00 06' ✓");
console.log("=".repeat(70));
