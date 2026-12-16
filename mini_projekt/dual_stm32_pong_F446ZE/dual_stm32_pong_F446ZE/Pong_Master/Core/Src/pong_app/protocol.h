#ifndef PROTOCOL_H
#define PROTOCOL_H
#include <stdint.h>
#include <stdbool.h>
#include "game_engine.h"
#define UART_SOF1 0xAAu
#define UART_SOF2 0x55u
#define INPUT_PACKET_SIZE 6u
#define STATE_PACKET_SIZE 13u

typedef struct { uint8_t paddle_y, flags, seq; } InputPacket;
typedef struct { uint8_t bytes[STATE_PACKET_SIZE]; uint8_t used; uint8_t sync; uint8_t expected; } ProtocolParser;
uint8_t Protocol_Crc8(const uint8_t *data, uint16_t len);
uint8_t Protocol_EncodeInput(const InputPacket *p, uint8_t out[INPUT_PACKET_SIZE]);
uint8_t Protocol_EncodeState(const GameState *s, uint8_t seq, uint8_t out[STATE_PACKET_SIZE]);
bool Protocol_DecodeInput(const uint8_t *buf, uint16_t len, InputPacket *out);
bool Protocol_DecodeState(const uint8_t *buf, uint16_t len, GameState *out);
void ProtocolParser_Init(ProtocolParser *p, uint8_t expected_packet_size);
bool ProtocolParser_Push(ProtocolParser *p, uint8_t byte, uint8_t *packet, uint8_t *packet_len);
#endif
