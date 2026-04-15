#pragma once

#include "main.h"
#include <stdint.h>
#include <string.h>

#define LCD_BL_GPIO_Port    GPIOF
#define LCD_BL_Pin          GPIO_PIN_9

#define LCD_RST_GPIO_Port   GPIOD
#define LCD_RST_Pin         GPIO_PIN_3

#define LCD_CMD_ADDR    (*(volatile uint8_t *)0x6803FFFE)
#define LCD_DATA_ADDR8  (*(volatile uint8_t *)0x68040000)
#define LCD_DATA_ADDR16 (*(volatile uint16_t *)0x68040000)

#define WHITE           0xFFFF
#define BLACK           0x0000
#define BLUE            0x001F
#define RED             0xF800
#define GREEN           0x07E0
#define YELLOW          0xFFE0
#define CYAN            0x7FFF
#define MAGENTA         0xF81F
#define GRAY            0x8430

#define FONT_SIZE       24
#define CHINESE_FONT_SIZE 24

#define LCD_WIDTH       240
#define LCD_HEIGHT      240

/**
 * 初始化 ST7789V3 控制器并打开背光。
 */
void LCD_Init(void);

/**
 * 用单色清屏（RGB565）。
 *
 * @param colorRgb565 16 位 RGB565 颜色
 */
void LCD_Clear(uint16_t colorRgb565);

/**
 * 设置绘制窗口（列地址和行地址）。
 *
 * @param xStart 左列坐标（从 0 开始）
 * @param yStart 顶部行坐标（从 0 开始）
 * @param xEnd   右列坐标（从 0 开始）
 * @param yEnd   底部行坐标（从 0 开始）
 */
void LCD_SetCursor(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd);

/**
 * 在指定坐标绘制单个像素。
 *
 * @param x           X 坐标（从 0 开始）
 * @param y           Y 坐标（从 0 开始）
 * @param colorRgb565 16 位 RGB565 颜色
 */
void LCD_DrawPoint(uint16_t x, uint16_t y, uint16_t colorRgb565);

/**
 * 用指定颜色填充矩形区域。
 *
 * @param xStart      左列坐标
 * @param yStart      顶部行坐标
 * @param xEnd        右列坐标
 * @param yEnd        底部行坐标
 * @param colorRgb565 16 位 RGB565 填充颜色
 */
void LCD_Fill(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t colorRgb565);

/**
 * 显示单个 ASCII 字符。
 *
 * @param x         字符左上角 X 坐标
 * @param y         字符左上角 Y 坐标
 * @param character 要显示的 ASCII 字符
 * @param fgColor   前景色（RGB565）
 * @param bgColor   背景色（RGB565）
 * @param height    字符高度（像素），常见 16/24/32
 */
void LCD_ShowChar(uint16_t x, uint16_t y, char character, uint16_t fgColor, uint16_t bgColor, uint8_t height);

/**
 * 显示以 '\0' 结尾的字符串。
 *
 * @param x       起始 X 坐标
 * @param y       起始 Y 坐标
 * @param text    要显示的字符串（C 字符串）
 * @param fgColor 前景色（RGB565）
 * @param bgColor 背景色（RGB565）
 * @param height  字符高度（像素）
 */
void LCD_ShowString(uint16_t x, uint16_t y, const char *text, uint16_t fgColor, uint16_t bgColor, uint8_t height);

/**
 * 在屏幕中心显示以 '\0' 结尾的字符串。
 *
 * @param y       起始 Y 坐标
 * @param text    要显示的字符串（C 字符串）
 * @param fgColor 前景色（RGB565）
 * @param bgColor 背景色（RGB565）
 * @param height  字符高度（像素）
 */
void LCD_ShowStringCenter(uint16_t y, const char *text, uint16_t fgColor, uint16_t bgColor, uint8_t height);

/**
 * 显示 UTF-8 编码字符串（支持 ASCII + 内置 24x24 汉字字库）。
 * 未支持字符将显示为 '?'.
 * '\n' 触发换行。
 */
