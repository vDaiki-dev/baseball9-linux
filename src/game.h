#pragma once
#include "common.h"

namespace b9 {

enum State { Title, TeamSelect, HowTo, Settings, Credits, Game, Pause, GameOver };

struct App {
    SDL_Window* win = nullptr;
    SDL_Renderer* ren = nullptr;
    Assets assets;
    Font font;
    Audio audio;
    State state = Title;
    bool run = true;
    int menu = 0, mouseX = 640, mouseY = 360;
    int playerTeam = 0, aiTeam = 1, teamPhase = 0, teamSel = 0;
    bool musicOn = true, sfxOn = true, fullscreen = false;

    struct Team { const char* name; const char* logo; };
    Team teams[7] = {
        {"BEARS", "team/bears.png"}, {"BEES", "team/bees.png"},
        {"BANANAS", "team/banana_01.png"}, {"SHARKS", "team/sharks_01.png"},
        {"TIGERS", "team/tigers.png"}, {"EAGLES", "team/eagles.png"},
        {"BLUE BEARS", "team/bears_01.png"}
    };

    struct GS {
        bool derby = false;
        int inning = 1, half = 0;      // half 0 = player bats, 1 = player pitches
        int outs = 0, balls = 0, strikes = 0, bases = 0;
        int score[2] = {0, 0};
        int derbySwings = 0, derbyHR = 0;
        bool over = false, win = false, tie = false;
        bool live = false, resolved = false, waiting = false;
        float pt = 0, waitT = 0, resultT = 0, swingT = 0, msgT = 0, homerT = 0;
        bool swingAnim = false;
        float tx = 640, ty = 560, rx = 640, ry = 560;
        int pitchType = 0;
        int last = 0;                   // 1 ball 2 strike 3 foul 4 out 5-7 hit 8 hr 9 walk
        std::string msg;
        bool flying = false;
        float flyT = 0, flyX = 640, flyY = 560;
    } g;

    App(SDL_Window* w, SDL_Renderer* r) : win(w), ren(r), assets(r, findAssetRoot()) {}

    bool init() {
        if (!font.load(ren, assets.root + "font/roboto-bold.ttf"))
            SDL_Log("Font failed");
        audio.init();
        auto B = [&](const char* key, const char* f) { audio.load(key, assets.root + "audio/bgm/" + f); };
        auto S = [&](const char* key, const char* f) { audio.load(key, assets.root + "audio/sfx/" + f); };
        B("menu", "lobby_17189430.ogg");
        B("game", "opening_8625938.ogg");
        B("win", "win_16874782.ogg");
        B("lose", "lose_19659545.ogg");
        B("pause", "pause_8687994.ogg");
        B("inning", "inningchange_16871973.ogg");
        B("homer", "homerun_21329890.ogg");
        S("throw1", "throw1_fb.wav"); S("throw2", "throw2_fb.wav");
        S("throw3", "throw3_fb.wav"); S("throw4", "throw4_fb.wav");
        S("swing", "swing_fs_59992.wav");
        S("hit", "impact_4_30819436.wav");
        S("miss", "miss_19608280.wav");
        S("hr", "homerun_eff_1_26520950.wav");
        S("ui", "positive_notification_gs_afg3209.wav");
        S("out", "warning_11268328.wav");
        S("crowd", "crowd1_19749410.ogg");
        S("catch", "catch_18896642_03.wav");
        audio.playMusic("menu", true);
        return true;
    }

    SDL_Color white() const { return SDL_Color{255, 255, 255, 255}; }
    SDL_Color gray() const { return SDL_Color{190, 195, 205, 255}; }
    SDL_Color gold() const { return SDL_Color{255, 206, 70, 255}; }

    void text(const std::string& s, float x, float y, float size, SDL_Color c, int a = 0, bool sh = true) {
        font.draw(ren, s, x, y, size, c, a, sh);
    }
    void panel(float x, float y, float w, float h, Uint8 alpha = 235) {
        assets.draw("ui/newmsgbox.png", x, y, w, h, false, alpha);
    }
    void button(float x, float y, float w, float h, const std::string& label, bool sel, bool flip = false) {
        assets.draw(sel ? "ui/btn_simple_blue.png" : "ui/btn_simple_dark.png", x, y, w, h, flip, 240);
        if (sel) assets.draw("ui/ui_btn_box_sel.png", x - 6, y - 6, w + 12, h + 12, false, 230);
        text(label, x + w * 0.5f, y + h * 0.5f - 14, 23, sel ? white() : gray(), 1, true);
    }
    SDL_Rect menuRect(int i) const { return SDL_Rect{470, 300 + i * 62, 340, 50}; }

