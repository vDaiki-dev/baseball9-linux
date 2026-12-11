#pragma once
// Gameplay implementation for App (included after game.h in the single TU).

namespace b9 {

static bool inZone(float x, float y) { return x > 550 && x < 730 && y > 470 && y < 650; }

void App::startGame(bool derby) {
    resetGame();
    g.derby = derby;
    state = Game;
    menu = 0;
    audio.playMusic("game", true);
    if (derby) {
        g.derbySwings = 0; g.derbyHR = 0;
        g.score[0] = g.score[1] = 0;
    }
    beginPitch();
}

void App::resetGame() {
    g = GS{};
    g.rx = 640; g.ry = 560;
    g.msg = "PLAY BALL";
    g.msgT = 1.3f;
    g.waiting = true;
    g.waitT = 1.3f;
    g.inning = 1; g.half = 0;
    g.live = false;
}

void App::beginPitch() {
    if (g.derby) {
        g.live = true; g.resolved = false; g.waiting = false;
        g.pt = 0; g.swingAnim = false; g.last = 0; g.flying = false;
        g.tx = (float)irand(560, 720);
        g.ty = (float)irand(485, 635);
        audio.playSfx(chance(0.5f) ? "throw1" : "throw2");
        return;
    }
    if (g.half == 0) {
        g.live = true; g.resolved = false; g.waiting = false;
        g.pt = 0; g.swingAnim = false; g.last = 0; g.flying = false;
        g.tx = (float)irand(555, 725);
        g.ty = (float)irand(480, 640);
        audio.playSfx(chance(0.5f) ? "throw1" : "throw2");
    } else {
        g.live = false; g.resolved = false; g.waiting = false;
        g.pt = 0; g.swingAnim = false; g.last = 0;
        g.msg = "AIM + THROW"; g.msgT = 99;
    }
}

void App::throwPitch() {
    if (g.half == 0 || g.live || g.resolved || g.waiting) return;
    g.live = true; g.pt = 0;
    g.tx = clampf(g.rx, 430, 850);
    g.ty = clampf(g.ry, 400, 680);
    g.msg = ""; g.msgT = 0;
    audio.playSfx(chance(0.5f) ? "throw3" : "throw4");
}

void App::addBall() {
    g.balls++;
    g.live = false; g.resolved = true;
    if (g.balls >= 4) { addWalk(); return; }
    g.last = 1; g.msg = "BALL"; g.msgT = 0.9f; g.resultT = 0.9f;
    audio.playSfx("miss");
}

void App::addWalk() {
    int runs = 0;
    if ((g.bases & 7) == 7) runs = 1;
    else {
        if (g.bases & 1) {
            if (g.bases & 2) {
                if (g.bases & 4) runs = 1;
                else g.bases |= 4;
            } else g.bases |= 2;
        }
    }
    g.bases |= 1;
    if (runs) {
        if (g.half == 0) g.score[0] += runs; else g.score[1] += runs;
    }
    g.balls = 0; g.strikes = 0;
    g.last = 9; g.msg = runs ? "WALK - RUN SCORES" : "WALK";
    g.msgT = 1.3f; g.resultT = 1.3f; g.live = false; g.resolved = true;
    audio.playSfx("ui");
}

void App::addStrike(bool swinging) {
    g.strikes++;
    g.live = false; g.resolved = true;
    if (g.strikes >= 3) {
        g.outs++; g.strikes = 0; g.balls = 0;
        g.last = 4; g.msg = "STRIKE OUT"; g.msgT = 1.3f; g.resultT = 1.3f;
        audio.playSfx("out");
    } else {
        g.last = 2; g.msg = swinging ? "SWING AND MISS" : "STRIKE";
        g.msgT = 0.9f; g.resultT = 0.9f;
        audio.playSfx("miss");
    }
}

void App::addHit(int n) {
    int runs = 0;
    if (n >= 4) {
        for (int i = 0; i < 3; ++i) if (g.bases & (1 << i)) runs++;
        runs++;
        g.bases = 0;
        g.flyX = (float)irand(300, 980); g.flyY = -80;
    } else {
        int nb = 0;
        for (int i = 0; i < 3; ++i) {
            if (g.bases & (1 << i)) {
                int j = i + n;
                if (j >= 3) runs++; else nb |= 1 << j;
            }
        }
        nb |= 1 << (n - 1);
        g.bases = nb & 7;
        g.flyX = (float)irand(180, 1100); g.flyY = (float)irand(160, 380);
    }
    g.flying = true; g.flyT = 0;
    if (g.half == 0) g.score[0] += runs; else g.score[1] += runs;
    g.derbyHR += (n >= 4);
    g.balls = 0; g.strikes = 0;
    g.last = (n >= 4) ? 8 : 4 + n;
    if (n >= 4) { g.msg = "HOME RUN!"; g.homerT = 2.2f; audio.playSfx("hr"); }
    else {
        g.msg = n == 3 ? "TRIPLE!" : (n == 2 ? "DOUBLE!" : "BASE HIT!");
        audio.playSfx("hit");
    }
    g.msgT = 1.5f; g.resultT = 1.6f; g.live = false; g.resolved = true;
    audio.playSfx("crowd", 0.8f);
}

void App::resolveTake() {
    if (!g.live || g.resolved) return;
    if (g.derby) {
        g.derbySwings++;
        g.last = 2; g.msg = "TAKEN PITCH"; g.msgT = 0.9f; g.resultT = 0.9f;
        g.live = false; g.resolved = true;
        audio.playSfx("miss");
        return;
    }
    if (inZone(g.tx, g.ty)) addStrike(false);
    else addBall();
}

void App::resolveAI() {
    if (!g.live || g.resolved) return;
    bool iz = inZone(g.tx, g.ty);
    int r = irand(0, 99);
    if (!iz) {
        if (r < 52) { addBall(); return; }
        r = (r - 52) * 100 / 48;
    }
    if (r < 44) {
        g.outs++; g.balls = 0; g.strikes = 0;
        g.last = 4; g.msg = "OUT!"; g.msgT = 1.3f; g.resultT = 1.3f;
        g.live = false; g.resolved = true;
        audio.playSfx("out");
    } else if (r < 76) addHit(1);
    else if (r < 88) { g.derbyHR = 0; addHit(2); }
    else if (r < 93) addHit(3);
    else addHit(4);
}

void App::shot(bool power) {
    if (state != Game) return;
    if (g.half == 1) { throwPitch(); return; }
    if (!g.live || g.resolved) return;
    audio.playSfx("swing");
    g.swingAnim = true; g.swingT = 0;
    float diff = std::fabs(g.pt - 1.0f);
    float timing = std::max(0.0f, 1.0f - diff * 2.2f);
    float dist = std::hypot(g.rx - g.tx, g.ry - g.ty);
    float aim = std::max(0.0f, 1.0f - dist / 150.0f);
    if (g.derby) g.derbySwings++;
    if (timing < 0.18f) { addStrike(true); return; }
    if (aim < 0.18f) {
        g.strikes = std::min(2, g.strikes + 1);
        g.last = 3; g.msg = "FOUL BALL"; g.msgT = 0.9f; g.resultT = 0.9f;
        g.live = false; g.resolved = true;
        audio.playSfx("miss");
        return;
    }
    float q = timing * 0.6f + aim * 0.4f + (power ? 0.08f : 0.0f);
    if (g.derby) {
        if (chance(0.05f + q * 0.18f + (power ? 0.10f : 0.0f))) addHit(4);
        else {
            g.last = 4; g.msg = "OUT"; g.msgT = 1.1f; g.resultT = 1.1f;
            g.live = false; g.resolved = true; audio.playSfx("out");
        }
        return;
    }
    int r = irand(0, 99);
    if (r < 5 + (power ? 10 : 0) + (int)(q * 12)) addHit(4);
    else if (r < 22 + (int)(q * 15)) addHit(3);
    else if (r < 48 + (int)(q * 15)) addHit(2);
    else if (r < 78 + (int)(q * 10)) addHit(1);
    else { g.outs++; g.balls = 0; g.strikes = 0; g.last = 4; g.msg = "OUT!"; g.msgT = 1.2f; g.resultT = 1.2f; g.live = false; g.resolved = true; audio.playSfx("out"); }
}

void App::afterResult() {
    if (g.over) return;
    if (g.derby) {
        if (g.derbySwings >= 10) { gameOver(); return; }
        g.resolved = false; g.live = false; g.swingAnim = false; g.homerT = 0;
        beginPitch();
        return;
    }
    if (g.outs >= 3) { endHalf(); return; }
    g.resolved = false; g.live = false; g.swingAnim = false;
    if (g.half == 0) beginPitch();
    else { g.msg = "AIM + THROW"; g.msgT = 99; }
}

void App::endHalf() {
    g.outs = 0; g.balls = 0; g.strikes = 0; g.bases = 0;
    g.live = false; g.resolved = false; g.swingAnim = false;
    g.msgT = 1.7f; g.waitT = 1.7f; g.waiting = true;
    if (g.half == 0) {
        g.half = 1; g.msg = "MIDDLE INNING - YOU PITCH";
        audio.playSfx("inning"); audio.playMusic("game", true);
    } else {
        g.half = 0; g.inning++;
        g.msg = "INNING " + std::to_string(g.inning) + " - YOU BAT";
        audio.playSfx("inning");
        if (g.inning > 3 && g.score[0] != g.score[1]) { gameOver(); return; }
        if (g.inning > 6) { gameOver(); return; }
    }
}

void App::gameOver() {
    g.over = true; g.live = false; g.resolved = false; g.waiting = false;
    state = GameOver; menu = 0;
    g.win = g.score[0] > g.score[1];
    g.tie = g.score[0] == g.score[1];
    audio.playMusic(g.win ? "win" : "lose", false);
}

void App::updateGame(float dt) {
    if (g.msgT > 0) g.msgT -= dt;
    if (g.homerT > 0) g.homerT -= dt;
    if (g.flying) { g.flyT += dt; if (g.flyT > 1.4f) g.flying = false; }
    if (g.swingAnim) { g.swingT += dt; if (g.swingT > 0.30f) g.swingAnim = false; }
    if (state != Game) return;
    if (g.waiting) {
        g.waitT -= dt;
        if (g.waitT <= 0) {
            g.waiting = false;
            if (g.half == 0) beginPitch(); else { g.live = false; g.msg = "AIM + THROW"; g.msgT = 99; }
        }
        return;
    }
    if (g.resolved) {
        g.resultT -= dt;
        if (g.resultT <= 0) afterResult();
        return;
    }
    if (g.live) {
        g.pt += dt * 1.35f;
        if (g.half == 0) {
            if (g.pt > 1.18f) resolveTake();
        } else {
            if (g.pt > 1.02f) resolveAI();
        }
    }
    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    float sp = 260 * dt;
    if (keys[SDL_SCANCODE_LEFT]) g.rx -= sp;
    if (keys[SDL_SCANCODE_RIGHT]) g.rx += sp;
    if (keys[SDL_SCANCODE_UP]) g.ry -= sp;
    if (keys[SDL_SCANCODE_DOWN]) g.ry += sp;
    g.rx = clampf(g.rx, 470, 810);
    g.ry = clampf(g.ry, 430, 690);
}

void App::drawPose(const char* name, float cx, float ground, float h, bool flip) {
    assets.draw(name, cx - h * 0.5f, ground - h, h, h, flip, 255);
}

static const char* swingFrame(float t) {
    if (t < 0.05f) return "sprites/pose/idle03.png";
    if (t < 0.10f) return "sprites/pose/idle05.png";
    if (t < 0.15f) return "sprites/pose/idle09.png";
    if (t < 0.21f) return "sprites/pose/idle16.png";
    if (t < 0.27f) return "sprites/pose/idle19.png";
    return "sprites/pose/idle22.png";
}

void App::drawField() {
    assets.cover("bg/field.png", 0, 0, SW, SH);
    // fielders (original o_throw poses)
    drawPose("sprites/pose/o_throw00.png", 260, 570, 118);
    drawPose("sprites/pose/o_throw04.png", 1010, 570, 118);
    drawPose("sprites/pose/o_throw08.png", 470, 470, 104);
    drawPose("sprites/pose/o_throw06.png", 810, 460, 104);
    drawPose("sprites/pose/o_throw12.png", 250, 320, 88);
    drawPose("sprites/pose/o_throw10.png", 640, 285, 88);
    drawPose("sprites/pose/o_throw14.png", 1030, 320, 88);
    // pitcher (AI when player bats)
    const char* pf[] = {"sprites/pose/o_throw00.png","sprites/pose/o_throw02.png","sprites/pose/o_throw04.png",
                        "sprites/pose/o_throw06.png","sprites/pose/o_throw08.png","sprites/pose/o_throw10.png",
                        "sprites/pose/o_throw12.png","sprites/pose/o_throw14.png"};
    int pi = g.live ? clampi((int)(g.pt * 8), 0, 7) : 0;
    drawPose(pf[pi], 640, 465, g.half == 1 ? 170 : 158);
    // batter (beside the plate, not covering the strike zone)
    const char* bf = g.swingAnim ? swingFrame(g.swingT) : "sprites/pose/idle00.png";
    drawPose(bf, 730, 700, 275, g.half == 1);
    // ball
    if (g.flying) {
        float t = clampf(g.flyT / 1.4f, 0, 1);
        float bx = 640 + (g.flyX - 640) * t;
        float by = 540 + (g.flyY - 540) * t - 240 * std::sin(t * PI);
        assets.draw("ball/ball.png", bx - 15, by - 15, 30, 30);
    } else if (g.live) {
        float t = clampf(g.pt, 0, 1);
        float bx = 640 + (g.tx - 640) * t;
        float by = 330 + (g.ty - 330) * t - 50 * std::sin(t * PI);
        assets.draw("ball/ball.png", bx - 13, by - 13, 26, 26);
    }
    // strike zone + aim
    assets.draw("ui/strike_zone_00.png", 550, 470, 180, 180, false, 185);
    if (g.half == 0) assets.draw("ui/target_cursor_00.png", g.rx - 25, g.ry - 25, 50, 50, false, 235);
    else assets.draw("ui/target_cursor_02.png", g.rx - 20, g.ry - 20, 40, 40, false, 235);
}

void App::drawNum(int n, float x, float y, float h) {
    std::string s = std::to_string(std::max(0, n));
    float w = h * 0.62f;
    for (char c : s) {
        std::string p = "ui/num_img_a_";
        p += c; p += ".png";
        assets.draw(p, x, y, w, h);
        x += w * 0.92f;
    }
}

void App::drawHUD() {
    assets.draw("ui/topbar.png", 0, 0, SW, 48, false, 235);
    // player panel
    assets.draw("ui/pannel_scoreboard.png", 14, 52, 320, 78, false, 245);
    assets.draw(teams[playerTeam].logo, 22, 60, 60, 60);
    text(teams[playerTeam].name, 90, 59, 21, white(), 0, true);
    drawNum(g.score[0], 258, 58, 56);
    // ai panel
    assets.draw("ui/pannel_scoreboard.png", 946, 52, 320, 78, true, 245);
    assets.draw(teams[aiTeam].logo, 1198, 60, 60, 60);
    text(teams[aiTeam].name, 1010, 59, 21, white(), 2, true);
    drawNum(g.score[1], 994, 58, 56);
    // count panel
    assets.draw("ui/pannel_ballcount.png", 440, 58, 400, 66, false, 245);
    text("B " + std::to_string(g.balls) + "    S " + std::to_string(g.strikes) +
         "    O " + std::to_string(g.outs), 640, 72, 24, white(), 1, true);
    // inning
    assets.draw(g.half == 0 ? "ui/inning_top.png" : "ui/inning_bot.png", 592, 10, 26, 26);
    text("INNING " + std::to_string(g.inning), 628, 10, 20, gold(), 0, true);
    // outs dots
    for (int i = 0; i < 3; ++i) assets.draw(i < g.outs ? "ui/out_on.png" : "ui/out_off.png", 1218, 80 + i * 22, 18, 18);
    // bases
    assets.draw("ui/bases.png", 1070, 510, 150, 150, false, 240);
    if (g.bases & 1) assets.draw("ui/out_on.png", 1184, 598, 22, 22);
    if (g.bases & 2) assets.draw("ui/out_on.png", 1132, 548, 22, 22);
    if (g.bases & 4) assets.draw("ui/out_on.png", 1080, 598, 22, 22);
    // message
    if (g.msgT > 0 && !g.msg.empty()) {
        assets.draw("ui/game_msg_bg.png", 390, 250, 500, 62, false, 225);
        text(g.msg, 640, 262, 25, gold(), 1, true);
    }
    if (g.homerT > 0) {
        float a = clampf(g.homerT * 1.4f, 0, 1);
        assets.draw("ui/game_homerun.png", 390, 300, 500, 200, false, (Uint8)(220 * a));
    }
    // controls / pitch
    assets.draw("ui/game_msg_bg.png", 350, 672, 580, 38, false, 210);
    if (g.half == 0)
        text("MOUSE aim   SPACE/CLICK swing   SHIFT power   P pause", 640, 681, 15, gray(), 1, true);
    else {
        const char* pt[] = {"FASTBALL", "CURVE", "SLIDER", "CHANGEUP"};
        text(std::string("AIM + 1-4 PITCH [") + pt[g.pitchType] + "]   SPACE/CLICK throw   P pause",
             640, 681, 15, gray(), 1, true);
    }
    if (g.derby) text("DERBY  HR " + std::to_string(g.derbyHR) + " / " + std::to_string(g.derbySwings) + " swings",
                      640, 150, 21, gold(), 1, true);
}

void App::drawGame() {
    drawField();
    drawHUD();
}

void App::drawPause() {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 150);
    SDL_Rect all{0, 0, SW, SH}; SDL_RenderFillRect(ren, &all);
    panel(440, 190, 400, 360);
    text("PAUSED", 640, 220, 34, white(), 1, true);
    const char* labels[] = {"RESUME", "RESTART", "MAIN MENU"};
    for (int i = 0; i < 3; ++i) button(500, 280 + i * 70, 280, 54, labels[i], menu == i);
}

