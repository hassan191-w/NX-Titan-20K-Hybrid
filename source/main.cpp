#include <switch.h>
#include <switch/services/pl.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "titan_config.hpp"

namespace {
using titan::Color;
using titan::Profile;

SDL_Window* gWindow = nullptr;
SDL_Renderer* gRenderer = nullptr;
TTF_Font* gFont = nullptr;
TTF_Font* gSmallFont = nullptr;
PadState gPad{};
PlFontData gSharedFont{};

int gProfileIndex = 1;
bool gShowDetails = true;
bool gRunning = true;
Uint32 gStartTicks = 0;

SDL_Color toSDL(Color c) { return {c.r, c.g, c.b, c.a}; }

void setColor(SDL_Color c) {
    SDL_SetRenderDrawColor(gRenderer, c.r, c.g, c.b, c.a);
}

void fillRect(const SDL_Rect& r, SDL_Color c) {
    setColor(c);
    SDL_RenderFillRect(gRenderer, &r);
}

void outlineRect(const SDL_Rect& r, SDL_Color c, int thickness = 1) {
    setColor(c);
    for (int i = 0; i < thickness; ++i) {
        SDL_Rect edge{r.x + i, r.y + i, r.w - 2 * i, r.h - 2 * i};
        if (edge.w > 0 && edge.h > 0) SDL_RenderDrawRect(gRenderer, &edge);
    }
}

void drawText(const std::string& value, int x, int y, SDL_Color color,
              TTF_Font* font = nullptr) {
    TTF_Font* useFont = font ? font : gFont;
    if (!useFont) return;
    SDL_Surface* surface = TTF_RenderUTF8_Blended(useFont, value.c_str(), color);
    if (!surface) return;
    SDL_Texture* texture = SDL_CreateTextureFromSurface(gRenderer, surface);
    if (texture) {
        SDL_Rect dst{x, y, surface->w, surface->h};
        SDL_RenderCopy(gRenderer, texture, nullptr, &dst);
        SDL_DestroyTexture(texture);
    }
    SDL_FreeSurface(surface);
}

void drawPanel(int x, int y, int w, int h, SDL_Color accent) {
    SDL_Rect panel{x, y, w, h};
    fillRect(panel, {17, 22, 36, 245});
    outlineRect(panel, {43, 57, 82, 255}, 2);
    SDL_Rect stripe{x + 2, y + 2, 4, h - 4};
    fillRect(stripe, accent);
}

void drawProgress(int x, int y, int w, int h, int value,
                  SDL_Color accent, float phase) {
    SDL_Rect track{x, y, w, h};
    fillRect(track, {37, 46, 65, 255});
    const int clamped = std::max(0, std::min(100, value));
    SDL_Rect bar{x, y, (w * clamped) / 100, h};
    fillRect(bar, accent);

    // A subtle moving highlight is decorative only.
    if (bar.w > 8) {
        const int highlightX = x + static_cast<int>(
            (phase * 90.0f) * (bar.w / 100.0f));
        SDL_Rect highlight{std::min(x + bar.w - 5, highlightX), y, 5, h};
        fillRect(highlight, {255, 255, 255, 65});
    }
}

void drawDashboard() {
    const Profile& profile = titan::PROFILES[gProfileIndex];
    const SDL_Color accent = toSDL(profile.accent);
    const float phase = static_cast<float>((SDL_GetTicks() - gStartTicks) % 1800) / 1800.0f;

    setColor({9, 13, 24, 255});
    SDL_RenderClear(gRenderer);

    // Header
    drawText("NX-TITAN", 38, 24, {80, 220, 255, 255});
    drawText("20K HYBRID  /  CONTROL CENTER", 205, 31, {215, 225, 245, 255});
    drawText("HOMEbrew UI  |  DEMO TELEMETRY", 930, 34, {120, 145, 175, 255}, gSmallFont);
    SDL_Rect headerLine{36, 72, 1208, 2};
    fillRect(headerLine, {42, 65, 91, 255});

    // Profile panel
    drawPanel(36, 96, 1208, 128, accent);
    drawText("ACTIVE PROFILE", 62, 116, {145, 165, 195, 255}, gSmallFont);
    drawText(profile.name, 62, 145, accent);
    drawText(profile.description, 62, 188, {190, 202, 222, 255}, gSmallFont);
    drawText("A  NEXT PROFILE", 900, 137, {220, 230, 245, 255}, gSmallFont);
    drawText("B  PREVIOUS", 900, 174, {160, 180, 205, 255}, gSmallFont);

    // Cooling cards
    drawPanel(36, 246, 386, 190, {65, 210, 220, 255});
    drawText("COOLING SYSTEM", 58, 265, {110, 225, 235, 255});
    drawText("Water loop target", 58, 316, {205, 215, 232, 255}, gSmallFont);
    drawProgress(58, 346, 330, 13, profile.waterCoolingPercent,
                 {65, 210, 220, 255}, phase);
    drawText(std::to_string(profile.waterCoolingPercent) + "%  (SIMULATED)",
             58, 371, {160, 220, 230, 255}, gSmallFont);
    drawText("Fan target: " + std::to_string(profile.fanRpm) + " RPM",
             58, 403, {205, 215, 232, 255}, gSmallFont);

    // Power card
    drawPanel(447, 246, 386, 190, {255, 190, 75, 255});
    drawText("POWER MANAGEMENT", 469, 265, {255, 195, 95, 255});
    drawText("Concept charger rating", 469, 316, {205, 215, 232, 255}, gSmallFont);
    drawText("200 W", 469, 342, {255, 205, 115, 255});
    drawText("Profile label: " + std::to_string(profile.powerWatts) + " W",
             469, 393, {205, 215, 232, 255}, gSmallFont);
    drawText("No charging control is sent", 469, 414, {135, 155, 180, 255}, gSmallFont);

    // Performance card
    drawPanel(858, 246, 386, 190, {175, 115, 255, 255});
    drawText("PERFORMANCE", 880, 265, {195, 155, 255, 255});
    drawText("Visual profile indicator", 880, 316, {205, 215, 232, 255}, gSmallFont);
    drawProgress(880, 346, 330, 13, profile.performancePercent,
                 {175, 115, 255, 255}, phase);
    drawText(std::to_string(profile.performancePercent) + "% profile scale",
             880, 371, {205, 195, 230, 255}, gSmallFont);
    drawText("sys-clk: NOT CONNECTED", 880, 403, {255, 175, 125, 255}, gSmallFont);

    // Bottom status and safety note
    drawPanel(36, 458, 1208, 178, {80, 220, 150, 255});
    drawText("SYSTEM STATUS", 58, 478, {110, 225, 170, 255});
    drawText("Shared font: " + std::string(gFont ? "loaded" : "fallback unavailable"),
             58, 520, {200, 215, 230, 255}, gSmallFont);
    drawText("Joy-Con input: active", 58, 548, {200, 215, 230, 255}, gSmallFont);
    drawText("Battery concept: 20,000 mAh", 58, 576, {200, 215, 230, 255}, gSmallFont);

    if (gShowDetails) {
        drawText("DEMO ONLY: fan RPM, water cooling, 200 W charging and OC are display values.",
                 570, 520, {255, 190, 125, 255}, gSmallFont);
        drawText("No hardware, voltage, thermal, charging or clock settings are modified.",
                 570, 548, {255, 190, 125, 255}, gSmallFont);
        drawText("X: toggle details     PLUS: exit",
                 570, 590, {170, 190, 215, 255}, gSmallFont);
    } else {
        drawText("X: show safety details     PLUS: exit",
                 570, 548, {170, 190, 215, 255}, gSmallFont);
    }

    SDL_RenderPresent(gRenderer);
}

bool initFont() {
    if (plInitialize(PlServiceType_User) == 0 &&
        plGetSharedFontByType(&gSharedFont, PlSharedFontType_Standard) == 0 &&
        gSharedFont.address && gSharedFont.size > 0) {
        SDL_RWops* rw = SDL_RWFromConstMem(gSharedFont.address,
                                           static_cast<int>(gSharedFont.size));
        if (rw) {
            // Some system font formats may not be accepted by SDL_ttf.
            // If that happens, the app remains functional without text rendering.
            gFont = TTF_OpenFontRW(rw, 1, 25);
        }
    }
    if (!gFont) gFont = TTF_OpenFont("romfs:/font.ttf", 25);
    if (!gFont) gFont = TTF_OpenFont("sdmc:/switch/NX-Titan/font.ttf", 25);
    if (gFont) gSmallFont = TTF_OpenFont("sdmc:/switch/NX-Titan/font.ttf", 17);
    return gFont != nullptr;
}
} // namespace

