#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>

#define WIDTH 1000
#define HEIGHT 900
#define NUM_POINTS 50
#define NUM_COLORS (NUM_POINTS / 5)

struct HSL { float H, S, L; };
struct RGB { unsigned char R, G, B; };

struct Point {
    int x, y;
    struct RGB color;
};

struct RGB current_palette[NUM_COLORS];
struct Point points[NUM_POINTS];

void putPointsRandom(struct Point pts[NUM_POINTS]);
void generateVoronoi(uint32_t *pixels, struct Point pts[NUM_POINTS], SDL_PixelFormat *fmt);
float HueToRGB(float v1, float v2, float vH);
struct RGB HSL_to_RGB(struct HSL hsl);
void choosePaletteStyle(float *outSat, float *outLight);
void generatePalette();

int main(int argc, char *argv[])
{
    srand(time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        printf("SDL init error: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow(
        "Voronoi Tessellation",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIDTH, HEIGHT,
        SDL_WINDOW_SHOWN
    );

    if (!window) {
        printf("Window creation error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(
        window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!renderer) {
        printf("Renderer creation error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_Texture *texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        WIDTH, HEIGHT
    );

    uint32_t *pixelBuffer = malloc(WIDTH * HEIGHT * sizeof(uint32_t));

    // Prepare palette and points
    generatePalette();
    putPointsRandom(points);

    // Generate first frame
    {
        SDL_PixelFormat *fmt = SDL_AllocFormat(SDL_PIXELFORMAT_ARGB8888);
        generateVoronoi(pixelBuffer, points, fmt);
        SDL_FreeFormat(fmt);
    }

    bool running = true;
    SDL_Event e;

    while (running)
    {
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
                running = false;

            if (e.type == SDL_MOUSEBUTTONDOWN) {
                putPointsRandom(points);

                SDL_PixelFormat *fmt = SDL_AllocFormat(SDL_PIXELFORMAT_ARGB8888);
                generateVoronoi(pixelBuffer, points, fmt);
                SDL_FreeFormat(fmt);
            }
        }

        // Upload pixels to the texture
        SDL_UpdateTexture(texture, NULL, pixelBuffer, WIDTH * sizeof(uint32_t));

        // Render
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, NULL, NULL);
        SDL_RenderPresent(renderer);

        SDL_Delay(1);
    }

    free(pixelBuffer);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

void putPointsRandom(struct Point pts[NUM_POINTS])
{
    for (int i = 0; i < NUM_POINTS; i++) {
        pts[i].x = rand() % WIDTH;
        pts[i].y = rand() % HEIGHT;
        pts[i].color = current_palette[rand() % NUM_COLORS];
    }
}

void generateVoronoi(uint32_t *pixels, struct Point pts[NUM_POINTS], SDL_PixelFormat *fmt)
{
    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            int bestDist = INT_MAX;
            struct RGB bestColor = {0};

            for (int i = 0; i < NUM_POINTS; i++)
            {
                int dx = pts[i].x - x;
                int dy = pts[i].y - y;
                int dist = dx * dx + dy * dy;

                if (dist < bestDist) {
                    bestDist = dist;
                    bestColor = pts[i].color;
                }
            }

            pixels[y * WIDTH + x] =
                SDL_MapRGB(fmt, bestColor.R, bestColor.G, bestColor.B);
        }
    }
}

struct RGB HSL_to_RGB(struct HSL hsl)
{
    struct RGB rgb;

    if (hsl.S == 0) {
        unsigned char L = (unsigned char)(hsl.L * 255);
        rgb.R = rgb.G = rgb.B = L;
    } else {
        float hue = hsl.H / 360.0f;
        float v2 = (hsl.L < 0.5f)
            ? hsl.L * (1 + hsl.S)
            : (hsl.L + hsl.S - hsl.L * hsl.S);
        float v1 = 2 * hsl.L - v2;

        rgb.R = (unsigned char)(255 * HueToRGB(v1, v2, hue + 1.0f/3.0f));
        rgb.G = (unsigned char)(255 * HueToRGB(v1, v2, hue));
        rgb.B = (unsigned char)(255 * HueToRGB(v1, v2, hue - 1.0f/3.0f));
    }
    return rgb;
}

float HueToRGB(float v1, float v2, float vH)
{
	if (vH < 0) vH += 1;
	if (vH > 1) vH -= 1;

	if (6 * vH < 1)
		return v1 + (v2 - v1) * 6 * vH;

	if (2 * vH < 1)
		return v2;

	if (3 * vH < 2)
		return v1 + (v2 - v1) * (2.0f/3.0f - vH) * 6;

	return v1;
}

void choosePaletteStyle(float *outSat, float *outLight)
{
    float styles[4][2] = {
        {0.8f, 0.5f},
        {0.6f, 0.65f},
        {0.9f, 0.35f},
        {0.4f, 0.45f}
    };
    int s = rand() % 4;
    *outSat = styles[s][0];
    *outLight = styles[s][1];
}

void generatePalette()
{
    float S, L;
    choosePaletteStyle(&S, &L);

    float hueList[NUM_COLORS];
    int count = 0;
    float minHueDist = 40.0f;

    while (count < NUM_COLORS) {
        float h = rand() % 360;
        bool ok = true;

        for (int i = 0; i < count; i++) {
            float d = fabsf(h - hueList[i]);
            if (d > 180) d = 360 - d;
            if (d < minHueDist) { ok = false; break; }
        }

        if (ok) hueList[count++] = h;
    }

    for (int i = 0; i < NUM_COLORS; i++) {
        float h = hueList[i];
        float s = S + ((rand()/(float)RAND_MAX)*0.2f - 0.1f);
        float l = L + ((rand()/(float)RAND_MAX)*0.15f - 0.075f);

        if (s < 0) s = 0; if (s > 1) s = 1;
        if (l < 0) l = 0; if (l > 1) l = 1;

        current_palette[i] = HSL_to_RGB((struct HSL){h, s, l});
    }
}
