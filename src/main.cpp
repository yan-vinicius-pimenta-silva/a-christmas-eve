#include "game.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

std::string ResolveAssetsPath() {
    if (DirectoryExists("assets")) return "assets";
    std::string appDir = GetApplicationDirectory();
    std::string candidate = appDir + "assets";
    if (DirectoryExists(candidate.c_str())) return candidate;
    candidate = appDir + "../assets";
    if (DirectoryExists(candidate.c_str())) return candidate;
    return "assets";
}

ViewportTransform ComputeViewport(int screenW, int screenH) {
    ViewportTransform vp{};
    float sx = static_cast<float>(screenW) / static_cast<float>(VIRTUAL_WIDTH);
    float sy = static_cast<float>(screenH) / static_cast<float>(VIRTUAL_HEIGHT);
    vp.scale = std::max(0.5f, std::min(sx, sy));
    float drawW = VIRTUAL_WIDTH * vp.scale;
    float drawH = VIRTUAL_HEIGHT * vp.scale;
    vp.offsetX = std::floor((screenW - drawW) * 0.5f);
    vp.offsetY = std::floor((screenH - drawH) * 0.5f);
    vp.destRect = {vp.offsetX, vp.offsetY, drawW, drawH};
    return vp;
}

} // namespace

int main(int argc, char** argv) {
    std::string verifyDir;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--verify-screens") {
            verifyDir = argv[i + 1];
        }
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(VIRTUAL_WIDTH * 2, VIRTUAL_HEIGHT * 2, "Christmas Eve — Enfeitando a Árvore de Natal");
    SetWindowMinSize(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    RenderTexture2D canvas = LoadRenderTexture(VIRTUAL_WIDTH, VIRTUAL_HEIGHT);
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);

    ChristmasGame game;
    if (!game.Init(ResolveAssetsPath())) {
        std::cerr << "Erro: nao foi possivel carregar os assets em '" << ResolveAssetsPath() << "'.\n";
        UnloadRenderTexture(canvas);
        CloseWindow();
        return 1;
    }

    auto renderOneFrame = [&](const ViewportTransform& vp) {
        BeginTextureMode(canvas);
        game.RenderCanvas();
        EndTextureMode();

        BeginDrawing();
        ClearBackground(Color{14, 8, 12, 255});
        Rectangle src{0.0f, 0.0f, float(VIRTUAL_WIDTH), -float(VIRTUAL_HEIGHT)};
        DrawTexturePro(canvas.texture, src, vp.destRect, {0.0f, 0.0f}, 0.0f, WHITE);
        game.RenderScreenOverlay(vp);
        EndDrawing();
    };

    if (!verifyDir.empty()) {
        std::filesystem::create_directories(verifyDir);
        const int outW = VIRTUAL_WIDTH * 2;
        const int outH = VIRTUAL_HEIGHT * 2;
        RenderTexture2D shotTarget = LoadRenderTexture(outW, outH);
        ViewportTransform vp = ComputeViewport(outW, outH);

        auto snap = [&](const std::string& filename) {
            BeginTextureMode(canvas);
            game.RenderCanvas();
            EndTextureMode();

            BeginTextureMode(shotTarget);
            ClearBackground(Color{14, 8, 12, 255});
            Rectangle src{0.0f, 0.0f, float(VIRTUAL_WIDTH), -float(VIRTUAL_HEIGHT)};
            DrawTexturePro(canvas.texture, src, vp.destRect, {0.0f, 0.0f}, 0.0f, WHITE);
            game.RenderScreenOverlay(vp);
            EndTextureMode();

            Image img = LoadImageFromTexture(shotTarget.texture);
            ImageFlipVertical(&img);
            ExportImage(img, (verifyDir + "/" + filename).c_str());
            UnloadImage(img);
        };

        game.SetStateForVerify(GameState::TITLE_MENU);
        snap("01_title.png");

        game.SetStateForVerify(GameState::SETTINGS);
        snap("02_settings.png");

        game.SetStateForVerify(GameState::HOUSE_EXPLORE);
        snap("03_house.png");

        game.PopulateSampleTreeForVerify();
        game.SetStateForVerify(GameState::TREE_DECORATE);
        game.SetCategoryForVerify(DecoCategory::BOLAS);
        snap("04_tree_decorated.png");

        game.SetCategoryForVerify(DecoCategory::LUZES);
        snap("06_tree_lights.png");

        game.SetCategoryForVerify(DecoCategory::PRESENTES);
        snap("07_tree_presents.png");

        game.SetStateForVerify(GameState::PAUSE_MENU);
        snap("05_pause.png");

        game.SetStateForVerify(GameState::MIDNIGHT_PROMPT);
        snap("08_midnight_prompt.png");

        game.SetCutsceneTimeForVerify(3.8f);
        snap("09_cutscene_house_dark.png");

        game.SetCutsceneTimeForVerify(9.8f);
        snap("10_cutscene_santa_window.png");

        game.SetCutsceneTimeForVerify(13.8f);
        snap("11_cutscene_finale.png");

        game.SetSleepTimeForVerify(2.6f);
        snap("12_sleep_ending.png");

        UnloadRenderTexture(shotTarget);
        game.Unload();
        UnloadRenderTexture(canvas);
        CloseWindow();
        return 0;
    }

    while (!WindowShouldClose() && !game.ShouldQuit()) {
        ViewportTransform vp = ComputeViewport(GetScreenWidth(), GetScreenHeight());
        float dt = GetFrameTime();
        game.Update(dt, vp);
        renderOneFrame(vp);
    }

    game.Unload();
    UnloadRenderTexture(canvas);
    CloseWindow();
    return 0;
}
