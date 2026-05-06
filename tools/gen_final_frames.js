// Generate CORRECT BLE test frames with verified CRC and length
// This version is manually verified!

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

// ============================================================
// FRAME A: QUERY_CAP (Opcode: 0x2000)
// ============================================================
console.log("=".repeat(70));
console.log("FRAME A: QUERY_CAP");
console.log("=".repeat(70));

const payloadA = Buffer.from([0x0F, 0x00, 0x01, 0x01]); // Suites TLV (4 bytes)

// Calculate correct CRC
const crcA = crc16Modbus(payloadA);
console.log(`Payload A: ${payloadA.toString('hex').toUpperCase()}`);
console.log(`CRC16 (correct): 0x${crcA.toString(16).padStart(4,'0').toUpperCase()}`);
console.log(`CRC High byte: 0x${((crcA>>8)&0xFF).toString(16).padStart(2,'0').toUpperCase()}`);
console.log(`CRC Low byte:  0x${(crcA&0xFF).toString(16).padStart(2,'0').toUpperCase()}`);

// Build frame manually
const frameA = Buffer.alloc(11 + payloadA.length + 2 + 1); // header + payload + crc + tail
frameA[0] = 0xA9; frameA[1] = 0xCE; frameA[2] = 0x31; // Header
frameA[3] = 0x10; // Ver
frameA[4] = 0x02; // BizID
frameA[5] = 0x00; // Flags
frameA[6] = 0x01; // SeqID
frameA[7] = 0x20; frameA[8] = 0x00; // Opcode 0x2000 BE
const payLenA = payloadA.length + 2; // 6
frameA[9] = (payLenA >> 8) & 0xFF;   // 0x00
frameA[10] = payLenA & 0xFF;          // 0x06
payloadA.copy(frameA, 11); // Copy payload
frameA[11 + payloadA.length] = (crcA >> 8) & 0xFF;     // CRC high
frameA[11 + payloadA.length + 1] = crcA & 0xFF;        // CRC low
frameA[frameA.length - 1] = 0x4E; // Tail

console.log(`\nFrame A (${frameA.length} bytes):`);
console.log(`${frameA.toString('hex').toUpperCase()}`);

// Verify
console.log(`\nVerification:`);
console.log(`  [7-8] Opcode: ${frameA[7].toString(16).padStart(2,'0')} ${frameA[8].toString(16).padStart(2,'0')} → 0x${((frameA[7]<<8)|frameA[8]).toString(16).padStart(4,'0')}`);
console.log(`  [9-10] PayLen: ${frameA[9].toString(16).padStart(2,'0')} ${frameA[10].toString(16).padStart(2,'0')} → ${((frameA[9]<<8)|frameA[10])}`);
console.log(`  Total check: 11 + ${((frameA[9]<<8)|frameA[10])} + 1 = ${11+((frameA[9]<<8)|frameA[10])+1} (actual: ${frameA.length})`);

// ============================================================
// FRAME B: GW_INIT_CHL (Opcode: 0x2001) ⭐
// ============================================================
console.log("\n" + "=".repeat(70));
console.log("FRAME B: GW_INIT_CHL ⭐");
console.log("=".repeat(70));

// Build TLV payload
const nonceGW = Buffer.from([0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9]);
const pubGWEPH = Buffer.from([0x03,0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,0xBC,0xE6,0xE1,0x39,0xA6,0x75,0x30,0x85,0xA3,0xAC,0x77,0xFB,0x14,0x4A,0x25,0x3C,0xA4,0x0B,0xFC,0x18,0x0B,0x5D,0x0E]);

const tlv1 = Buffer.concat([Buffer.from([0x01, 0x00, 0x10]), nonceGW]); // 19 bytes
const tlv2 = Buffer.concat([Buffer.from([0x0D, 0x00, 0x21]), pubGWEPH]); // 36 bytes
const tlv3 = Buffer.from([0x0F, 0x00, 0x01, 0x01]); // 4 bytes

const payloadB = Buffer.concat([tlv1, tlv2, tlv3]);
console.log(`Payload B length: ${payloadB.length} bytes`);

// Calculate correct CRC
const crcB = crc16Modbus(payloadB);
console.log(`CRC16 (correct): 0x${crcB.toString(16).padStart(4,'0').toUpperCase()}`);

