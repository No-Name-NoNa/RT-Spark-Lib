#include "lcd.h"
#include "font.h"
#include "chinese_font.h"

static uint8_t LCD_UTF8_DecodeOne(const uint8_t *s, uint32_t *codepoint) {
    uint8_t c0 = s[0];

    if (c0 < 0x80U) {
        *codepoint = c0;
        return 1U;
    }

    if ((c0 & 0xE0U) == 0xC0U) {
        uint8_t c1 = s[1];
        if ((c1 & 0xC0U) != 0x80U) {
            *codepoint = '?';
            return 1U;
        }
        *codepoint = ((uint32_t) (c0 & 0x1FU) << 6U) | (uint32_t) (c1 & 0x3FU);
        if (*codepoint < 0x80U) {
            *codepoint = '?';
            return 1U;
        }
        return 2U;
    }

    if ((c0 & 0xF0U) == 0xE0U) {
        uint8_t c1 = s[1];
        uint8_t c2 = s[2];
        if (((c1 & 0xC0U) != 0x80U) || ((c2 & 0xC0U) != 0x80U)) {
            *codepoint = '?';
            return 1U;
        }
        *codepoint = ((uint32_t) (c0 & 0x0FU) << 12U) |
                     ((uint32_t) (c1 & 0x3FU) << 6U) |
                     (uint32_t) (c2 & 0x3FU);
        if ((*codepoint < 0x800U) || (*codepoint >= 0xD800U && *codepoint <= 0xDFFFU)) {
            *codepoint = '?';
            return 1U;
        }
        return 3U;
    }

    if ((c0 & 0xF8U) == 0xF0U) {
        uint8_t c1 = s[1];
        uint8_t c2 = s[2];
        uint8_t c3 = s[3];
        if (((c1 & 0xC0U) != 0x80U) || ((c2 & 0xC0U) != 0x80U) || ((c3 & 0xC0U) != 0x80U)) {
            *codepoint = '?';
            return 1U;
        }
        *codepoint = ((uint32_t) (c0 & 0x07U) << 18U) |
                     ((uint32_t) (c1 & 0x3FU) << 12U) |
                     ((uint32_t) (c2 & 0x3FU) << 6U) |
                     (uint32_t) (c3 & 0x3FU);
        if ((*codepoint < 0x10000U) || (*codepoint > 0x10FFFFU)) {
            *codepoint = '?';
            return 1U;
        }
        return 4U;
    }

    *codepoint = '?';
    return 1U;
}

/* =====================================================================
 * 核心地址定义 (FSMC Bank3, 8位总线, A18作为DCX)
 *
 * Bank3 基地址 = 0x68000000
 * A18 偏移     = 2^18 = 0x40000
 *
 * 写命令(A18=0): 任意 0x68000000~0x6803FFFF 地址均可, 用 0x6803FFFE
 * 写数据(A18=1): 任意 0x68040000~0x6807FFFF 地址均可, 用 0x68040000
 *
 * 官方驱动用结构体: 基地址=0x6803FFFE, _u8_REG在偏移0(=0x6803FFFE, A18=0),
 *                   _u8_RAM在偏移2(=0x68040000, A18=1). 巧妙利用地址跨界.
 * ===================================================================== */

#define LCD_CMD_ADDR (*(volatile uint8_t *)0x6803FFFE)     /* A18=0: 命令 */
#define LCD_DATA8_ADDR (*(volatile uint8_t *)0x68040000)   /* A18=1: 8位数据 */
#define LCD_DATA16_ADDR (*(volatile uint16_t *)0x68040000) /* A18=1: 16位数据 */

/**
 * 写入 8 位命令到 LCD 控制器。
 *
 * @param reg  要写入的 8 位命令（A18=0）
 */
static void LCD_WR_REG(uint8_t reg) {
    LCD_CMD_ADDR = reg;
}

/**
 * 写入 8 位数据到 LCD 数据口。
 *
 * @param data8 要写入的 8 位数据（A18=1）
 */
static void LCD_WR_DATA8(uint8_t data8) {
    LCD_DATA8_ADDR = data8;
}

