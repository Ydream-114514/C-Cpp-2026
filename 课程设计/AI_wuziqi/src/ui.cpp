#include "ui.h"

static Font g_uiFont{};

// UTF-8 解码为码点（用于只加载用到的中文字符）
static vector<int> collectCodepoints(const string& s){
    vector<int> out;
    for(size_t i = 0; i < s.size(); ){
        unsigned char c = (unsigned char)s[i];
        int cp, len;
        if(c < 0x80){ cp = c; len = 1; }
        else if((c >> 5) == 0x6){ cp = c & 0x1F; len = 2; }
        else if((c >> 4) == 0xE){ cp = c & 0x0F; len = 3; }
        else { cp = c & 0x07; len = 4; }
        for(int j = 1; j < len; ++j)
            cp = (cp << 6) | ((unsigned char)s[i + j] & 0x3F);
        out.push_back(cp);
        i += len;
    }
    return out;
}

void LoadUiFont(){
    // 所有界面会显示的中文，集中在这里（新增文案时需同步补充）
    static const string kAllText =
        "五子棋选择对战模式玩家简单困难神经网络菜单悔棋认输重新开始游戏思考中获胜平局黑白方先手";
    vector<int> cps;
    for(int c = 32; c <= 126; ++c) cps.push_back(c);   // 可见 ASCII
    for(int c : collectCodepoints(kAllText)) cps.push_back(c);
    sort(cps.begin(), cps.end());
    cps.erase(unique(cps.begin(), cps.end()), cps.end());
    g_uiFont = LoadFontEx("simhei.ttf", 48, cps.data(), (int)cps.size());
}

void UnloadUiFont(){
    UnloadFont(g_uiFont);
    g_uiFont = {};
}

void DrawButton(const Button& btn){
    bool hover = CheckCollisionPointRec(GetMousePosition(), btn.pos);
    DrawRectangleRounded(btn.pos, btn.roundness, 12, btn.background);
    DrawRectangleRoundedLinesEx(btn.pos, btn.roundness, 12, hover ? 2.0f : 1.5f, btn.outline);
    if(hover) DrawRectangleRounded(btn.pos, btn.roundness, 12, Fade(WHITE, 0.12f));
    Vector2 textSize = MeasureTextEx(g_uiFont, btn.name.c_str(), (float)btn.fontSize, 1.0f);
    Vector2 textPos = {
        btn.pos.x + (btn.pos.width - textSize.x) / 2.0f,
        btn.pos.y + (btn.pos.height - textSize.y) / 2.0f
    };
    DrawTextEx(g_uiFont, btn.name.c_str(), textPos, (float)btn.fontSize, 1.0f, btn.textColor);
}

void DrawTextAlign(const Text& t){
    Vector2 textSize = MeasureTextEx(g_uiFont, t.text.c_str(), (float)t.fontSize, 1.0f);
    float x = t.pos.x;
    if(t.alignX == ALIGN_CENTER) x = t.pos.x - textSize.x / 2.0f;
    else if(t.alignX == ALIGN_RIGHT) x = t.pos.x - textSize.x;
    float y = t.pos.y;
    if(t.alignY == ALIGN_CENTER) y = t.pos.y - textSize.y / 2.0f;
    else if(t.alignY == ALIGN_RIGHT) y = t.pos.y - textSize.y;
    DrawTextEx(g_uiFont, t.text.c_str(), {x, y}, (float)t.fontSize, 1.0f, t.color);
}

bool IsButtonClicked(const Button& btn){
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
        && CheckCollisionPointRec(GetMousePosition(), btn.pos);
}

Vector2 BoardToScreen(int row, int col){
    return {(float)(MARGIN_LEFT + col * CELL_SIZE), (float)(MARGIN_UP + row * CELL_SIZE)};
}

pair<int,int> ScreenToBoard(Vector2 mouse){
    int col = (int)roundf((mouse.x - MARGIN_LEFT) / CELL_SIZE);
    int row = (int)roundf((mouse.y - MARGIN_UP) / CELL_SIZE);
    return {row, col};
}

void DrawStone(Vector2 c, float r, bool isBlack){
    // 阴影
    DrawCircleV({c.x + 1.5f, c.y + 2.0f}, r + 0.5f, Fade(BLACK, 0.30f));
    // 外圈
    DrawCircleV(c, r + 1.0f, isBlack ? BLACK : DARKGRAY);
    // 主体渐变
    if(isBlack) DrawCircleGradient(c, r, {70,70,75,255}, {12,12,16,255});
    else DrawCircleGradient(c, r, {255,255,255,255}, {196,196,204,255});
    // 高光
    DrawCircleV({c.x - r*0.35f, c.y - r*0.38f}, r*0.25f, isBlack ? Fade(WHITE, 0.30f) : Fade(WHITE, 0.95f));
}

void DrawBoard(const Board& board, int lastr, int lastc){
    const float pad = 14.0f;
    Rectangle panel = {
        (float)(MARGIN_LEFT - pad),
        (float)(MARGIN_UP - pad),
        (float)((BOARD_SIZE - 1) * CELL_SIZE + pad * 2),
        (float)((BOARD_SIZE - 1) * CELL_SIZE + pad * 2)
    };
    // 阴影
    DrawRectangleRounded({panel.x + 3, panel.y + 4, panel.width, panel.height}, 0.04f, 12, Fade(BLACK, 0.25f));
    // 木质面板：深色外框 + 亮色内板 + 描边
    DrawRectangleRounded(panel, 0.04f, 12, Theme::WOOD_BOTTOM);
    Rectangle inner = {panel.x + 4, panel.y + 4, panel.width - 8, panel.height - 8};
    DrawRectangleRounded(inner, 0.03f, 12, Theme::WOOD_TOP);
    DrawRectangleRoundedLinesEx(panel, 0.04f, 12, 2.0f, Theme::WOOD_LINE);

    // 网格线
    for(int i = 0; i < BOARD_SIZE; ++i){
        DrawLineEx(BoardToScreen(i, 0), BoardToScreen(i, BOARD_SIZE - 1), 2.0f, Theme::GRID);
        DrawLineEx(BoardToScreen(0, i), BoardToScreen(BOARD_SIZE - 1, i), 2.0f, Theme::GRID);
    }
    // 星位（15×15 标准五点：四星 + 天元）
    const int mid = BOARD_SIZE / 2;
    const int edge = 3;
    const pair<int,int> stars[5] = {
        {edge, edge}, {edge, BOARD_SIZE-1-edge}, {mid, mid},
        {BOARD_SIZE-1-edge, edge}, {BOARD_SIZE-1-edge, BOARD_SIZE-1-edge}
    };
    for(const auto& [r, cc] : stars)
        DrawCircleV(BoardToScreen(r, cc), 4, Theme::GRID);
    // 棋子
    for(int r = 0; r < BOARD_SIZE; ++r)
        for(int c = 0; c < BOARD_SIZE; ++c){
            if(board[r][c] == Chess_status::Empty) continue;
            DrawStone(BoardToScreen(r, c), CELL_SIZE * 0.44f, board[r][c] == Chess_status::Black);
        }
    // 最后一步：红色圆环
    if(lastr >= 0 && lastc >= 0)
        DrawRing(BoardToScreen(lastr, lastc), 3.0f, 6.0f, 0.0f, 360.0f, 24, RED);
}
