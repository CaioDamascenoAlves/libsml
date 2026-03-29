/**
 * Auto-generated ternary weights for Tox21 NR-AhR
 * Architecture: GNN 2-layer, hidden_dim=16
 * Quantization threshold: 0.3
 * Encoding: bitnet_pack16 format (00=-1, 01=0, 10=+1)
 */
#ifndef TOX21_TERNARY_H
#define TOX21_TERNARY_H

#include <stdint.h>

#define TOX21_NUM_ATOM_TYPES 32
#define TOX21_HIDDEN_DIM 16
#define TOX21_TARGET "NR-AhR"

/* W1: 32 x 16 = 512 weights */
static const uint32_t tox21_w1[32][1] = {
    { 0x55555155 },
    { 0x15555551 },
    { 0x15155591 },
    { 0x96525595 },
    { 0x69995555 },
    { 0x9659552A },
    { 0x44155451 },
    { 0x05125061 },
    { 0x91541A49 },
    { 0x86555246 },
    { 0x99551954 },
    { 0x96545555 },
    { 0x54555544 },
    { 0x15564144 },
    { 0x99555955 },
    { 0x29564055 },
    { 0x41565655 },
    { 0x60655951 },
    { 0x91585255 },
    { 0x15455551 },
    { 0x51555555 },
    { 0x54551995 },
    { 0x16152545 },
    { 0x165A4551 },
    { 0x55165155 },
    { 0x56591916 },
    { 0x45196155 },
    { 0xA5456915 },
    { 0x99455551 },
    { 0xA5919956 },
    { 0x91555555 },
    { 0x95591545 },
};

/* W2: 16 x 1 = 16 weights */
static const uint32_t tox21_w2[1] = { 0x04659060 };

static const float tox21_b2 = -1.820482f;

#endif /* TOX21_TERNARY_H */
