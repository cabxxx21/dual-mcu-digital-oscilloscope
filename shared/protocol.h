#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

// ------------------------------------------------------------
// Shared frame format (1036 byte, little-endian)
// Dipakai STM32 (C) dan ESP32 (C++). Harus identik kedua sisi.
// ------------------------------------------------------------

//! 1036-byte frame dari STM32 ke ESP32
typedef struct __attribute__((packed)) {
    uint8_t  sync0;          //!< Byte 0: 0xAA
    uint8_t  sync1;          //!< Byte 1: 0x55
    uint8_t  status;         //!< Byte 2: bit0-1 trig state (0 free-run, 1 triggered,
                             //!<                2 auto/not-triggered), bit2 ACQ_ON,
                             //!<                bit3 DROPPED_SINCE_LAST
    uint8_t  timebase;       //!< Byte 3: timebase index
    uint16_t frame_counter;  //!< Bytes 4-5: uint16 LE
    uint16_t trig_idx;       //!< Bytes 6-7: uint16 trigger index (0..511)
    uint8_t  cmd_ack;        //!< Byte 8: seq command terakhir yang diterapkan
    uint8_t  reserved;       //!< Byte 9: 0
    uint16_t samples[512];   //!< Bytes 10-1033: 512 sampel uint16 (12-bit rendah)
    uint16_t crc16;          //!< Bytes 1034-1035: CRC16 atas byte 0..1033
} frame_t;

//! Command frame (8 byte) dari ESP32 ke STM32
typedef struct __attribute__((packed)) {
    uint8_t  magic;      //!< Byte 0: 0xC3
    uint8_t  cmd_code;   //!< Byte 1: command code
    uint16_t arg;        //!< Bytes 2-3: argumen (little-endian)
    uint8_t  seq;        //!< Byte 4: sequence number
    uint8_t  reserved;   //!< Byte 5: 0
    uint16_t crc16;      //!< Bytes 6-7: CRC16 atas byte 0..5
} command_t;

//! Command codes (Phase 2)
#define CMD_SET_TIMEBASE    0x01
#define CMD_SET_TRIG_LEVEL  0x02
#define CMD_SET_TRIG_MODE   0x03  // rising/falling/free/auto
#define CMD_ACQ_ENABLE      0x04
#define CMD_REQUEST_SINGLE  0x05

#define PROTOCOL_FRAME_SIZE  ((size_t)sizeof(frame_t))
#define PROTOCOL_CMD_SIZE    ((size_t)sizeof(command_t))

//! CRC16-CCITT-FALSE: poly 0x1021, init 0xFFFF, no reflection, xorout 0.
//! Test vector: "123456789" -> 0x29B1
static inline uint16_t crc16_calculate(const uint8_t* data, size_t len)
{
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000)
                crc = (uint16_t)((crc << 1) ^ 0x1021);
            else
                crc = (uint16_t)(crc << 1);
        }
    }
    return crc;
}

static inline int frame_validate_crc(const frame_t* f)
{
    return crc16_calculate((const uint8_t*)f, PROTOCOL_FRAME_SIZE - 2) == f->crc16;
}

#endif /* PROTOCOL_H */