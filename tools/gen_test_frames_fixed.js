/**
 * Touch protocol test frame generator (FIXED - Big Endian).
 * CRC: CRC-16/Modbus (poly=0x8005, init=0xFFFF, no-reflect)
 * 
 * Fixed issues:
 *   1. Opcode and Payload Length now use BIG ENDIAN (BE) format
 *   2. ECDH public key uses COMPRESSED format (33 bytes)
 *   3. Version field set to 0x10 (v1.0)
 */

const crypto = require('crypto');

function crc16_modbus(data) {
    let crc = 0xFFFF;
    for (const b of data) {
        crc ^= b;
        for (let i = 0; i < 8; i++) {
            crc = (crc & 1) ? ((crc >> 1) ^ 0xA001) : (crc >> 1);
        }
    }
    return crc & 0xFFFF;
}

/**
 * Build frame with BIG ENDIAN opcode and payload length.
 * Frame format:
 *   [0-2]   Header: A9 CE 31
 *   [3]     Flags
 *   [4]     Sequence number
 *   [5]     Version (0x10 = v1.0)
 *   [6-7]   Opcode (BIG ENDIAN!)
 *   [8-9]   Payload Length + 2 (BIG ENDIAN!)  [+2 for CRC]
 *   [10..]  Payload data
 *   [..-2]  CRC16 (BIG ENDIAN)
 *   [-1]    Tail: 0x4E
 */
function buildFrame(seq, opcode, flags, version, payload) {
    const payLen = payload.length + 2;  // +2 for CRC
    
    const hdr = Buffer.from([
        0xA9, 0xCE, 0x31,           // Header (3 bytes)
        flags,                       // Flags (1 byte)
        seq,                         // Sequence (1 byte)
        version,                     // Version (1 byte) - FIXED: was missing!
        (opcode >> 8) & 0xFF,         // Opcode HIGH byte (BE) - FIXED!
        opcode & 0xFF,               // Opcode LOW byte (BE) - FIXED!
        (payLen >> 8) & 0xFF,        // Payload Length HIGH byte (BE) - FIXED!
        payLen & 0xFF                // Payload Length LOW byte (BE) - FIXED!
    ]);
    
    // CRC covers payload only (not header)
    const crc = crc16_modbus(payload);
    
    return Buffer.concat([
        hdr,
        payload,
        Buffer.from([(crc >> 8) & 0xFF, crc & 0xFF]),  // CRC16 (BE)
        Buffer.from([0x4E])                             // Tail
    ]);
}

function hexify(buf) {
    return buf.toString('hex').toUpperCase().match(/.{2}/g).join('-');
}

// ════════════════════════════════════════════════════════════════════════════
// Frame A: QUERY_CAP (opcode 0x2000, seq=1)
// ════════════════════════════════════════════════════════════════════════════
const payloadA = Buffer.from([0x0F, 0x01]);  // TLV: Suites=1
const frameA = buildFrame(1, 0x2000, 0x10, 0x10, payloadA);

console.log('=== Frame A: QUERY_CAP (查询设备能力) ===');
console.log('  Length:', frameA.length, 'bytes');
console.log('  Hex:   ' + hexify(frameA));
console.log('  Expected opcode at [6-7]: 20 00 (BE)');
console.log('  Actual opcode at [6-7]:', frameA.slice(6, 8).toString('hex'));
console.log();

// ════════════════════════════════════════════════════════════════════════════
// Frame B: GW_INIT_CHL (opcode 0x2001, seq=2)
// ════════════════════════════════════════════════════════════════════════════

// Nonce_GW: 16 random bytes
const nonceGW = crypto.randomBytes(16);
console.log('Nonce_GW (hex): ' + hexify(nonceGW));

// ECDH ephemeral key (P-256) — generate compressed point
const ecdh = crypto.createECDH('prime256v1');
ecdh.generateKeys();
const pubUncompressed = ecdh.getPublicKey(null, 'uncompressed');  // 65 bytes: 04 || X(32) || Y(32)