void LCD_ShowUTF8String(uint16_t x, uint16_t y, const char *text, uint16_t fgColor, uint16_t bgColor,
						uint8_t asciiHeight, uint8_t chineseWidth, uint8_t chineseHeight);

/**
 * 显示 UTF-8 字符串，使用默认 24x24 汉字大小与 FONT_SIZE ASCII 大小。
 */
void LCD_ShowUTF8StringDefault(uint16_t x, uint16_t y, const char *text, uint16_t fgColor, uint16_t bgColor);


/**
 * 在指定位置显示原始 RGB565 图像缓冲。
 *
 * @param x         左上角 X 坐标
 * @param y         左上角 Y 坐标
 * @param width     图像宽度（像素）
 * @param height    图像高度（像素）
 * @param pixelData 图像字节指针（RGB565 格式）
 */
void LCD_ShowImage(uint16_t x, uint16_t y, uint16_t width, uint16_t height, const uint8_t *pixelData);

/**
 * 显示单个汉字字形（通过传入的位图数据）。
 *
 * @param x           左上角 X 坐标
 * @param y           左上角 Y 坐标
 * @param fontBitmap  字形位图数据指针
 * @param fgColor     前景色（RGB565）
 * @param bgColor     背景色（RGB565）
 * @param glyphWidth  字形宽度（像素）
 * @param glyphHeight 字形高度（像素）
 */
void LCD_ShowChinese(uint16_t x, uint16_t y, const uint8_t *fontBitmap, uint16_t fgColor, uint16_t bgColor, uint8_t glyphWidth, uint8_t glyphHeight);


/**
 * @brief  在指定位置显示格式化字符串（类似 printf）
 * @param  x, y:  起始坐标
 * @param  fontSize:  字体大小
 * @param  frontGround:    前景色
 * @param  backGround:    背景色
 * @param  format:   格式字符串 (支持 %d, %f, %s 等)
 * @param  ...:   可变参数
 *
 * 使用示例: LCD_Printf(10, 10, FONT_24, COLOR_RED, COLOR_WHITE, "ALS: %.1f", 123.4);
 */
void LCD_Printf(uint16_t x, uint16_t y, uint8_t fontSize,
				uint16_t frontGround, uint16_t backGround, const char *format, ...);


void LCD_InvertOn(void); /* 开启反色显示 */
void LCD_InvertOff(void); /* 关闭反色显示 */
void LCD_InvertToggle(void); /* 切换反色状态 */

/**
 * 将 RGB888（24 位）颜色转换为 RGB565（16 位）。
 *
 * @param red   红色通道（0-255）
 * @param green 绿色通道（0-255）
 * @param blue  蓝色通道（0-255）
 * @return 16 位 RGB565 颜色
 */
uint16_t LCD_RGB888toRGB565(uint8_t red, uint8_t green, uint8_t blue); /* RGB888 转 RGB565 */


/**
 * 将 HSV 颜色转换为 RGB565。
 *
 * @param hue 色相（0-359）
 * @param sat 饱和度（0-255）
 * @param val 明度/值（0-255）
 * @return 16 位 RGB565 颜色
 */
uint16_t LCD_HSV2RGB565(uint16_t hue, uint8_t sat, uint8_t val); /* HSV 转 RGB565 */

/**
 * 使用 Bresenham 算法绘制直线。
 *
 * @param xStart      起点 X
 * @param yStart      起点 Y
 * @param xEnd        终点 X
 * @param yEnd        终点 Y
 * @param colorRgb565 线条颜色（RGB565）
 */
void LCD_DrawLine(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t colorRgb565);


/**
 * 绘制矩形边框（四条边）。
 *
 * @param xStart      左列
 * @param yStart      顶部行
 * @param xEnd        右列
 * @param yEnd        底部行
 * @param colorRgb565 边框颜色（RGB565）
 */
void LCD_DrawRect(uint16_t xStart, uint16_t yStart, uint16_t xEnd, uint16_t yEnd, uint16_t colorRgb565);
