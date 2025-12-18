#include <SDL2/SDL_events.h>
#include <SDL2/SDL_keycode.h>
#include <stdio.h>
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>

#define WIDTH 1000
#define HEIGHT 900

#define WHITE 0xffffff

#define NUM_PALETTES 12
#define NUM_POINTS 50
#define NUM_COLORS 7


typedef struct{
    int H;
    float S, L;
} HSL;

typedef struct{
    unsigned char R, G, B;
} RGB;

struct Point {
    int x, y;
    Uint32 color;
};

Uint32 palettes[NUM_PALETTES][NUM_COLORS] = {
    // 0 ── "Night Bloom" (your original, slightly refined)
    {0xE63946FF, 0x1D3557FF, 0x457B9DFF, 0xF1FAEEFF, 0xA8DADCFF, 0x2A9D8FFF, 0xE9C46AFF},

    // 1 ── "Nord Aurora"
    {0xBF616AFF, 0xD08770FF, 0xEBCB8BFF, 0xA3BE8CFF, 0xB48EADFF, 0x88C0D0FF, 0x5E81ACFF},

    // 2 ── "Twilight Sakura"
    {0xF8B4D9FF, 0xDDA0DDFF, 0xB19CD9FF, 0xB7C9E2FF, 0xA7E8E8FF, 0xC4F1E8FF, 0xE8F1B8FF},

    // 3 ── "Synthwave Sunset"
    {0xFF6E6EFF, 0xFF8C8CFF, 0xFFAEA5FF, 0xD83367FF, 0x8B2BE2FF, 0x5B2BE2FF, 0x1E1EFFFF},

    // 4 ── "Deep Ocean"
    {0x001219FF, 0x00334DFF, 0x006680FF, 0x0099CCFF, 0x00CCFFFF, 0x66FFFF, 0xCCFFFF},

    // 5 ── "Forest Whisper"
    {0x2D4A3BFF, 0x3B6855FF, 0x4A8773FF, 0x58A68FFF, 0x66C4AAFF, 0x8FDBC3FF, 0xC4EFE2FF},

    // 6 ── "Amethyst Smoke"
    {0x5E376BFF, 0x7B528CFF, 0x986FABFF, 0xB58BC9FF, 0xD2A7E8FF, 0xE8D0F2FF, 0xF2E6F7FF},

    // 7 ── "Desert Dusk"
    {0x8B4E3BFF, 0xA6634FFF, 0xC18C6FFF, 0xD9B59FFF, 0xF0E4C9FF, 0xD97B5FFF, 0xBF4F3BFF},

    // 8 ── "Retro Miami"
    {0xFF1D8EFF, 0xFF6BC1FF, 0xFFB1E6FF, 0xC762FFFF, 0x7D3CFFFF, 0x38F6FFFF, 0x00FFFFFF},

    // 9 ── "Muted Pastel Dream"
    {0xE8A0A0FF, 0xE8C1A0FF, 0xE8E1A0FF, 0xC1E8A0FF, 0xA0E8C1FF, 0xA0C1E8FF, 0xC1A0E8FF},

    // 10 ── "Cyber Neon"
    {0x00F5FFFF, 0x00FFD1FF, 0xB6FFB6FF, 0xFFFFB6FF, 0xFFB6B6FF, 0xFF6BC1FF, 0xFF00A5FF},

    // 11 ── "Midnight Candy"
    {0xFF2E63FF, 0xFF5E9EFF, 0xFF9E9EFF, 0xFFD39FFF, 0x9F9EFF, 0x9E9EFFFF, 0xFFFF9EFF}
};

Uint32 current_palette[NUM_COLORS];
int current_palette_idx = -1;
struct Point points[NUM_POINTS];


void putPointsRandom(struct Point points[NUM_POINTS]);
void fillPoints(SDL_Surface* surface, struct Point points[NUM_POINTS]);
int distance(int x1, int y1, int x2, int y2);
void colorYourNight(SDL_Surface* surface, struct Point points[NUM_POINTS]);
void chooseRandomPalette();
RGB HSL_to_RGB(HSL hsl);
float HueToRGB(float v1, float v2, float vH);


