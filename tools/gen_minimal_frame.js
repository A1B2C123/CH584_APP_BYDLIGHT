// Generate MINIMAL test frame for GW_INIT_CHL
// This version uses shortest possible payload to avoid copy-paste errors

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
console.log("MINIMAL FRAME B - FOR TESTING BLE TRANSPORT");
console.log("=".repeat(70));

// Minimal payload: Only Nonce_GW (required), skip optional fields
const payloadMin = [];

// TLV 1: Nonce_GW only (Type=0x01, Len=16)
payloadMin.push(0x01); // Type
payloadMin.push(0x00, 0x10); // Length BE = 16
// Use simple nonce: all 0xAA for easy verification
for (let i = 0; i < 16; i++) payloadMin.push(0xAA);

console.log(`Minimal payload length: ${payloadMin.length} bytes`);

// Calculate CRC
const crcMin = crc16Modbus(payloadMin);
console.log(`CRC16: 0x${crcMin.toString(16).padStart(4,'0').toUpperCase()}`);

const payLenMin = payloadMin.length + 2;
const totalLenMin = 11 + payLenMin + 1;

console.log(`PayLen: ${payLenMin}`);
console.log(`Total frame: ${totalLenMin} bytes`);

// Build frame
const frameMin = [];
frameMin.push(0xA9, 0xCE, 0x31); // Header
frameMin.push(0x10);             // Ver
frameMin.push(0x02);             // BizID
frameMin.push(0x00);             // Flags
frameMin.push(0x02);             // SeqID
frameMin.push(0x20, 0x01);       // Opcode 0x2001 BE
frameMin.push((payLenMin >> 8) & 0xFF, payLenMin & 0xFF); // PayLen BE
for (let b of payloadMin) frameMin.push(b);
frameMin.push((crcMin >> 8) & 0xFF, crcMin & 0xFF); // CRC BE
frameMin.push(0x4E);             // Tail

const hexStr = frameMin.map(b => b.toString(16).padStart(2,'0').toUpperCase()).join('');
console.log(`\n=== MINIMAL FRAME B (${frameMin.length} bytes) ===`);
console.log(hexStr);
console.log(`\nHex string length: ${hexStr.length} characters`);