/**
 * 写入 16 位数据到 LCD 数据口。
 *
 * @param data16 要写入的 16 位数据（A18=1）
 */
static void LCD_WR_DATA16(uint16_t data16) {
    LCD_DATA16_ADDR = data16;
}

/**
 * 打开 LCD 背光（将 BL 引脚拉高）。
 */
static void LCD_BL_ON(void) {
    HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_SET);
}

/**
 * 硬件复位：切换 RST 引脚。
 */
static void LCD_Reset(void) {
    HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(100);
    HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(100);
}


void LCD_Init(void) {
    LCD_Reset();
    HAL_Delay(100);

    /* Memory Data Access Control */
    LCD_WR_REG(0x36);
    LCD_WR_DATA8(0x00);

    /* Interface Pixel Format: 0x65 */
    LCD_WR_REG(0x3A);
    LCD_WR_DATA8(0x65);

    /* Porch Setting */
    LCD_WR_REG(0xB2);
    LCD_WR_DATA8(0x0C);
    LCD_WR_DATA8(0x0C);
    LCD_WR_DATA8(0x00);
    LCD_WR_DATA8(0x33);
    LCD_WR_DATA8(0x33);

    /* Gate Control */
    LCD_WR_REG(0xB7);
    LCD_WR_DATA8(0x35);

    /* VCOM Setting */
    LCD_WR_REG(0xBB);
    LCD_WR_DATA8(0x37);

    /* LCM Control */
    LCD_WR_REG(0xC0);
    LCD_WR_DATA8(0x2C);

    /* VDV and VRH Command Enable */
    LCD_WR_REG(0xC2);
    LCD_WR_DATA8(0x01);

    /* VRH Set */
    LCD_WR_REG(0xC3);
    LCD_WR_DATA8(0x12);

    /* VDV Set */
    LCD_WR_REG(0xC4);
    LCD_WR_DATA8(0x20);

    /* Frame Rate Control in Normal Mode */
    LCD_WR_REG(0xC6);
    LCD_WR_DATA8(0x0F);

    /* Power Control 1 */
    LCD_WR_REG(0xD0);
    LCD_WR_DATA8(0xA4);
    LCD_WR_DATA8(0xA1);

    /* Positive Voltage Gamma Control */
    LCD_WR_REG(0xE0);
    LCD_WR_DATA8(0xD0);
    LCD_WR_DATA8(0x04);
    LCD_WR_DATA8(0x0D);
    LCD_WR_DATA8(0x11);
    LCD_WR_DATA8(0x13);
    LCD_WR_DATA8(0x2B);
    LCD_WR_DATA8(0x3F);
    LCD_WR_DATA8(0x54);
    LCD_WR_DATA8(0x4C);
    LCD_WR_DATA8(0x18);
    LCD_WR_DATA8(0x0D);
    LCD_WR_DATA8(0x0B);
    LCD_WR_DATA8(0x1F);
    LCD_WR_DATA8(0x23);

    /* Negative Voltage Gamma Control */
    LCD_WR_REG(0xE1);
    LCD_WR_DATA8(0xD0);
    LCD_WR_DATA8(0x04);
    LCD_WR_DATA8(0x0C);
    LCD_WR_DATA8(0x11);
    LCD_WR_DATA8(0x13);
    LCD_WR_DATA8(0x2C);
    LCD_WR_DATA8(0x3F);
    LCD_WR_DATA8(0x44);
    LCD_WR_DATA8(0x51);
    LCD_WR_DATA8(0x2F);
    LCD_WR_DATA8(0x1F);
    LCD_WR_DATA8(0x1F);
    LCD_WR_DATA8(0x20);
    LCD_WR_DATA8(0x23);

    /* Display Inversion On */
    LCD_WR_REG(0x21);

    /* Sleep Out */
    LCD_WR_REG(0x11);
    HAL_Delay(120);

    /* Display On */
    LCD_WR_REG(0x29);

    LCD_BL_ON();
    LCD_Clear(WHITE);
}


