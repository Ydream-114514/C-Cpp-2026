#include "app.h"

namespace {
    const int kModeCount = 5;

    PlayerMode cycle(PlayerMode m, int delta){
        int v = (int)m + delta;
        v %= kModeCount;
        if(v < 0) v += kModeCount;
        return (PlayerMode)v;
    }

    // 对局界面底部按钮
    const float kBtnY = WIN_H - 40.0f;
    const Button menuBtn    = {"菜单",     {WIN_W-480.0f, kBtnY, 100.0f, 34.0f}, Theme::BTN_SEC,    Theme::BTN_LINE, Theme::TEXT, 20, 0.5f};
    const Button undoBtn    = {"悔棋",     {WIN_W-360.0f, kBtnY, 100.0f, 34.0f}, Theme::BTN_SEC,    Theme::BTN_LINE, Theme::TEXT, 20, 0.5f};
    const Button resignBtn  = {"认输",     {WIN_W-240.0f, kBtnY, 100.0f, 34.0f}, Theme::BTN_DANGER, Theme::BTN_LINE, WHITE,       20, 0.5f};
    const Button restartBtn = {"重新开始", {WIN_W-120.0f, kBtnY, 100.0f, 34.0f}, Theme::BTN_SEC,    Theme::BTN_LINE, Theme::TEXT, 17, 0.5f};

    // 菜单界面按钮
    const Button prev0 = {"<", {205.0f, 235.0f, 40.0f, 36.0f}, Theme::BTN_SEC, Theme::BTN_LINE, Theme::TEXT, 22, 0.5f};
    const Button next0 = {">", {395.0f, 235.0f, 40.0f, 36.0f}, Theme::BTN_SEC, Theme::BTN_LINE, Theme::TEXT, 22, 0.5f};
    const Button prev1 = {"<", {205.0f, 375.0f, 40.0f, 36.0f}, Theme::BTN_SEC, Theme::BTN_LINE, Theme::TEXT, 22, 0.5f};
    const Button next1 = {">", {395.0f, 375.0f, 40.0f, 36.0f}, Theme::BTN_SEC, Theme::BTN_LINE, Theme::TEXT, 22, 0.5f};
    const Button startBtn = {"开始游戏", {WIN_W/2.0f-80.0f, 470.0f, 160.0f, 50.0f}, Theme::BTN_PRIMARY, Theme::BTN_PRIMARY_LINE, WHITE, 24, 0.5f};
}

class GameScene;

// 菜单：玩家模式选择卡片
static void drawModeCard(int idx, PlayerMode m, float y){
    Rectangle card = {120.0f, y, 400.0f, 130.0f};
    DrawRectangleRounded(card, 0.15f, 12, Theme::CARD_BG);
    DrawRectangleRoundedLinesEx(card, 0.15f, 12, 1.5f, Theme::CARD_LINE);
    string label = idx == 0 ? "黑棋" : "白棋";
    DrawTextAlign({label, {WIN_W/2.0f, y + 35.0f}, Theme::TEXT_DIM, ALIGN_CENTER, ALIGN_CENTER, 22});
    DrawTextAlign({modeName(m), {WIN_W/2.0f, y + 93.0f}, Theme::TEXT, ALIGN_CENTER, ALIGN_CENTER, 30});
}

// 对局：顶部玩家信息卡片
static void drawPlayerCard(const string& name, int stoneColor, int score, int idx, bool isTurn){
    Rectangle card = idx == 0 ? (Rectangle){30.0f, 12.0f, 260.0f, 46.0f}
                              : (Rectangle){350.0f, 12.0f, 260.0f, 46.0f};
    DrawRectangleRounded(card, 0.4f, 10, Theme::CARD_BG);
    DrawRectangleRoundedLinesEx(card, 0.4f, 10, isTurn ? 2.5f : 1.5f, isTurn ? Theme::TURN_HL : Theme::CARD_LINE);
    float cy = card.y + card.height / 2.0f;
    DrawStone({card.x + 26.0f, cy}, 14.0f, stoneColor == Chess_status::Black);
    DrawTextAlign({name, {card.x + 44.0f, cy}, Theme::TEXT, ALIGN_LEFT, ALIGN_CENTER, 20});
    DrawTextAlign({to_string(score), {card.x + card.width - 16.0f, cy}, Theme::ACCENT, ALIGN_RIGHT, ALIGN_CENTER, 26});
}

