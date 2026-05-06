/**
 * Touch protocol test frame generator.
 * CRC: CRC-16/Modbus (poly=0x8005, init=0xFFFF, no-reflect)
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

function buildFrame(seq, opcode, flags, payload) {
    const pay_crc_len = payload.length + 2;   // payload + 2-byte CRC
    const hdr = Buffer.from([
        0xA9, 0xCE, 0x31, 0x10, 0x02, flags, seq,
        (opcode >> 8) & 0xFF, opcode & 0xFF,               // opcode BE: high byte first
        (pay_crc_len >> 8) & 0xFF, pay_crc_len & 0xFF,    // pay_len BE
    ]);
    const body = Buffer.concat([hdr.slice(11), payload]);
    const crc  = crc16_modbus(body);
    const crcBuf = Buffer.alloc(2);
    crcBuf.writeUInt16BE(crc, 0);                        // CRC BE
    return Buffer.concat([hdr, payload, crcBuf, Buffer.from([0x4E])]);
}

function hexify(buf) {
    return buf.toString('hex').toUpperCase().match(/.{2}/g).join('-');
}

// ─── Frame A: QUERY_CAP (opcode 0x2000, seq=1) ────────────────────────────
const payloadA = Buffer.from([0x0F, 0x01]);
const frameA    = buildFrame(1, 0x2000, 0x00, payloadA);
console.log('=== Frame A: QUERY_CAP (查询设备能力) ===');
console.log('  Hex: ' + hexify(frameA));
console.log();

// ─── Frame B: GW_INIT_CHL (opcode 0x2001, seq=2) ───────────────────────────
// Nonce_GW: 16 random bytes
const nonceGW = crypto.randomBytes(16);
console.log('Nonce_GW (16 bytes): ' + hexify(nonceGW));

// ECDH ephemeral key (P-256) — replace with your real gateway ephemeral pubkey
// Format: 0x04 || X[32] || Y[32]  (33 bytes uncompressed)
const ecdh = crypto.createECDH('prime256v1');
ecdh.generateKeys();
const pubX = ecdh.getPublicKey();   // 65 bytes (04 || X || Y) — take last 64
const pubGW_EPH = Buffer.concat([Buffer.from([0x04]), pubX.slice(1, 33), pubX.slice(33, 65)]);
console.log('Pub_GW_EPH (33 bytes): ' + hexify(pubGW_EPH));

// Build TLV payload
const tlvNonce = Buffer.concat([Buffer.from([0x01, 0x10]), nonceGW]);
const tlvPub   = Buffer.concat([Buffer.from([0x0D, 0x21]), pubGW_EPH]);
const payloadB  = Buffer.concat([tlvNonce, tlvPub]);

console.log('Payload B (' + payloadB.length + ' bytes): ' + hexify(payloadB));
const frameB = buildFrame(2, 0x2001, 0x00, payloadB);
console.log('Frame B (GW_INIT_CHL): ' + hexify(frameB));
console.log();

// ─── Frame C: AUTH_RESULT success (opcode 0x2006, seq=3) ─────────────────
const payloadC = Buffer.from([0x10, 0x01, 0x01]);
const frameC   = buildFrame(3, 0x2006, 0x00, payloadC);
console.log('=== Frame C: AUTH_RESULT (认证结果=成功) ===');
console.log('  Hex: ' + hexify(frameC));
console.log();

// ─── Summary ───────────────────────────────────────────────────────────────
console.log('=' .repeat(70));
console.log('  COPY BELOW FRAMES INTO nRF Connect (Write Without Response)');
console.log('=' .repeat(70));
console.log();
console.log('Frame A (QUERY_CAP):    ' + hexify(frameA));
console.log('Frame B (GW_INIT_CHL): ' + hexify(frameB));
console.log('Frame C (AUTH_RESULT): ' + hexify(frameC));
console.log();
console.log('NOTE: Frame B uses a freshly generated ECDH P-256 ephemeral pubkey.');
console.log('      Run this script again after reconnecting to get a new key.');
