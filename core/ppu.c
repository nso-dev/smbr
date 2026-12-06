/* Picture unit, ported from SuperMarioBros-C source/Emulation/PPU.cpp.
   Same whole-frame renderer: status bar fixed, playfield scrolled, sprite 0
   coin quirk included. $2002 alternates 0xC0 / 0x00 the way that engine does. */
#include "smb.h"

static const uint32_t palette_rgb[64] = {
    0x7c7c7c, 0x0000fc, 0x0000bc, 0x4428bc, 0x940084, 0xa80020, 0xa81000, 0x881400,
    0x503000, 0x007800, 0x006800, 0x005800, 0x004058, 0x000000, 0x000000, 0x000000,
    0xbcbcbc, 0x0078f8, 0x0058f8, 0x6844fc, 0xd800cc, 0xe40058, 0xf83800, 0xe45c10,
    0xac7c00, 0x00b800, 0x00a800, 0x00a844, 0x008888, 0x000000, 0x000000, 0x000000,
    0xf8f8f8, 0x3cbcfc, 0x6888fc, 0x9878f8, 0xf878f8, 0xf85898, 0xf87858, 0xfca044,
    0xf8b800, 0xb8f818, 0x58d854, 0x58f898, 0x00e8d8, 0x787878, 0x000000, 0x000000,
    0xfcfcfc, 0xa4e4fc, 0xb8b8f8, 0xd8b8f8, 0xf8b8f8, 0xf8a4c0, 0xf0d0b0, 0xfce0a8,
    0xf8d878, 0xd8f878, 0xb8f8b8, 0xb8f8d8, 0x00fcfc, 0xf8d8f8, 0x000000, 0x000000
};

/* mode 1 is SMB's name-table arrangement (the upstream comment swaps the names). */
static const uint8_t mirror[2][4] = {
    {0, 0, 1, 1},
    {0, 1, 0, 1}
};

static uint16_t nt_index(uint16_t address)
{
    int table;
    int offset;
    address = (uint16_t)((address - 0x2000) % 0x1000);
    table = address / 0x400;
    offset = address % 0x400;
    return (uint16_t)((mirror[1][table] * 0x400 + offset) % 2048);
}

static uint8_t read_byte(Smb *e, uint16_t address)
{
    address &= 0x3fff;
    if (address < 0x2000)
        return e->chr[address];
    if (address < 0x3f00)
        return e->ppu.nametable[nt_index(address)];
    return 0;
}

static uint8_t read_chr(Smb *e, int index)
{
    if (index < 0x2000)
        return e->chr[index];
    return 0;
}

static uint8_t attribute(Smb *e, uint16_t nametable_address)
{
    int row, col, shift, offset;
    nametable_address = nt_index(nametable_address);
    row = ((nametable_address & 0x3e0) >> 5) / 4;
    col = (nametable_address & 0x1f) / 4;
    shift = ((nametable_address & (1 << 6)) ? 4 : 0) + ((nametable_address & (1 << 1)) ? 2 : 0);
    offset = (nametable_address & 0xc00) + 0x400 - 64 + (row * 8 + col);
    return (uint8_t)((e->ppu.nametable[offset] & (0x3 << shift)) >> shift);
}

static void render_tile(Smb *e, int index, int x_offset, int y_offset)
{
    uint16_t tile = (uint16_t)(read_byte(e, (uint16_t)index) + ((e->ppu.ctrl & (1 << 4)) ? 256 : 0));
    uint8_t attr = attribute(e, (uint16_t)index);
    int row, column;

    for (row = 0; row < 8; row++) {
        uint8_t plane1 = read_chr(e, tile * 16 + row);
        uint8_t plane2 = read_chr(e, tile * 16 + row + 8);
        for (column = 0; column < 8; column++) {
            uint8_t palette_index = (uint8_t)(((plane1 & (1 << column)) ? 1 : 0) +
                                              ((plane2 & (1 << column)) ? 2 : 0));
            uint8_t color_index;
            int x, y;
            if (palette_index == 0)
                continue;
            color_index = e->ppu.palette[attr * 4 + palette_index];
            x = x_offset + (7 - column);
            y = y_offset + row;
            if (x < 0 || x >= SMB_W || y < 0 || y >= SMB_H)
                continue;
            e->fb[y * SMB_W + x] = 0xff000000u | palette_rgb[color_index];
        }
    }
}

static void render_sprite(Smb *e, int i, int behind)
{
    uint8_t y = e->ppu.oam[i * 4];
    uint8_t index = e->ppu.oam[i * 4 + 1];
    uint8_t attributes = e->ppu.oam[i * 4 + 2];
    uint8_t x = e->ppu.oam[i * 4 + 3];
    uint16_t tile;
    int flip_x, flip_y, row, column;

    if (behind) {
        if ((attributes & (1 << 5)) == 0)
            return;
    } else if ((attributes & (1 << 5)) && !(i == 0 && index == 0xff)) {
        return;
    }
    if (y >= 0xef || x >= 0xf9)
        return;
    y++;
    tile = (uint16_t)(index + ((e->ppu.ctrl & (1 << 3)) ? 256 : 0));
    flip_x = (attributes & (1 << 6)) != 0;
    flip_y = (attributes & (1 << 7)) != 0;
    for (row = 0; row < 8; row++) {
        uint8_t plane1 = read_chr(e, tile * 16 + row);
        uint8_t plane2 = read_chr(e, tile * 16 + row + 8);
        for (column = 0; column < 8; column++) {
            uint8_t palette_index = (uint8_t)(((plane1 & (1 << column)) ? 1 : 0) +
                                              ((plane2 & (1 << column)) ? 2 : 0));
            uint8_t color_index;
            int x_offset, y_offset, x_pixel, y_pixel;
            if (palette_index == 0)
                continue;
            color_index = e->ppu.palette[0x10 + (attributes & 0x03) * 4 + palette_index];
            x_offset = flip_x ? column : 7 - column;
            y_offset = flip_y ? 7 - row : row;
            x_pixel = (int)x + x_offset;
            y_pixel = (int)y + y_offset;
            if (x_pixel < 0 || x_pixel >= SMB_W || y_pixel < 0 || y_pixel >= SMB_H)
                continue;
            if (!behind && i == 0 && index == 0xff && row == 5 && column > 3 && column < 6)
                continue;
            e->fb[y_pixel * SMB_W + x_pixel] = 0xff000000u | palette_rgb[color_index];
        }
    }
}