void App::drawGameOver() {
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 170);
    SDL_Rect all{0, 0, SW, SH}; SDL_RenderFillRect(ren, &all);
    panel(390, 160, 500, 390);
    text("GAME OVER", 640, 190, 38, white(), 1, true);
    if (g.derby) {
        text("HOME RUNS: " + std::to_string(g.derbyHR) + " / 10", 640, 275, 30, gold(), 1, true);
        text("SWINGS: " + std::to_string(g.derbySwings), 640, 320, 20, gray(), 1, true);
    } else {
        text(std::string(teams[playerTeam].name) + "  " + std::to_string(g.score[0]) +
             "   -   " + std::to_string(g.score[1]) + "  " + teams[aiTeam].name,
             640, 270, 28, white(), 1, true);
        text(g.tie ? "TIE GAME" : (g.win ? "YOU WIN" : "YOU LOSE"), 640, 325, 30,
             g.win ? gold() : gray(), 1, true);
    }
    button(500, 420, 280, 54, "PLAY AGAIN", menu == 0);
    button(500, 490, 280, 54, "MAIN MENU", menu == 1);
}

void App::pauseAction(int i) {
    if (i == 0) { state = Game; menu = 0; audio.playMusic("game", true); }
    else if (i == 1) { startGame(g.derby); }
    else { state = Title; menu = 0; audio.playMusic("menu", true); }
}

void App::overAction(int i) {
    if (i == 0) { startGame(g.derby); }
    else { state = Title; menu = 0; audio.playMusic("menu", true); }
}

} // namespace b9