// Convert to compressed format (33 bytes): 02 or 03 || X(32)
const x = pubUncompressed.slice(1, 33);  // X coordinate (32 bytes)
const y = pubUncompressed.slice(33, 65); // Y coordinate (32 bytes)
const prefix = (y[y.length - 1] & 1) ? 0x03 : 0x02;  // 0x03 if y is odd, 0x02 if even
const pubGW_EPH_Compressed = Buffer.concat([Buffer.from([prefix]), x]);

console.log('Pub_GW_EPH compressed (hex): ' + hexify(pubGW_EPH_Compressed));
console.log('  Format: ' + (prefix === 0x02 ? 'Even-Y (0x02)' : 'Odd-Y (0x03)'));

// Build TLV payload for GW_INIT_CHL
const tlvNonce = Buffer.concat([
    Buffer.from([0x01, 0x10]),  // Type=Nonce_GW, Length=16
    nonceGW                     // Value (16 bytes)
]);

const tlvPubKey = Buffer.concat([
    Buffer.from([0x0D, 0x21]),  // Type=PUB_GW_EPH, Length=33
    pubGW_EPH_Compressed        // Value (33 bytes compressed)
]);

const payloadB = Buffer.concat([tlvNonce, tlvPubKey]);
const frameB = buildFrame(2, 0x2001, 0x00, 0x10, payloadB);

console.log();
console.log('=== Frame B: GW_INIT_CHL (GW初始化信道) ===');
console.log('  Length:', frameB.length, 'bytes');
console.log('  Hex:   ' + hexify(frameB));
console.log('  Expected opcode at [6-7]: 20 01 (BE)');
console.log('  Actual opcode at [6-7]:', frameB.slice(6, 8).toString('hex'));
console.log();

// ════════════════════════════════════════════════════════════════════════════
// Frame C: AUTH_RESULT success (opcode 0x2006, seq=3)
// ════════════════════════════════════════════════════════════════════════════
const payloadC = Buffer.from([0x10, 0x01, 0x01]);  // TLV: AUTH_RESULT=success
const frameC = buildFrame(3, 0x2006, 0x00, 0x10, payloadC);

console.log('=== Frame C: AUTH_RESULT (认证结果=成功) ===');
console.log('  Length:', frameC.length, 'bytes');
console.log('  Hex:   ' + hexify(frameC));
console.log('  Expected opcode at [6-7]: 20 06 (BE)');
console.log('  Actual opcode at [6-7]:', frameC.slice(6, 8).toString('hex'));
console.log();

// ════════════════════════════════════════════════════════════════════════════
// Summary - Ready to copy into nRF Connect
// ════════════════════════════════════════════════════════════════════════════
console.log('═'.repeat(70));
console.log('  📋 COPY BELOW FRAMES INTO nRF Connect (Write Without Response)');
console.log('═'.repeat(70));
console.log();
console.log('📌 Frame A (QUERY_CAP) - 17 bytes:');
console.log('   ' + hexify(frameA));
console.log();
console.log('📌 Frame B (GW_INIT_CHL) - ' + frameB.length + ' bytes:');
console.log('   ' + hexify(frameB));
console.log();
console.log('📌 Frame C (AUTH_RESULT) - 19 bytes:');
console.log('   ' + hexify(frameC));
console.log();
console.log('═'.repeat(70));
console.log('  📝 INSTRUCTIONS');
console.log('═'.repeat(70));
console.log('1. Connect to device in nRF Connect');
console.log('2. Enable Notify on characteristic 0x0021 or 0x0022 (CCCD write 0100)');
console.log('3. Send Frame A → wait for DEV_CAP_RESP notification');
console.log('4. Send Frame B → wait ~40s for DEV_AUTH_RESP notification');
console.log('5. Send Frame C → complete handshake');
console.log();
console.log('⚠️  NOTE: Frame B contains a random ECDH key.');
console.log('       Run this script again after reconnecting to get a new key.');
console.log('       Each connection should use a fresh ephemeral keypair.');