void ppu_render(Smb *e)
{
    int index;
    int scroll_x;
    int x_min, x_max, x, y;

    for (index = 0; index < SMB_W * SMB_H; index++)
        e->fb[index] = palette_rgb[e->ppu.palette[0]];

    if (e->ppu.mask & (1 << 4)) {
        for (index = 63; index >= 0; index--)
            render_sprite(e, index, 1);
    }
    if (e->ppu.mask & (1 << 3)) {
        scroll_x = (int)e->ppu.scroll_x + ((e->ppu.ctrl & 1) ? 256 : 0);
        x_min = scroll_x / 8;
        x_max = (scroll_x + 256) / 8;
        for (x = 0; x < 32; x++) {
            for (y = 0; y < 4; y++)
                render_tile(e, 0x2000 + 32 * y + x, x * 8, y * 8);
        }
        for (x = x_min; x <= x_max; x++) {
            for (y = 4; y < 30; y++) {
                int tile;
                if (x < 32)
                    tile = 0x2000 + 32 * y + x;
                else if (x < 64)
                    tile = 0x2400 + 32 * y + (x - 32);
                else
                    tile = 0x2800 + 32 * y + (x - 64);
                render_tile(e, tile, (x * 8) - scroll_x, y * 8);
            }
        }
    }
    if (e->ppu.mask & (1 << 4)) {
        int j;
        for (j = 64; j > 0; j--)
            render_sprite(e, j % 64, 0);
    }
}

uint8_t ppu_read(Smb *e, uint16_t address)
{
    switch (address) {
    case 0x2002: {
        uint8_t value = (e->ppu.status_cycle % 2 == 0) ? 0xc0 : 0;
        e->ppu.write_toggle = 0;
        e->ppu.status_cycle++;
        return value;
    }
    case 0x2004:
        return e->ppu.oam[e->ppu.oam_addr];
    case 0x2007: {
        uint8_t value = e->ppu.vram_buffer;
        e->ppu.vram_buffer = read_byte(e, e->ppu.address);
        e->ppu.address = (uint16_t)(e->ppu.address + ((e->ppu.ctrl & (1 << 2)) ? 32 : 1));
        return value;
    }
    default:
        return 0;
    }
}

static void write_addr(Ppu *p, uint8_t value)
{
    if (!p->write_toggle)
        p->address = (uint16_t)((p->address & 0xff) | ((uint16_t)value << 8));
    else
        p->address = (uint16_t)((p->address & 0xff00) | value);
    p->write_toggle = (uint8_t)!p->write_toggle;
}

static void write_byte(Smb *e, uint16_t address, uint8_t value)
{
    address &= 0x3fff;
    if (address < 0x2000)
        return;
    if (address < 0x3f00) {
        e->ppu.nametable[nt_index(address)] = value;
        return;
    }
    if (address < 0x3f20) {
        e->ppu.palette[address - 0x3f00] = value;
        if (address == 0x3f10 || address == 0x3f14 || address == 0x3f18 || address == 0x3f1c)
            e->ppu.palette[address - 0x3f10] = value;
    }
}

void ppu_write(Smb *e, uint16_t address, uint8_t value)
{
    switch (address) {
    case 0x2000:
        e->ppu.ctrl = value;
        break;
    case 0x2001:
        e->ppu.mask = value;
        break;
    case 0x2003:
        e->ppu.oam_addr = value;
        break;
    case 0x2004:
        e->ppu.oam[e->ppu.oam_addr] = value;
        e->ppu.oam_addr++;
        break;
    case 0x2005:
        if (!e->ppu.write_toggle)
            e->ppu.scroll_x = value;
        else
            e->ppu.scroll_y = value;
        e->ppu.write_toggle = (uint8_t)!e->ppu.write_toggle;
        break;
    case 0x2006:
        write_addr(&e->ppu, value);
        break;
    case 0x2007:
        write_byte(e, e->ppu.address, value);
        e->ppu.address = (uint16_t)(e->ppu.address + ((e->ppu.ctrl & (1 << 2)) ? 32 : 1));
        break;
    default:
        break;
    }
}

void ppu_dma(Smb *e, uint8_t page)
{
    uint16_t address = (uint16_t)page << 8;
    int i;
    for (i = 0; i < 256; i++) {
        e->ppu.oam[e->ppu.oam_addr] = smb_read(e, address);
        address++;
        e->ppu.oam_addr++;
    }
}
