// Verify the exact hex string provided by user
const userStr = "A9CE31100200022001003D01001091521B46372677E77E7906AE8763BF6D90D0021036B17D1F2E12C4247F8BCE6E139A6753085A3AC77FB144A253CA40BFC180B5D0E0F000101D9AA4E";

console.log("=".repeat(70));
console.log("VERIFYING USER'S HEX STRING");
console.log("=".repeat(70));
console.log(`String length: ${userStr.length} characters`);
console.log(`Byte count: ${userStr.length / 2} bytes`);
console.log();

// Convert to byte array
const bytes = [];
for (let i = 0; i < userStr.length; i += 2) {
    bytes.push(parseInt(userStr.substr(i, 2), 16));
}

// Parse structure
console.log("--- HEADER ---");
console.log(`[0-2]   Header:    ${bytes[0].toString(16).padStart(2,'0')} ${bytes[1].toString(16).padStart(2,'0')} ${bytes[2].toString(16).padStart(2,'0')} ${bytes[0]===0xA9 && bytes[1]===0xCE && bytes[2]===0x31 ? '✅' : '❌'}`);
console.log(`[3]     Ver:       ${bytes[3].toString(16).padStart(2,'0')} ${bytes[3]===0x10 ? '✅' : '❌'}`);
console.log(`[4]     BizID:     ${bytes[4].toString(16).padStart(2,'0')} ${bytes[4]===0x02 ? '✅' : '❌'}`);
console.log(`[5]     Flags:     ${bytes[5].toString(16).padStart(2,'0')}`);
console.log(`[6]     SeqID:     ${bytes[6].toString(16).padStart(2,'0')}`);

const opcode = (bytes[7] << 8) | bytes[8];
console.log(`[7-8]   Opcode:    ${bytes[7].toString(16).padStart(2,'0')} ${bytes[8].toString(16).padStart(2,'0')} = 0x${opcode.toString(16).padStart(4,'0')} ${opcode===0x2001 ? '✅' : '❌'}`);

const payLen = (bytes[9] << 8) | bytes[10];
console.log(`[9-10]  PayLen:    ${bytes[9].toString(16).padStart(2,'0')} ${bytes[10].toString(16).padStart(2,'0')} = ${payLen} ${payLen===61 ? '✅' : '❌'}`);

// Calculate expected total
const totalExpected = 11 + payLen + 1;
console.log(`\nExpected total: 11 + ${payLen} + 1 = ${totalExpected}`);
console.log(`Actual length:  ${bytes.length} bytes`);
console.log(`Match: ${bytes.length === totalExpected ? '✅ YES!' : '❌ NO! Diff=' + (bytes.length - totalExpected)}`);

// Parse TLVs starting at offset 11
console.log("\n--- PAYLOAD (starting at offset 11) ---");
let pos = 11;
let tlvNum = 0;

while (pos < bytes.length - 3) { // exclude CRC and tail
    tlvNum++;
    const tType = bytes[pos];
    const tLen = (bytes[pos+1] << 8) | bytes[pos+2];
    const tValue = bytes.slice(pos+3, pos+3+tLen);

    console.log(`\nTLV${tlvNum}: Type=0x${tType.toString(16).padStart(2,'0')} Len=${tLen}`);
    console.log(`  Raw: [${bytes.slice(pos, pos+3+tLen).map(b=>b.toString(16).padStart(2,'0')).join(' ')}]`);

    // Verify against expected values
    if (tType === 0x01) {
        console.log(`  → Nonce_GW (${tLen} bytes) ${tLen===16 ? '✅' : '❌ expect 16'}`);
    } else if (tType === 0x0D) {
        console.log(`  → PUB_GW_EPH (${tLen} bytes) ${tLen===33 ? '✅' : '❌ expect 33'}`);
    } else if (tType === 0x0F) {
        console.log(`  → Suites (${tLen} bytes) ${tLen===1 ? '✅' : '❌ expect 1'} ${tValue[0]===0x01 ? '(AES-GCM)' : ''}`);
    }

    pos += 3 + tLen;
}

// CRC and Tail
console.log("\n--- CRC & TAIL ---");
const crcPos = pos;
const crcVal = (bytes[crcPos] << 8) | bytes[crcPos+1];
const tail = bytes[crcPos+2];
console.log(`CRC at [${crcPos}-${crcPos+1}]: ${bytes[crcPos].toString(16).padStart(2,'0')} ${bytes[crcPos+1].toString(16).padStart(2,'0')} = 0x${crcVal.toString(16).padStart(4,'0')}`);
console.log(`Tail at [${crcPos+2}]: ${tail.toString(16).padStart(2,'0')} ${tail===0x4E ? '✅' : '❌'}`);

// Calculate CRC to verify
function crc16Modbus(data) {
    let crc = 0xFFFF;
    for (let byte of data) {
        crc ^= byte;
        for (let i = 0; i < 8; i++) {
            crc = (crc & 1) ? ((crc >>> 1) ^ 0xA001) : (crc >>> 1);
        }
    }
    return crc & 0xFFFF;
}

const payloadBytes = bytes.slice(11, crcPos);
const calcCRC = crc16Modbus(payloadBytes);
console.log(`\nCRC Verification:`);
console.log(`  Calculated: 0x${calcCRC.toString(16).padStart(4,'0').toUpperCase()}`);
console.log(`  In frame:   0x${crcVal.toString(16).padStart(4,'0').toUpperCase()}`);
console.log(`  Match: ${calcCRC === crcVal ? '✅ YES!' : '❌ NO!'}`);

// Summary
console.log("\n" + "=".repeat(70));
if (bytes.length === 73 && opcode === 0x2001 && payLen === 61 && calcCRC === crcVal && tail === 0x4E) {
    console.log("✅✅✅ FRAME IS COMPLETELY CORRECT! ✅✅✅");
    console.log("This string should work! Send it to nRF Connect!");
} else {
    console.log("❌ FRAME HAS ERRORS - see details above");
}
console.log("=".repeat(70));