void LCD_SetCursor(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd) {
    LCD_WR_REG(0x2A);
    LCD_WR_DATA8(xStart >> 8);
    LCD_WR_DATA8(xStart & 0xFF);
    LCD_WR_DATA8(xEnd >> 8);
    LCD_WR_DATA8(xEnd & 0xFF);

    LCD_WR_REG(0x2B);
    LCD_WR_DATA8(yStart >> 8);
    LCD_WR_DATA8(yStart & 0xFF);
    LCD_WR_DATA8(yEnd >> 8);
    LCD_WR_DATA8(yEnd & 0xFF);

    LCD_WR_REG(0x2C);
}


void LCD_Clear(uint16_t colorRgb565) {
    uint32_t i;
    /* 字节交换（与官方 lcd_write_half_word 一致） */
    uint16_t data = (colorRgb565 >> 8) | ((colorRgb565 & 0xFF) << 8);

    LCD_SetCursor(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);
    for (i = 0; i < (uint32_t) LCD_WIDTH * LCD_HEIGHT; i++) {
        LCD_WR_DATA16(data);
    }
}


void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t colorRgb565) {
    uint16_t data = (colorRgb565 >> 8) | ((colorRgb565 & 0xFF) << 8);
    LCD_SetCursor(x, y, x, y);
    LCD_WR_DATA16(data);
}


void LCD_Fill(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t colorRgb565) {
    uint32_t i;
    uint16_t data = (colorRgb565 >> 8) | ((colorRgb565 & 0xFF) << 8);
    uint32_t size = (uint32_t) (xEnd - xStart + 1) * (yEnd - yStart + 1);
    LCD_SetCursor(xStart, yStart, xEnd, yEnd);
    for (i = 0; i < size; i++) {
        LCD_WR_DATA16(data);
    }
}


void LCD_ShowChar(uint16_t x, uint16_t y, char character, uint16_t fgColor, uint16_t bgColor, uint8_t height) {
    uint8_t temp, sizex, t;
    uint16_t i, TypefaceNum;
    uint16_t fg_swap, bg_swap;
    uint16_t x0 = x; /* 记录起始 X */

    sizex = height / 2;
    TypefaceNum = (sizex / 8 + ((sizex % 8) ? 1 : 0)) * height;
    character = character - ' ';

    fg_swap = (fgColor >> 8) | ((fgColor & 0xFF) << 8);
    bg_swap = (bgColor >> 8) | ((bgColor & 0xFF) << 8);

    LCD_SetCursor(x, y, x + sizex - 1, y + height - 1);

    for (i = 0; i < TypefaceNum; i++) {
        temp = 0;
        if (height == 16) temp = asc2_1608[(uint16_t) character * TypefaceNum + i];
        if (height == 24) temp = asc2_2412[(uint16_t) character * TypefaceNum + i];
        if (height == 32) temp = asc2_3216[(uint16_t) character * TypefaceNum + i];

        for (t = 0; t < 8; t++) {
            if (temp & 0x80)
                LCD_WR_DATA16(fg_swap);
            else
                LCD_WR_DATA16(bg_swap);
            temp <<= 1;

            x++;
            if ((x - x0) == sizex) /* 到达字符列末 */
            {
                x = x0;
                break;
            }
        }
    }
}


void LCD_ShowString(uint16_t x, uint16_t y, const char *text, uint16_t fgColor, uint16_t bgColor, uint8_t height) {
    while (*text != '\0') {
        LCD_ShowChar(x, y, *text, fgColor, bgColor, height);
        x += height / 2;
        if (x > LCD_WIDTH - height / 2) {
            x = 0;
            y += height;
        }
        text++;
    }
}

void LCD_ShowStringCenter(uint16_t y, const char *text, uint16_t fgColor, uint16_t bgColor, uint8_t height) {
    uint16_t len = 0;
    const char *p = text;
    while (*p != '\0') {
        len++;
        p++;
    }
    uint16_t charWidth = height / 2;
    uint16_t textWidth = len * charWidth;

    uint16_t x = 0;
    if (LCD_WIDTH > textWidth) {
        x = (LCD_WIDTH - textWidth) / 2;
    } else {
        x = 0;
    }
    LCD_ShowString(x, y, text, fgColor, bgColor, height);
}

