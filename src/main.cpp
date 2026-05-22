#include <M5Unified.h>

#include "sprites.h"

static const int SCREEN_W = 240;
static const int SCREEN_H = 135;
static const uint16_t BG_COLOR = 0x0024;
static const uint32_t FRAME_INTERVAL_MS = 200;
static const float WALK_SPEED_PX_PER_SEC = 70.0f;
static const int FLOOR_Y = SCREEN_H - 4;
static const int CHAR_Y = FLOOR_Y - SPRITE_H;

M5Canvas canvas(&M5.Display);

static float charX = (SCREEN_W - SPRITE_W) / 2.0f;
static uint8_t dirIdx = DIR_FRONT;
static uint8_t frameIdx = 0;
static uint32_t lastFrameMs = 0;
static uint32_t lastTickMs = 0;

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);

    M5.Display.setRotation(3);
    M5.Display.fillScreen(TFT_BLACK);

    canvas.setColorDepth(16);
    canvas.createSprite(SCREEN_W, SCREEN_H);

    lastFrameMs = millis();
    lastTickMs = lastFrameMs;
}

void loop() {
    M5.update();

    const uint32_t now = millis();
    const float dt = (now - lastTickMs) / 1000.0f;
    lastTickMs = now;

    const bool left = M5.BtnB.isPressed();
    const bool right = M5.BtnA.isPressed();

    uint8_t newDir = DIR_FRONT;
    float dx = 0.0f;
    if (left && !right) {
        newDir = DIR_LEFT;
        dx = WALK_SPEED_PX_PER_SEC * dt;
    } else if (right && !left) {
        newDir = DIR_RIGHT;
        dx = -WALK_SPEED_PX_PER_SEC * dt;
    }

    if (newDir != dirIdx) {
        dirIdx = newDir;
        frameIdx = 0;
        lastFrameMs = now;
    }

    charX += dx;
    if (charX < 0.0f) charX = 0.0f;
    const float maxX = (float)(SCREEN_W - SPRITE_W);
    if (charX > maxX) charX = maxX;

    if (now - lastFrameMs >= FRAME_INTERVAL_MS) {
        lastFrameMs = now;
        frameIdx = (frameIdx + 1) % SPRITE_FRAMES;
    }

    canvas.fillScreen(BG_COLOR);
    canvas.pushImage((int)charX, CHAR_Y, SPRITE_W, SPRITE_H,
                     SPRITE_DIR_FRAMES[dirIdx][frameIdx],
                     (uint16_t)SPRITE_TRANSPARENT);
    canvas.pushSprite(0, 0);
}