    void mapMouse(int wx, int wy) {
        float lx = 0, ly = 0;
        SDL_RenderWindowToLogical(ren, wx, wy, &lx, &ly);
        mouseX = (int)lx; mouseY = (int)ly;
    }
    void toggleFull() {
        fullscreen = !fullscreen;
        SDL_SetWindowFullscreen(win, fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
    }

    void activateTitle(int i) {
        audio.playSfx("ui");
        if (i == 0) { state = TeamSelect; teamPhase = 0; teamSel = playerTeam; }
        else if (i == 1) { startGame(true); }
        else if (i == 2) { state = HowTo; }
        else if (i == 3) { state = Settings; menu = 0; }
        else if (i == 4) { state = Credits; }
        else if (i == 5) { run = false; }
    }

    void confirmTeam() {
        if (teamPhase == 0) {
            playerTeam = teamSel;
            teamPhase = 1;
            teamSel = (teamSel + 1) % 7;
            audio.playSfx("ui");
        } else {
            aiTeam = teamSel;
            audio.playSfx("ui");
            startGame(false);
        }
    }

    void toggleSetting(int i) {
        if (i == 0) { musicOn = !musicOn; audio.setMusicVol(musicOn ? 0.32f : 0.0f); }
        else if (i == 1) { sfxOn = !sfxOn; audio.setSfxVol(sfxOn ? 0.75f : 0.0f); }
        else if (i == 2) { toggleFull(); }
        else { state = Title; audio.playMusic("menu", true); }
        audio.playSfx("ui");
    }

    void handleEvent(const SDL_Event& e) {
        if (e.type == SDL_QUIT) { run = false; return; }
        if (e.type == SDL_MOUSEMOTION) { mapMouse(e.motion.x, e.motion.y); }
        if (e.type == SDL_MOUSEBUTTONDOWN) {
            mapMouse(e.button.x, e.button.y);
            bool left = e.button.button == SDL_BUTTON_LEFT;
            bool right = e.button.button == SDL_BUTTON_RIGHT;
            if (state == Title) {
                for (int i = 0; i < 6; ++i) if (left && pointIn(menuRect(i), mouseX, mouseY)) { menu = i; activateTitle(i); }
            } else if (state == TeamSelect) {
                if (left) {
                    for (int i = 0; i < 7; ++i) {
                        int col = i % 4, row = i / 4;
                        SDL_Rect r{150 + col * 250, 165 + row * 195, 220, 170};
                        if (pointIn(r, mouseX, mouseY)) { teamSel = i; confirmTeam(); }
                    }
                }
            } else if (state == HowTo || state == Credits) {
                if (left && pointIn(SDL_Rect{520, 590, 240, 52}, mouseX, mouseY)) { state = Title; audio.playMusic("menu", true); }
            } else if (state == Settings) {
                for (int i = 0; i < 4; ++i) if (left && pointIn(SDL_Rect{300, 190 + i * 80, 680, 58}, mouseX, mouseY)) { menu = i; toggleSetting(i); }
            } else if (state == Game) {
                if (left) shot(false);
                if (right) shot(true);
            } else if (state == Pause) {
                for (int i = 0; i < 3; ++i) if (left && pointIn(SDL_Rect{500, 270 + i * 70, 280, 54}, mouseX, mouseY)) { menu = i; pauseAction(i); }
            } else if (state == GameOver) {
                for (int i = 0; i < 2; ++i) if (left && pointIn(SDL_Rect{500, 420 + i * 70, 280, 54}, mouseX, mouseY)) { menu = i; overAction(i); }
            }
            return;
        }
        if (e.type != SDL_KEYDOWN) return;
        SDL_Keycode k = e.key.keysym.sym;
        if (k == SDLK_F11) { toggleFull(); return; }
        if (k == SDLK_ESCAPE) {
            if (state == Title) run = false;
            else if (state == Game) { state = Pause; menu = 0; audio.playMusic("pause", true); }
            else if (state == Pause) { state = Game; menu = 0; audio.playMusic("game", true); }
            else if (state == GameOver) { state = Title; audio.playMusic("menu", true); }
            else { state = Title; audio.playMusic("menu", true); }
            return;
        }
        if (state == Title) {
            if (k == SDLK_UP) menu = (menu + 5) % 6;
            if (k == SDLK_DOWN) menu = (menu + 1) % 6;
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) activateTitle(menu);
        } else if (state == TeamSelect) {
            if (k == SDLK_LEFT) teamSel = (teamSel + 6) % 7;
            if (k == SDLK_RIGHT) teamSel = (teamSel + 1) % 7;
            if (k == SDLK_UP) teamSel = (teamSel + 3) % 7;
            if (k == SDLK_DOWN) teamSel = (teamSel + 4) % 7;
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) confirmTeam();
        } else if (state == Settings) {
            if (k == SDLK_UP) menu = (menu + 3) % 4;
            if (k == SDLK_DOWN) menu = (menu + 1) % 4;
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) toggleSetting(menu);
        } else if (state == Game) {
            if (k == SDLK_p) { state = Pause; menu = 0; audio.playMusic("pause", true); return; }
            if (k == SDLK_SPACE) shot((SDL_GetModState() & KMOD_SHIFT) != 0);
            if (k >= SDLK_1 && k <= SDLK_4) g.pitchType = k - SDLK_1;
        } else if (state == Pause) {
            if (k == SDLK_UP) menu = (menu + 2) % 3;
            if (k == SDLK_DOWN) menu = (menu + 1) % 3;
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) pauseAction(menu);
        } else if (state == GameOver) {
            if (k == SDLK_LEFT || k == SDLK_UP) menu = 0;
            if (k == SDLK_RIGHT || k == SDLK_DOWN) menu = 1;
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) overAction(menu);
        }
    }

    void update(float dt) {
        if (state == Game) updateGame(dt);
    }

    void drawTitle() {
        assets.cover("bg/title_bg.jpg", 0, 0, SW, SH);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 80);
        SDL_Rect low{0, 270, SW, 450};
        SDL_RenderFillRect(ren, &low);
        text("BASEBALL 9", 640, 58, 92, white(), 1, true);
        text("LINUX EDITION", 640, 236, 25, gold(), 1, true);
        for (int i = 0; i < 6; ++i) {
            const char* labels[] = {"EXHIBITION", "HOME RUN DERBY", "CONTROLS", "SETTINGS", "CREDITS", "QUIT"};
            button(menuRect(i).x, menuRect(i).y, menuRect(i).w, menuRect(i).h, labels[i], menu == i);
        }
        text("Personal educational fan port - assets (c) Playus Soft - not affiliated", 640, 682, 15, gray(), 1, true);
        text("v1.0.0  |  F11 fullscreen", 640, 702, 14, gray(), 1, true);
    }

    void drawTeamSelect() {
        assets.cover("bg/title_bg.jpg", 0, 0, SW, SH);
        SDL_SetRenderDrawColor(ren, 4, 10, 18, 150);
        SDL_Rect all{0, 0, SW, SH}; SDL_RenderFillRect(ren, &all);
        panel(100, 60, 1080, 590);
        text(teamPhase == 0 ? "SELECT YOUR TEAM" : "SELECT OPPONENT", 640, 88, 34, white(), 1, true);
        text(std::string("PLAYER: ") + teams[playerTeam].name, 640, 128, 19, gold(), 1, true);
        for (int i = 0; i < 7; ++i) {
            int col = i % 4, row = i / 4;
            SDL_Rect r{150 + col * 250, 165 + row * 195, 220, 170};
            assets.draw(teamSel == i ? "ui/ui_btn_box_sel.png" : "ui/btn_simple_dark.png",
                        r.x, r.y, r.w, r.h, false, 245);
            assets.draw(teams[i].logo, r.x + 58, r.y + 16, 104, 104);
            text(teams[i].name, r.x + r.w / 2, r.y + 132, 20, teamSel == i ? white() : gray(), 1, true);
        }
        text("ARROWS / MOUSE to choose   ENTER / CLICK to confirm   ESC to go back", 640, 610, 17, gray(), 1, true);
    }

    void drawInfo(const std::string& title, const std::vector<std::string>& lines, bool back = true) {
        assets.cover("bg/title_bg.jpg", 0, 0, SW, SH);
        SDL_SetRenderDrawColor(ren, 3, 8, 14, 160); SDL_Rect all{0, 0, SW, SH}; SDL_RenderFillRect(ren, &all);
        panel(150, 70, 980, 580);
        text(title, 640, 98, 38, white(), 1, true);
        float y = 175;
        for (auto& l : lines) { text(l, 205, y, 20, gray(), 0, true); y += 31; }
        if (back) button(520, 592, 240, 48, "BACK", false);
    }

    void drawSettings() {
        assets.cover("bg/title_bg.jpg", 0, 0, SW, SH);
        SDL_SetRenderDrawColor(ren, 3, 8, 14, 160); SDL_Rect all{0, 0, SW, SH}; SDL_RenderFillRect(ren, &all);
        panel(190, 80, 900, 560);
        text("SETTINGS", 640, 108, 38, white(), 1, true);
        const char* names[4] = {"MUSIC", "SOUND FX", "FULLSCREEN", "BACK"};
        const char* vals[4] = {musicOn ? "ON" : "OFF", sfxOn ? "ON" : "OFF", fullscreen ? "ON" : "OFF", ""};
        for (int i = 0; i < 4; ++i) {
            button(300, 190 + i * 80, 680, 58, names[i], menu == i);
            if (i < 3) text(vals[i], 960, 204 + i * 80, 24, gold(), 2, true);
        }
        text("ARROWS + ENTER / CLICK", 640, 590, 17, gray(), 1, true);
    }

    void draw() {
        SDL_SetRenderDrawColor(ren, 7, 12, 20, 255);
        SDL_RenderClear(ren);
        if (state == Title) drawTitle();
        else if (state == TeamSelect) drawTeamSelect();
        else if (state == HowTo) {
            drawInfo("CONTROLS", {
                "BATTING",
                "  Move reticle: MOUSE or ARROW KEYS",
                "  Swing: SPACE or LEFT CLICK",
                "  Power swing: SHIFT+SPACE or RIGHT CLICK",
                "  Aim at the pitch and time the swing as the ball reaches the plate.",
                "",
                "PITCHING",
                "  Aim: MOUSE or ARROW KEYS",
                "  Select pitch: 1 2 3 4",
                "  Throw: SPACE or LEFT CLICK",
                "",
                "P / ESC pause   F11 fullscreen   ESC back"
            });
        } else if (state == Settings) drawSettings();
        else if (state == Credits) {
            drawInfo("CREDITS", {
                "BASEBALL 9 - LINUX EDITION",
                "A personal, educational, non-commercial fan port.",
                "",
                "Original game, art, UI, fonts and audio: Playus Soft.",
                "All original assets remain the property of Playus Soft.",
                "This project is not affiliated with or endorsed by Playus Soft.",
                "",
                "Native Linux port: C++17 + SDL2.",
                "Rendering: stb_image + stb_truetype. Audio: WAV + stb_vorbis.",
                "No APK is distributed. No ads, purchases or monetization.",
                "",
                "Thank you to the original developers and artists."
            });
        } else {
            drawGame();
            if (state == Pause) drawPause();
            if (state == GameOver) drawGameOver();
        }
    }

    void runLoop() {
        Uint64 prev = SDL_GetPerformanceCounter();
        while (run) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) handleEvent(e);
            Uint64 now = SDL_GetPerformanceCounter();
            float dt = std::min(0.05f, (float)(now - prev) / (float)SDL_GetPerformanceFrequency());
            prev = now;
            update(dt);
            draw();
            SDL_RenderPresent(ren);
            Uint32 ms = (Uint32)(dt * 1000);
            if (ms < 16) SDL_Delay(16 - ms);
        }
    }

    // implemented in play.h
    void startGame(bool derby);
    void resetGame();
    void updateGame(float dt);
    void beginPitch();
    void throwPitch();
    void shot(bool power);
    void resolveTake();
    void resolveAI();
    void afterResult();
    void endHalf();
    void gameOver();
    void addHit(int n);
    void addWalk();
    void addBall();
    void addStrike(bool swinging);
    void drawGame();
    void drawField();
    void drawHUD();
    void drawPause();
    void drawGameOver();
    void drawPose(const char* name, float cx, float ground, float h, bool flip = false);
    void drawNum(int n, float x, float y, float h);
    void pauseAction(int i);
    void overAction(int i);
};

} // namespace b9