void LCD_ShowUTF8String(uint16_t x, uint16_t y, const char *text, uint16_t fgColor, uint16_t bgColor,
                        uint8_t asciiHeight, uint8_t chineseWidth, uint8_t chineseHeight) {
    const uint8_t *p = (const uint8_t *) text;
    uint16_t startX = x;
    uint16_t cursorX = x;
    uint16_t cursorY = y;
    uint16_t asciiWidth = asciiHeight / 2U;
    uint16_t lineHeight = (asciiHeight > chineseHeight) ? asciiHeight : chineseHeight;

    if ((text == 0) || (asciiWidth == 0U) || (lineHeight == 0U)) {
        return;
    }

    while (*p != '\0') {
        uint32_t codepoint;
        uint8_t consumed;

        if (*p == '\n') {
            cursorX = startX;
            cursorY = (uint16_t) (cursorY + lineHeight);
            p++;
            continue;
        }
        if (*p == '\r') {
            p++;
            continue;
        }

        consumed = LCD_UTF8_DecodeOne(p, &codepoint);
        p += consumed;

        if (codepoint < 0x80U) {
            uint16_t glyphWidth = asciiWidth;
            uint16_t glyphHeight = asciiHeight;

            if (cursorX > (uint16_t) (LCD_WIDTH - glyphWidth)) {
                cursorX = startX;
                cursorY = (uint16_t) (cursorY + lineHeight);
            }
            if (cursorY > (uint16_t) (LCD_HEIGHT - glyphHeight)) {
                break;
            }

            LCD_ShowChar(cursorX, cursorY, (char) codepoint, fgColor, bgColor, asciiHeight);
            cursorX = (uint16_t) (cursorX + glyphWidth);
            continue;
        }

        {
            const uint8_t *bitmap = ChineseFont24_FindBitmap(codepoint);

            if (bitmap != 0) {
                uint16_t glyphWidth = chineseWidth;
                uint16_t glyphHeight = chineseHeight;

                if (cursorX > (uint16_t) (LCD_WIDTH - glyphWidth)) {
                    cursorX = startX;
                    cursorY = (uint16_t) (cursorY + lineHeight);
                }
                if (cursorY > (uint16_t) (LCD_HEIGHT - glyphHeight)) {
                    break;
                }

                LCD_ShowChinese(cursorX, cursorY, bitmap, fgColor, bgColor, chineseWidth, chineseHeight);
                cursorX = (uint16_t) (cursorX + glyphWidth);
            } else {
                if (cursorX > (uint16_t) (LCD_WIDTH - asciiWidth)) {
                    cursorX = startX;
                    cursorY = (uint16_t) (cursorY + lineHeight);
                }
                if (cursorY > (uint16_t) (LCD_HEIGHT - asciiHeight)) {
                    break;
                }

                LCD_ShowChar(cursorX, cursorY, '?', fgColor, bgColor, asciiHeight);
                cursorX = (uint16_t) (cursorX + asciiWidth);
            }
        }
    }
}

void LCD_ShowUTF8StringDefault(uint16_t x, uint16_t y, const char *text, uint16_t fgColor, uint16_t bgColor) {
    LCD_ShowUTF8String(x, y, text, fgColor, bgColor, FONT_SIZE, CHINESE_FONT24_WIDTH, CHINESE_FONT24_HEIGHT);
}


void LCD_ShowChinese(uint16_t x, uint16_t y, const uint8_t *fontBitmap,
                     uint16_t fgColor, uint16_t bgColor, uint8_t glyphWidth, uint8_t glyphHeight) {
    uint16_t i, j;
    uint8_t temp;
    uint16_t fg_swap, bg_swap;
    uint16_t TypefaceNum = (glyphWidth / 8 + ((glyphWidth % 8) ? 1 : 0)) * glyphHeight;
    uint16_t m = 0;

    fg_swap = (fgColor >> 8) | ((fgColor & 0xFF) << 8);
    bg_swap = (bgColor >> 8) | ((bgColor & 0xFF) << 8);

    LCD_SetCursor(x, y, x + glyphWidth - 1, y + glyphHeight - 1);

    for (i = 0; i < TypefaceNum; i++) {
        temp = fontBitmap[i];
        for (j = 0; j < 8; j++) {
            if (temp & 0x80)
                LCD_WR_DATA16(fg_swap);
            else
                LCD_WR_DATA16(bg_swap);
            temp <<= 1;
            m++;
            if (m % glyphWidth == 0) {
                m = 0;
                break;
            }
        }
    }
}