int main(int, char**) {
    socketInitializeDefault();
    romfsInit();
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    padInitializeDefault(&gPad);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        socketExit();
        return 1;
    }
    TTF_Init();

    gWindow = SDL_CreateWindow("NX-Titan 20K Hybrid",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        titan::SCREEN_WIDTH, titan::SCREEN_HEIGHT,
        SDL_WINDOW_FULLSCREEN);
    if (!gWindow) {
        TTF_Quit();
        SDL_Quit();
        socketExit();
        return 1;
    }

    gRenderer = SDL_CreateRenderer(gWindow, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!gRenderer) gRenderer = SDL_CreateRenderer(gWindow, -1, SDL_RENDERER_SOFTWARE);

    if (!gRenderer) {
        SDL_DestroyWindow(gWindow);
        TTF_Quit();
        SDL_Quit();
        socketExit();
        return 1;
    }

    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    initFont();
    gStartTicks = SDL_GetTicks();

    while (appletMainLoop() && gRunning) {
        padUpdate(&gPad);
        const u64 down = padGetButtonsDown(&gPad);

        if (down & HidNpadButton_A)
            gProfileIndex = (gProfileIndex + 1) % titan::PROFILE_COUNT;
        if (down & HidNpadButton_B)
            gProfileIndex = (gProfileIndex + titan::PROFILE_COUNT - 1) %
                            titan::PROFILE_COUNT;
        if (down & HidNpadButton_X)
            gShowDetails = !gShowDetails;
        if (down & HidNpadButton_Plus)
            gRunning = false;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) gRunning = false;
        }

        drawDashboard();
        SDL_Delay(16);
    }

    if (gFont) TTF_CloseFont(gFont);
    if (gSmallFont) TTF_CloseFont(gSmallFont);
    TTF_Quit();
    plExit();
    SDL_DestroyRenderer(gRenderer);
    SDL_DestroyWindow(gWindow);
    SDL_Quit();
    romfsExit();
    socketExit();
    return 0;
}