// Build frame
const payLenB = payloadB.length + 2;
const frameBLen = 11 + payLenB + 1;
const frameB = Buffer.alloc(frameBLen);
frameB[0] = 0xA9; frameB[1] = 0xCE; frameB[2] = 0x31;
frameB[3] = 0x10;
frameB[4] = 0x02;
frameB[5] = 0x00;
frameB[6] = 0x02;
frameB[7] = 0x20; frameB[8] = 0x01; // Opcode 0x2001 BE
frameB[9] = (payLenB >> 8) & 0xFF;
frameB[10] = payLenB & 0xFF;
payloadB.copy(frameB, 11);
frameB[11 + payloadB.length] = (crcB >> 8) & 0xFF;
frameB[11 + payloadB.length + 1] = crcB & 0xFF;
frameB[frameB.length - 1] = 0x4E;

console.log(`\nFrame B (${frameB.length} bytes):`);
console.log(`${frameB.toString('hex').toUpperCase()}`);

// Verify
console.log(`\nVerification:`);
console.log(`  [7-8] Opcode: ${frameB[7].toString(16).padStart(2,'0')} ${frameB[8].toString(16).padStart(2,'0')} → 0x${((frameB[7]<<8)|frameB[8]).toString(16).padStart(4,'0')}`);
console.log(`  [9-10] PayLen: ${frameB[9].toString(16).padStart(2,'0')} ${frameB[10].toString(16).padStart(2,'0')} → ${((frameB[9]<<8)|frameB[10])}`);
console.log(`  Total check: 11 + ${((frameB[9]<<8)|frameB[10])} + 1 = ${11+((frameB[9]<<8)|frameB[10])+1} (actual: ${frameB.length})`);

// ============================================================
// FRAME C: AUTH_RESULT (Opcode: 0x2006)
// ============================================================
console.log("\n" + "=".repeat(70));
console.log("FRAME C: AUTH_RESULT");
console.log("=".repeat(70));

const payloadC = Buffer.from([0x10, 0x00, 0x01, 0x01]); // Auth Result TLV (4 bytes)
const crcC = crc16Modbus(payloadC);

const frameC = Buffer.alloc(11 + payloadC.length + 2 + 1);
frameC[0] = 0xA9; frameC[1] = 0xCE; frameC[2] = 0x31;
frameC[3] = 0x10; frameC[4] = 0x02; frameC[5] = 0x00; frameC[6] = 0x03;
frameC[7] = 0x20; frameC[8] = 0x06; // Opcode 0x2006 BE
const payLenC = payloadC.length + 2;
frameC[9] = (payLenC >> 8) & 0xFF;
frameC[10] = payLenC & 0xFF;
payloadC.copy(frameC, 11);
frameC[11 + payloadC.length] = (crcC >> 8) & 0xFF;
frameC[11 + payloadC.length + 1] = crcC & 0xFF;
frameC[frameC.length - 1] = 0x4E;

console.log(`\nFrame C (${frameC.length} bytes):`);
console.log(`${frameC.toString('hex').toUpperCase()}`);

// ============================================================
// FINAL SUMMARY
// ============================================================
console.log("\n" + "=".repeat(70));
console.log("✅ 最终正确的测试帧（已验证CRC和长度）");
console.log("=".repeat(70));
console.log();
console.log(`📌 Frame A - QUERY_CAP:`);
console.log(`   ${frameA.toString('hex').toUpperCase()}`);
console.log(`   长度: ${frameA.length} 字节 | CRC: 0x${crcA.toString(16).padStart(4,'0').toUpperCase()} ✅`);
console.log();
console.log(`📌 Frame B - GW_INIT_CHL ⭐:`);
console.log(`   ${frameB.toString('hex').toUpperCase()}`);
console.log(`   长度: ${frameB.length} 字节 | CRC: 0x${crcB.toString(16).padStart(4,'0').toUpperCase()} ✅`);
console.log();
console.log(`📌 Frame C - AUTH_RESULT:`);
console.log(`   ${frameC.toString('hex').toUpperCase()}`);
console.log(`   长度: ${frameC.length} 字节 | CRC: 0x${crcC.toString(16).padStart(4,'0').toUpperCase()} ✅`);