void LCD_Printf(uint16_t x, uint16_t y, uint8_t fontSize,
                uint16_t frontGround, uint16_t backGround, const char *format, ...)
{
    char buf[128];
    va_list args;
    va_start(args, format);
    vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);

    LCD_ShowString(x, y, buf, frontGround, backGround, fontSize);
}


void LCD_ShowImage(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint8_t *pixelData) {
    uint32_t i;
    uint32_t size = (uint32_t) width * height * 2;
    LCD_SetCursor(x, y, x + width - 1, y + height - 1);
    for (i = 0; i < size; i++) {
        LCD_DATA8_ADDR = pixelData[i];
    }
}


static uint8_t lcd_inverted = 1; /* ST7789 初始化时已发送 0x21(Inversion On) */

void LCD_InvertOn(void) {
    LCD_WR_REG(0x21); /* Display Inversion On */
    lcd_inverted = 1;
}

void LCD_InvertOff(void) {
    LCD_WR_REG(0x20); /* Display Inversion Off */
    lcd_inverted = 0;
}

void LCD_InvertToggle(void) {
    if (lcd_inverted)
        LCD_InvertOff();
    else
        LCD_InvertOn();
}

/* ========== RGB888 → RGB565 ========== */

uint16_t LCD_RGB888toRGB565(uint8_t red, uint8_t green, uint8_t blue) {
    return ((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3);
}

/* ========== HSV → RGB565 ==========
 * h: 0~359  色相
 * s: 0~255  饱和度
 * v: 0~255  明度
 */

uint16_t LCD_HSV2RGB565(uint16_t hue, uint8_t sat, uint8_t val) {
    uint8_t r, g, b;
    uint8_t region, remainder, p, q, t;

    if (sat == 0) /* 灰度 */
    {
        return LCD_RGB888toRGB565(val, val, val);
    }

    region = hue / 60;
    remainder = (hue % 60) * 255 / 60;

    p = (uint8_t) ((uint16_t) val * (255 - sat) / 255);
    q = (uint8_t) ((uint16_t) val * (255 - (uint16_t) sat * remainder / 255) / 255);
    t = (uint8_t) ((uint16_t) val * (255 - (uint16_t) sat * (255 - remainder) / 255) / 255);

    switch (region) {
        case 0: r = val;
            g = t;
            b = p;
            break;
        case 1: r = q;
            g = val;
            b = p;
            break;
        case 2: r = p;
            g = val;
            b = t;
            break;
        case 3: r = p;
            g = q;
            b = val;
            break;
        case 4: r = t;
            g = p;
            b = val;
            break;
        default: r = val;
            g = p;
            b = q;
            break;
    }

    return LCD_RGB888toRGB565(r, g, b);
}


void LCD_DrawLine(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t colorRgb565) {
    int dx = (xEnd > xStart) ? (xEnd - xStart) : (xStart - xEnd);
    int dy = (yEnd > yStart) ? (yEnd - yStart) : (yStart - yEnd);
    int sx = (xStart < xEnd) ? 1 : -1;
    int sy = (yStart < yEnd) ? 1 : -1;
    int err = dx - dy;
    int e2;

    for (;;) {
        LCD_DrawPoint(xStart, yStart, colorRgb565);
        if (xStart == xEnd && yStart == yEnd) break;
        e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            xStart += sx;
        }
        if (e2 < dx) {
            err += dx;
            yStart += sy;
        }
    }
}


void LCD_DrawRect(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t colorRgb565) {
    LCD_DrawLine(xStart, yStart, xEnd, yStart, colorRgb565); /* 上 */
    LCD_DrawLine(xStart, yEnd, xEnd, yEnd, colorRgb565); /* 下 */
    LCD_DrawLine(xStart, yStart, xStart, yEnd, colorRgb565); /* 左 */
    LCD_DrawLine(xEnd, yStart, xEnd, yEnd, colorRgb565); /* 右 */
}
