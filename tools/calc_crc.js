// Simple CRC calculator - run in browser console or Node.js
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

// Frame A payload
const payloadA = [0x0F, 0x00, 0x01, 0x01];
console.log("Frame A CRC:", crc16Modbus(payloadA).toString(16).toUpperCase().padStart(4,'0'));

// Frame B payload construction
const nonceGW = [0x91,0x52,0x1B,0x46,0x37,0x26,0x77,0xE7,0x7E,0x90,0x6A,0xE8,0x76,0x3B,0xF6,0xD9];
const pubGWEPH = [0x03,0x6B,0x17,0xD1,0xF2,0xE1,0x2C,0x42,0x47,0xF8,0xBC,0xE6,0xE1,0x39,0xA6,0x75,0x30,0x85,0xA3,0xAC,0x77,0xFB,0x14,0x4A,0x25,0x3C,0xA4,0x0B,0xFC,0x18,0x0B,0x5D,0x0E];

// TLV encoding
const tlv1 = [0x01, 0x00, 0x10, ...nonceGW]; // Type + Len(BE) + Value
const tlv2 = [0x0D, 0x00, 0x21, ...pubGWEPH];
const tlv3 = [0x0F, 0x00, 0x01, 0x01];

const payloadB = [...tlv1, ...tlv2, ...tlv3];
console.log("Frame B payload length:", payloadB.length);
console.log("Frame B CRC:", crc16Modbus(payloadB).toString(16).toUpperCase().padStart(4,'0'));
console.log("PayLen should be:", payloadB.length + 2);
console.log("Total frame length should be:", 11 + (payloadB.length + 2) + 1);

// Build complete frame B hex string
function toHex(arr) { return arr.map(b => b.toString(16).padStart(2,'0').toUpperCase()).join(''); }

const crcB = crc16Modbus(payloadB);
const frameB = [
    0xA9, 0xCE, 0x31, // Header
    0x10,             // Ver
    0x02,             // BizID
    0x00,             // Flags
    0x02,             // SeqID
    0x20, 0x01,       // Opcode 0x2001 BE
    ((payloadB.length+2) >> 8) & 0xFF,  // PayLen high
    (payloadB.length+2) & 0xFF,         // PayLen low
    ...payloadB,     // Payload
    (crcB >> 8) & 0xFF,  // CRC high
    crcB & 0xFF,         // CRC low
    0x4E              // Tail
];

console.log("\nComplete Frame B (" + frameB.length + " bytes):");
console.log(toHex(frameB));

// Frame C
const payloadC = [0x10, 0x00, 0x01, 0x01];
const crcC = crc16Modbus(payloadC);
console.log("\nFrame C CRC:", crcC.toString(16).toUpperCase().padStart(4,'0'));
