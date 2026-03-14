

#include "cdr.h"
#include "monitor_SDL.c"
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>

int main()
{

  

    char *FilePath = "./extracted/content/root.dat"; // مسیر فایل CDR

    CDR cdrfile = cdr_open(FilePath);

    RIFFCDR riffcdr = cdr_riff_decode(cdrfile);

    printf("chunksLayerIndex %i\n", riffcdr.chunksLayerIndex);
    printf("listsLayerIndex %i\n", riffcdr.listsLayerIndex);

    for (int i = 0; i < riffcdr.chunksIndex; i++)
    {
        char chunkId[4] = {
            riffcdr.chunks[i].ChunkID[0],
            riffcdr.chunks[i].ChunkID[1],
            riffcdr.chunks[i].ChunkID[2],
            riffcdr.chunks[i].ChunkID[3]};

        if (strcmp(chunkId, "vrsn") == 0)
        {
            printRIFFChunk(riffcdr.chunks[i]);
            for (int j = 0; j < riffcdr.chunks[i].ChunkSize; j++)
            {
                printf("%d ", riffcdr.chunks[i].ChunkData[j]);
            }
            printf("\n");

            uint64_t number = 0;

            for (int j = 9; j < 11; j++)
            {
                number = (number << 8) | riffcdr.chunks[i].ChunkData[j];
            }

            printf("عدد معادل: %lu\n", number);
        }
    }

    // fver
    // loda
    // vrsn
    for (int i = 0; i < riffcdr.listsIndex; i++)
    {
        printRIFFList(riffcdr.lists[i]);
    }

    return 0;
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return 1;
    }

    initColors();
    int width = 1000;
    int height = 1000;

    SDL_Window *window = SDL_CreateWindow(
        "SDL2 Simple Project",  // Window title
        SDL_WINDOWPOS_CENTERED, // Initial x position
        SDL_WINDOWPOS_CENTERED, // Initial y position
        width,                  // Width
        height,                 // Height
        SDL_WINDOW_SHOWN        // Flags
    );

    if (window == NULL)
    {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    // Create a renderer
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL)
    {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Clear the screen with a black color
    background(renderer, 210, 210, 210);

    int spaceNum = 0;

    for (int i = 0; i < riffcdr.chunksIndex; i++)
    {
        if (riffcdr.chunks[i].ChunkLayerNum < 1)
        {
            double y = (((double)riffcdr.chunks[i].ChunkOffset - 12 * 2) / (long)riffcdr.size) * height;
            double h = (((double)riffcdr.chunks[i].ChunkSize + 12) / (long)riffcdr.size) * height;

            // printf("%f  %f  %ld  %d \n", y, h, riffcdr.chunks[i].ChunkOffset, riffcdr.chunks[i].ChunkSize);
            currentColor = colors[riffcdr.chunks[i].ChunkLayerNum];
            // spaceNum =   riffcdr.chunks[i].ChunkLayerNum * 2;
            drawRectFill(renderer, 0 + spaceNum, (int)y, width / 2 - spaceNum * 2, (int)h);
        }

        // printRIFFList(riffcdr.lists[i]);
    }
    for (int i = 0; i < riffcdr.listsIndex; i++)
    {
        if (riffcdr.lists[i].ListLayerNum < 1)
        {
            double y = (((double)riffcdr.lists[i].ListOffset - 12 * 2) / (long)riffcdr.size) * height;
            double h = (((double)riffcdr.lists[i].ListSize + 12) / (long)riffcdr.size) * height;
            // printf("%d\n", riffcdr.lists[i].ListLayerNum);
            // printf("%f  %f  %ld  %d \n", y, h, riffcdr.lists[i].ListOffset, riffcdr.lists[i].ListSize);
            currentColor.r = 0;
            currentColor.g = 0;
            currentColor.b = 0;
            //  spaceNum =   riffcdr.chunks[i].ChunkLayerNum * 2;
            drawRectStroke(renderer, 0 + spaceNum, (int)y, width / 2 - spaceNum * 2, (int)h);
        }

        // printRIFFList(riffcdr.lists[i]);
    }

    // drawRectFill(renderer, 0, 0, 300, 300);

    // Present the rendered frame
    SDL_RenderPresent(renderer);

    // Main loop flag
    bool running = true;
    SDL_Event event;
    // Main loop
    while (running)
    {
        // Handle events
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                running = false;
            }
        }
        SDL_Delay(40);
    }

    // Clean up
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    close_riff_cdr(cdrfile);
}
