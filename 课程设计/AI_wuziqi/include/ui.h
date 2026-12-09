#pragma once
#include "common.h"
#include "raylib.h"

namespace Theme{
    inline const Color BG_TOP          = {28, 36, 56, 255};
    inline const Color BG_BOTTOM       = {46, 60, 88, 255};
    inline const Color ACCENT          = {240, 196, 88, 255};
    inline const Color TEXT            = {235, 240, 250, 255};
    inline const Color TEXT_DIM        = {158, 170, 192, 255};
    inline const Color CARD_BG         = {34, 44, 68, 255};
    inline const Color CARD_LINE       = {110, 126, 158, 255};
    inline const Color TURN_HL         = {240, 196, 88, 255};
    inline const Color BTN_PRIMARY     = {88, 132, 214, 255};
    inline const Color BTN_PRIMARY_LINE= {120, 160, 232, 255};
    inline const Color BTN_SEC         = {46, 56, 80, 255};
    inline const Color BTN_LINE        = {120, 136, 168, 255};
    inline const Color BTN_DANGER      = {188, 76, 76, 255};
    inline const Color WOOD_TOP        = {214, 164, 106, 255};
    inline const Color WOOD_BOTTOM     = {188, 138, 84, 255};
    inline const Color WOOD_LINE       = {120, 76, 40, 255};
    inline const Color GRID            = {104, 66, 34, 255};
}

struct Button{
    string name;
    Rectangle pos;
    Color background;
    Color outline;
    Color textColor;
    int fontSize;
    float roundness;
};

enum Align{
    ALIGN_LEFT,
    ALIGN_CENTER,
    ALIGN_RIGHT
};

struct Text{
    string text;
    Vector2 pos;
    Color color;
    Align alignX;
    Align alignY;
    int fontSize;
};

void LoadUiFont();
void UnloadUiFont();

void DrawButton(const Button&);
void DrawTextAlign(const Text&);
bool IsButtonClicked(const Button&);
Vector2 BoardToScreen(int row, int col);
pair<int,int> ScreenToBoard(Vector2 mouse);
void DrawStone(Vector2 center, float radius, bool isBlack);
void DrawBoard(const Board& board, int lastr, int lastc);
