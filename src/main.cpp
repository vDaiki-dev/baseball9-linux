// BASEBALL 9 - Linux Edition. Personal educational fan port.
// Original game and assets (c) Playus Soft. Code MIT. Not affiliated.
#include "game.h"
#include "play.h"

using namespace b9;

static bool saveShot(SDL_Renderer* r, const std::string& path) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormat(0, SW, SH, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s) return false;
    bool ok = SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_RGBA32, s->pixels, s->pitch) == 0;
    if (ok) ok = stbi_write_png(path.c_str(), SW, SH, 4, s->pixels, s->pitch) != 0;
    SDL_FreeSurface(s);
    return ok;
}

int main(int argc, char** argv) {
    bool selftest = false, screenshot = false;
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--selftest")) selftest = true;
        if (!strcmp(argv[i], "--screenshot")) screenshot = true;
    }
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
    if (selftest) flags |= SDL_WINDOW_HIDDEN;
    SDL_Window* win = SDL_CreateWindow("BASEBALL 9 - Linux Edition", SDL_WINDOWPOS_CENTERED,
                                       SDL_WINDOWPOS_CENTERED, 1280, 720, flags);
    if (!win) { fprintf(stderr, "Window: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { fprintf(stderr, "Renderer: %s\n", SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(ren, SW, SH);
    SDL_SetWindowMinimumSize(win, 960, 540);

    App app(win, ren);
    app.init();

    if (selftest) {
        const char* req[] = {"bg/title_bg.jpg", "bg/field.png", "ui/logo.png", "ui/pannel_scoreboard.png",
                             "ui/strike_zone_00.png", "sprites/pose/idle00.png", "sprites/pose/o_throw08.png",
                             "sprites/face/100.png", "ball/ball.png", "team/bears.png",
                             "ui/game_homerun.png", "ui/bases.png", "ui/num_img_a_0.png"};
        int good = 0;
        for (auto p : req) if (app.assets.has(p)) ++good;
        printf("assets %d/%d font=%d audio=%zu\n", good, (int)(sizeof(req) / sizeof(req[0])),
               app.font.ok ? 1 : 0, app.audio.sounds.size());
        app.state = Game;
        app.startGame(false);
        app.update(0.2f);
        app.draw();
        SDL_RenderPresent(ren);
        bool ok = good == (int)(sizeof(req) / sizeof(req[0])) && app.font.ok && !app.audio.sounds.empty();
        printf(ok ? "SELFTEST OK\n" : "SELFTEST FAILED\n");
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return ok ? 0 : 1;
    }

    if (screenshot) {
        app.state = Title;
        app.draw();
        SDL_RenderPresent(ren);
        saveShot(ren, "docs/screenshot-title.png");
        app.startGame(false);
        for (int i = 0; i < 20; ++i) app.update(1.0f / 60.0f);
        app.draw();
        SDL_RenderPresent(ren);
        saveShot(ren, "docs/screenshot-game.png");
        SDL_DestroyRenderer(ren);
        SDL_DestroyWindow(win);
        SDL_Quit();
        return 0;
    }

    app.runLoop();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
