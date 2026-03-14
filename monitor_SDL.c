

#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL.h>
#include <stdbool.h>

struct color
{
    int r;
    int g;
    int b;
};

struct color *colors;
struct color currentColor = {255, 0, 0};
int colorsLen;
void addColor(int r, int g, int b)
{
    struct color colorObj = {r, g, b};
    colors[colorsLen] = colorObj;
    colorsLen++;
}
int initColors()
{
    colorsLen = 0;
    colors = (struct color *)malloc(sizeof(struct color) * 20);
    addColor(255, 200, 0);
    addColor(255, 100, 0);
    addColor(255, 30, 0);
    addColor(255, 0, 20);
    addColor(255, 0, 70);
    addColor(255, 0, 120);
    addColor(255, 0, 180);
    addColor(255, 0, 250);
    addColor(155, 0, 250);
    addColor(55, 0, 0);
    return 0;
}

void background(SDL_Renderer *renderer, int r, int g, int b)
{
    SDL_SetRenderDrawColor(renderer, r, g, b, 255); // Black
    SDL_RenderClear(renderer);
}

void drawRectStroke(SDL_Renderer *renderer, int x, int y, int w, int h)
{
    SDL_Rect rect = {x, y, w, h};
    SDL_SetRenderDrawColor(renderer, currentColor.r, currentColor.g, currentColor.b, 255);
    SDL_RenderDrawRect(renderer, &rect);
}

void drawRectFill(SDL_Renderer *renderer, int x, int y, int w, int h)
{
    SDL_Rect rect = {x, y, w, h};
    SDL_SetRenderDrawColor(renderer, currentColor.r, currentColor.g, currentColor.b, 255);
    SDL_RenderFillRect(renderer, &rect);
}