class MenuScene : public Scene{
    PlayerMode m0 = PlayerMode::Human;
    PlayerMode m1 = PlayerMode::AIHard;
public:
    Scene* update() override;
    void draw() override{
        DrawRectangleGradientV(0, 0, WIN_W, WIN_H, Theme::BG_TOP, Theme::BG_BOTTOM);
        DrawTextAlign({"五子棋", {WIN_W/2.0f, 70.0f}, Theme::ACCENT, ALIGN_CENTER, ALIGN_CENTER, 56});
        DrawTextAlign({"选择对战模式", {WIN_W/2.0f, 122.0f}, Theme::TEXT_DIM, ALIGN_CENTER, ALIGN_CENTER, 22});

        drawModeCard(0, m0, 160.0f);
        DrawButton(prev0);
        DrawButton(next0);

        drawModeCard(1, m1, 300.0f);
        DrawButton(prev1);
        DrawButton(next1);

        DrawButton(startBtn);
        DrawTextAlign({"黑方先手", {WIN_W/2.0f, 545.0f}, Theme::TEXT_DIM, ALIGN_CENTER, ALIGN_CENTER, 16});
    }
};

class GameScene : public Scene{
    Game game_;
public:
    GameScene(PlayerMode a, PlayerMode b) : game_(a, b) {}

    Scene* update() override;
    void draw() override{
        DrawRectangleGradientV(0, 0, WIN_W, WIN_H, Theme::BG_TOP, Theme::BG_BOTTOM);
        DrawBoard(game_.board(), game_.lastRow(), game_.lastCol());

        drawPlayerCard(game_.name(0), game_.color(0), game_.score(0), 0, game_.turn() == 0);
        drawPlayerCard(game_.name(1), game_.color(1), game_.score(1), 1, game_.turn() == 1);

        // 人类回合的落子预览
        if(!game_.over() && game_.isHuman(game_.turn())){
            auto [r, c] = ScreenToBoard(GetMousePosition());
            if(game_.board().in(r, c) && game_.board()[r][c] == Chess_status::Empty){
                bool black = game_.color(game_.turn()) == Chess_status::Black;
                DrawCircleV(BoardToScreen(r, c), CELL_SIZE * 0.44f, Fade(black ? BLACK : WHITE, 0.45f));
            }
        }

        // 状态文字
        if(!game_.over()){
            if(game_.currentThinking())
                DrawTextAlign({game_.name(game_.turn()) + " 思考中...", {WIN_W/2.0f, 672.0f}, Theme::ACCENT, ALIGN_CENTER, ALIGN_CENTER, 22});
        }else if(game_.winner() == 2){
            DrawTextAlign({"平局", {WIN_W/2.0f, 672.0f}, RED, ALIGN_CENTER, ALIGN_CENTER, 26});
        }else{
            DrawTextAlign({game_.name(game_.winner()) + " 获胜", {WIN_W/2.0f, 672.0f}, Theme::ACCENT, ALIGN_CENTER, ALIGN_CENTER, 26});
        }

        DrawButton(menuBtn);
        DrawButton(undoBtn);
        DrawButton(resignBtn);
        DrawButton(restartBtn);
    }
};

Scene* MenuScene::update(){
    if(IsButtonClicked(prev0)) m0 = cycle(m0, -1);
    if(IsButtonClicked(next0)) m0 = cycle(m0, +1);
    if(IsButtonClicked(prev1)) m1 = cycle(m1, -1);
    if(IsButtonClicked(next1)) m1 = cycle(m1, +1);
    if(IsButtonClicked(startBtn)) return new GameScene(m0, m1);
    return this;
}

Scene* GameScene::update(){
    if(IsButtonClicked(menuBtn)) return new MenuScene();
    if(IsButtonClicked(restartBtn)) game_.restart();
    else if(!game_.over() && game_.isHuman(game_.turn()) && IsButtonClicked(resignBtn)) game_.resign();
    else if(!game_.currentThinking() && IsButtonClicked(undoBtn)) game_.undo();
    game_.update();
    return this;
}

void App::run(){
    InitWindow(WIN_W, WIN_H, "五子棋");
    SetTargetFPS(60);
    LoadUiFont();
    scene_ = make_unique<MenuScene>();
    while(!WindowShouldClose()){
        Scene* nxt = scene_->update();
        if(nxt != scene_.get())
            scene_.reset(nxt);
        BeginDrawing();
        scene_->draw();
        EndDrawing();
    }
    UnloadUiFont();
    CloseWindow();
}
