#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#pragma pack(push, 1)
typedef struct {
    uint8_t  idlength;
    uint8_t  colormaptype;
    uint8_t  datatypecode;
    uint16_t colormaporigin;
    uint16_t colormaplength;
    uint8_t  colormapdepth;
    uint16_t x_origin;
    uint16_t y_origin;
    uint16_t width;
    uint16_t height;
    uint8_t  bitsperpixel;
    uint8_t  imagedescriptor;
} TGAHeader;
#pragma pack(pop)

typedef struct {
    uint8_t bgra[4]; // attention, BGRA order
} TGAColor;

typedef enum {
    GRAYSCALE = 1,
    RGB = 3, 
    RGBA = 4 
} format;

typedef struct {
    int w;
    int h;
    uint8_t bpp;   // bytes per pixel，決定「每一個像素在記憶體裡佔幾個 byte」
    TGAColor c;
    uint8_t *data; // 指向像素資料的指標
} TGAImage;

TGAColor white   = {255, 255, 255, 255};
TGAColor green   = {  0, 255,   0, 255};
TGAColor red     = {  0,   0, 255, 255};
TGAColor blue    = {255, 128,  64, 255};
TGAColor yellow  = {  0, 200, 255, 255};

void tga_init(TGAImage *img, int w, int h, uint8_t bpp) {
    img->w = w;
    img->h = h;
    img->bpp = bpp;
    size_t nbytes = w * h * bpp;
    img->data = (uint8_t *) malloc(nbytes);
    if (!img->data) { fprintf(stderr, "Mem alloc failed!\n"); exit(1); }
    memset(img->data, 0, nbytes);
    // img->data
    //    ↓
    // [(0,0,0,0), (0,0,0,0), ...]
    //  ↑pixel0     ↑pixel1   ↑pixel2
    //  4 bytes per pixel
}

void tga_set(TGAImage *img, int x, int y, TGAColor c) {
    // 超出邊界，直接忽略（或可選擇 assert / 印錯誤）
    if (x < 0 || x >= img->w || y < 0 || y >= img->h) return;
    
    size_t index = y * img->w * img->bpp + x * img->bpp;
    img->data[index + 0] = c.bgra[0]; // Blue
    img->data[index + 1] = c.bgra[1]; // Green
    img->data[index + 2] = c.bgra[2]; // Red
    img->data[index + 3] = c.bgra[3]; // Alpha
}

void line(int ax, int ay, int bx, int by, TGAImage framebuffer, TGAColor color) {
    for (float t = 0.0; t < 1.0; t += 0.02) {
        int x = round(ax + (bx - ax) * t);
        int y = round(ay + (by - ay) * t);
        tga_set(&framebuffer, x, y, color);
    }
}

void write_tga_file(TGAImage *img, const char *filename) {
    FILE *fp = fopen(filename, "wb");

    // 1. 準備 header（全部初始化為 0)
    TGAHeader header = {0};               
    header.datatypecode   = 2;            // 2 = uncompressed true-color
    header.width          = img->w;
    header.height         = img->h;
    header.bitsperpixel   = img->bpp * 8; // 24 或 32
    header.imagedescriptor = 0x20;        // bit5=1 (left-to-right), bit4=1 (top-to-bottom)

    // 2. 寫入 18 bytes header
    fwrite(&header, sizeof(TGAHeader), 1, fp);

    // 3. 寫入像素資料（你的 data 已經是 BGR / BGRA 順序，正好符合 TGA 要求）
    size_t bytes_per_row = (size_t)img->w * img->bpp;
    size_t total_pixels_bytes = bytes_per_row * img->h;

    fwrite(img->data, 1, total_pixels_bytes, fp);

    // 4. 可選：加上 TGA 2.0 footer（推薦加，比較標準）
    const char footer[26] = {
        0,0,0,0, 0,0,0,0,              // extension offset + developer area offset = 0
        'T','R','U','E','V','I','S','I','O','N',
        '-','X','F','I','L','E','.','\0'      // TRUEVISION-XFILE.\0
    };
    fwrite(footer, 1, 26, fp);

    fclose(fp);

    printf("已儲存：%s  (%dx%d, %dbpp)\n", filename, img->w, img->h, img->bpp);
}


int main(int argc, char** argv) {
    int width  = 128;
    int height = 128;

    TGAImage framebuffer;
    tga_init(&framebuffer, width, height, RGBA);

    int ax =  7, ay =  3;
    int bx = 12, by = 37;
    int cx = 62, cy = 53;

    /*tga_set(&framebuffer, ax, ay, white);*/
    /*tga_set(&framebuffer, bx, by, red);*/
    /*tga_set(&framebuffer, cx, cy, blue);*/
    /*tga_set(&framebuffer, dx, dy, yellow);*/
    /*tga_set(&framebuffer, ex, ey, green);*/

    line(ax, ay, bx, by, framebuffer, blue);
    line(cx, cy, bx, by, framebuffer, green);
    /*line(cx, cy, ax, ay, framebuffer, yellow);*/
    line(ax, ay, cx, cy, framebuffer, red);

    write_tga_file(&framebuffer, "framebuffer.tga");
    
    free(framebuffer.data);   // 這裏free?
    framebuffer.data = NULL;  // 這行是好習慣（可防呆），但不是強制
    return 0;
}