int main(int argc, char *argv[])
{
    srand(time(NULL));
    
    if (SDL_Init(SDL_INIT_VIDEO) != 0){
        printf("Error in initializing video!\n");
    }
    
    SDL_Window *window = SDL_CreateWindow("Voronoi Tessellation",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WIDTH, HEIGHT,
        SDL_WINDOW_SHOWN
    );
    
    if(!window) {
        printf("Error in creating window: %s", SDL_GetError());
        
        SDL_Quit();
    }
    
    SDL_Surface *surface = SDL_GetWindowSurface(window);
    
    chooseRandomPalette();
    putPointsRandom(points);
    colorYourNight(surface, points);
    
    bool running = true;
    SDL_Event event;
    
    while(running){
        while(SDL_PollEvent(&event)){
            switch(event.type) {
                case SDL_QUIT:
                    running = false;
                break;

                case SDL_MOUSEBUTTONDOWN:
                    putPointsRandom(points);
                    colorYourNight(surface, points);
                break;
                
                default:
                break;
            }
            
        }
        SDL_UpdateWindowSurface(window);
        SDL_Delay(16);
    }
    
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

void putPointsRandom(struct Point points[NUM_POINTS]) {
    chooseRandomPalette();
    for (int i = 0; i < NUM_POINTS; i++) {
        int x = rand() % WIDTH;
        int y = rand() % HEIGHT;
        Uint32 col = current_palette[rand() % NUM_COLORS];
        points[i] = (struct Point){x, y, col};
    }
}


void colorYourNight(SDL_Surface* surface, struct Point points[NUM_POINTS]){
    for(int y = 0; y < HEIGHT; y++){
        for(int x = 0; x < WIDTH; x++){
            int min_dist = INT_MAX;
            Uint32 best_color = 0;

            for(int k = 0; k < NUM_POINTS; k++) {
                int dx = points[k].x - x;
                int dy = points[k].y - y;
                int dist = dx*dx + dy*dy;  // Use squared distance! (faster + avoids float)

                if(dist < min_dist) {
                    min_dist = dist;
                    best_color = points[k].color;
                }
            }

            // Set pixel directly (much faster than FillRect 900,000 times!)
            Uint32 *pixels = (Uint32*)surface->pixels;
            pixels[y * surface->w + x] = best_color;
        }
    }
}

int distance(int x1, int y1, int x2, int y2){
    return sqrt((x1-x2)*(x1-x2) + (y1-y2)*(y1-y2));
}

void chooseRandomPalette() {
    int new_idx;
    do {
        new_idx = rand() % NUM_PALETTES;
    } while (new_idx == current_palette_idx);  // optional: avoid same as previous
    current_palette_idx = new_idx;
    for (int i = 0; i < NUM_COLORS; i++) {
        current_palette[i] = palettes[current_palette_idx][i];
    }
}

RGB HSL_to_RGB(HSL hsl){
    RGB rgb;

	if (hsl.S == 0)
	{
		rgb.R = rgb.G = rgb.B = (unsigned char)(hsl.L * 255);
	}
	else
	{
		float v1, v2;
		float hue = (float)hsl.H / 360;

		v2 = (hsl.L < 0.5) ? (hsl.L * (1 + hsl.S)) : ((hsl.L + hsl.S) - (hsl.L * hsl.S));
		v1 = 2 * hsl.L - v2;

		rgb.R = (unsigned char)(255 * HueToRGB(v1, v2, hue + (1.0f / 3)));
		rgb.G = (unsigned char)(255 * HueToRGB(v1, v2, hue));
		rgb.B = (unsigned char)(255 * HueToRGB(v1, v2, hue - (1.0f / 3)));
	}

	return rgb;
}

float HueToRGB(float v1, float v2, float vH) {
	if (vH < 0)
		vH += 1;

	if (vH > 1)
		vH -= 1;

	if ((6 * vH) < 1)
		return (v1 + (v2 - v1) * 6 * vH);

	if ((2 * vH) < 1)
		return v2;

	if ((3 * vH) < 2)
		return (v1 + (v2 - v1) * ((2.0f / 3) - vH) * 6);

	return v1;
}