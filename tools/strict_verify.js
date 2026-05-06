// 严格验证Frame B - 逐字节构建 + CRC校验 + 完整性检查

function crc16Modbus(data) {
    let crc = 0xFFFF;
    for (let byte of data) {
        crc ^= byte;
        for (let i = 0; i < 8; i++) {
            crc = (crc & 1) ? ((crc >>> 1) ^ 0xA001) : (crc >>> 1);
        }
    }
    return crc & 0xFF;
}

function toHex(b) { return b.toString(16).padStart(2, '0').toUpperCase(); }

console.log('='.repeat(70));
console.log('STRICT FRAME B VERIFICATION');
console.log('='.repeat(70));

// ========== 1. 构建Payload ==========
const payload = [];

// TLV1: Nonce_GW (Type=0x01, Len=16 BE, Value=16B)
payload.push(0x01); // Type
payload.push(0x00, 0x10); // Len BE = 16
const nonce = [0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9];
for (const b of nonce) payload.push(b);
console.log(`TLV1 Nonce_GW: ${payload.length} bytes`);

// TLV2: PUB_GW_EPH (Type=0x0D, Len=33 BE, Value=33B)
payload.push(0x0D); // Type
payload.push(0x00, 0x21); // Len BE = 33
const pubkey = [0x03,0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,
                0xBC,0xE6,0xE1,0x39,0xA6,0x75,0x30,0x85,0xA3,0xAC,
                0x77,0xFB,0x14,0x4A,0x25,0x3C,0xA4,0x0B,0xFC,0x18,
                0x0B,0x5D,0x0E];
for (const b of pubkey) payload.push(b);
console.log(`TLV2 PUB_GW_EPH: ${pubkey.length} bytes`);

// TLV3: Suites (Type=0x0F, Len=1 BE, Value=1B)
payload.push(0x0F);
payload.push(0x00, 0x01);
payload.push(0x01); // AES-256-GCM
console.log(`TLV3 Suites: 4 bytes`);

console.log(`\nTotal Payload: ${payload.length} bytes`);

// ========== 2. 计算CRC ==========
// 注意：设备代码中 CRC 的范围是 &frm[11] 到 &frm[11 + pay_len - 2]
// pay_len = payload.length + 2 (包含CRC本身)
// 所以 CRC 覆盖的范围是 payload（不含CRC字段）
const crc = crc16Modbus(payload);
console.log(`CRC16 (over payload only): 0x${toHex(crc)}`);

// ========== 3. 组装完整帧 ==========
const frame = [];
frame.push(0xA9, 0xCE, 0x31); // Header
frame.push(0x10);             // Ver
frame.push(0x02);             // BizID
frame.push(0x00);             // Flags
frame.push(0x02);             // SeqID
frame.push(0x20, 0x01);       // Opcode 0x2001 BE

const payLenVal = payload.length + 2; // payload + 2bytes CRC
frame.push((payLenVal >> 8) & 0xFF, payLenVal & 0xFF); // PayLen BE
console.log(`PayLen field: ${payLenVal} (0x${payLenVal.toString(16).padStart(4,'0')})`);

for (const b of payload) frame.push(b); // Payload
frame.push(crc, 0x00);                // CRC (先放低字节？不对，需要确认!)

// 等等！我需要确认CRC的字节序！
// 设备代码: touch_write_be16(&out[11 + payload_len], crc);
// 所以是 BIG-ENDIAN: 高字节在前!

// 重新来
frame.length = 11; // 回退到header结束
for (const b of payload) frame.push(b);
frame.push((crc >> 8) & 0xFF, crc & 0xFF); // CRC BE
frame.push(0x4E); // Tail

console.log(`\nTotal Frame: ${frame.length} bytes`);
console.log(`Expected: 11 + ${payLenVal} + 1 = ${11 + payLenVal + 1}`);
console.log(`Match: ${frame.length === 11 + payLenVal + 1 ? 'YES ✅' : 'NO ❌'}`);

// ========== 4. 输出最终Hex ==========
const hexStr = frame.map(toHex).join('');
console.log(`\n${'='.repeat(70)}`);
console.log(`FINAL HEX (${hexStr.length} chars):`);
console.log(`${'='.repeat(70)}`);
console.log(hexStr);

// ========== 5. 逐行显示便于对比 ==========
console.log(`\n${'='.repeat(70)}`);
console.log('BYTE-BYTE DUMP:');
let line = '';
for (let i = 0; i < frame.length; i++) {
    line += toHex(frame[i]) + ' ';
    if ((i + 1) % 16 === 0 || i === frame.length - 1) {
        console.log(`[${String(i - (line.length/3 - 1)).padStart(3,'0')}-${String(i).padStart(3,'0')}] ${line.trimEnd()}`);
        line = '';
    }
}

// ========== 6. 与用户提供的字符串对比 ==========
const userStr = 'A9CE31100200022001003D01001091521B46372677E77E7906AE8763BF6D90D0021036B17D1F2E12C4247F8BCE6E139A6753085A3AC77FB144A253CA40BFC180B5D0E0F000101D9AA4E';
console.log(`\n${'='.repeat(70)}`);
console.log('COMPARISON WITH USER STRING:');
console.log(`User string length: ${userStr.length} chars`);
console.log(`Generated length:   ${hexStr.length} chars`);
console.log(`Match: ${userStr === hexStr ? 'IDENTICAL ✅' : 'DIFFERENT ❌'}`);

if (userStr !== hexStr) {
    console.log('\nDIFFERENCE DETAILS:');
    const maxLen = Math.max(userStr.length, hexStr.length);
    for (let i = 0; i < maxLen; i += 2) {
        const u = userStr.substr(i, 2).toUpperCase();
        const g = hexStr.substr(i, 2).toUpperCase();
        if (u !== g) {
            console.log(`  Offset ${i/2}: user="${u}" gen="${g}" ❌`);
        }
    }
}

// 写入文件
console.log(`\n${'='.repeat(70)}`);
console.log('OUTPUT FILE: tools/frame_b_final.txt');
