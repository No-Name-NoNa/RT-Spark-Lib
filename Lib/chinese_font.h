#pragma once

#include <stdint.h>

#define CHINESE_FONT24_WIDTH 24U
#define CHINESE_FONT24_HEIGHT 24U

typedef struct {
    uint32_t codepoint;
    const uint8_t *bitmap;
} ChineseGlyph24;

extern const uint8_t chinese_huan[];
extern const uint8_t chinese_jing[];
extern const uint8_t chinese_guang[];
extern const uint8_t chinese_qiang[];
extern const uint8_t chinese_du[];
extern const uint8_t chinese_ju[];
extern const uint8_t chinese_li[];
extern const uint8_t chinese_shu[];
extern const uint8_t chinese_ju_1[];

const uint8_t *ChineseFont24_FindBitmap(uint32_t codepoint);
