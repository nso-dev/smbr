/* Minimal raylib declarations so libsmbrmod.so can be built without linking
   raylib. Field layout matches raylib 5 Texture/Image/Color. A real NSO build
   should compile this module against NSO's raylib.h (nobuild does that when
   the header is on the default include path or NSO_DIR provides it). */
#ifndef SMBR_RAYLIB_MIN_H
#define SMBR_RAYLIB_MIN_H

#ifndef RAYLIB_VERSION
#define RAYLIB_VERSION "5.5"
#endif

typedef struct Color {
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;
} Color;

typedef struct Image {
    void *data;
    int width;
    int height;
    int mipmaps;
    int format;
} Image;

typedef struct Texture {
    unsigned int id;
    int width;
    int height;
    int mipmaps;
    int format;
} Texture;

typedef Texture Texture2D;

#define TEXTURE_FILTER_POINT 0

Image GenImageColor(int width, int height, Color color);
Texture2D LoadTextureFromImage(Image image);
void UnloadImage(Image image);
void UpdateTexture(Texture2D texture, const void *pixels);
void SetTextureFilter(Texture2D texture, int filter);
void UnloadTexture(Texture2D texture);

#endif
