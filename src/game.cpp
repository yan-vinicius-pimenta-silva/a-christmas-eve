#include "game.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace {

constexpr Vector2 TREETOP_SNAP = {304.0f, 102.0f};
constexpr float TREETOP_SNAP_RADIUS = 28.0f;

// Exact pixel-verified UI rectangles in 480x408 virtual canvas
constexpr Rectangle TITLE_BTN_START   = {173, 228, 134, 31};
constexpr Rectangle TITLE_BTN_CONFIG  = {173, 264, 134, 31};
constexpr Rectangle TITLE_BTN_EXIT    = {173, 300, 134, 31};

constexpr Rectangle PAUSE_BTN_RESUME  = {175, 187, 134, 31};
constexpr Rectangle PAUSE_BTN_CONFIG  = {175, 223, 134, 31};
constexpr Rectangle PAUSE_BTN_EXIT    = {175, 259, 134, 31};

constexpr Rectangle CFG_SFX_ICON      = {162, 198, 20, 24};
constexpr Rectangle CFG_SFX_BAR       = {184, 206, 128, 8};
constexpr Rectangle CFG_SFX_HIT       = {180, 198, 136, 22};
constexpr Rectangle CFG_MUS_ICON      = {162, 232, 20, 22};
constexpr Rectangle CFG_MUS_BAR       = {184, 239, 128, 8};
constexpr Rectangle CFG_MUS_HIT       = {180, 231, 136, 22};
constexpr Rectangle CFG_BTN_BACK      = {195, 267, 92, 22};

constexpr Rectangle MODAL_CLOSE_BTN   = {408, 38, 20, 20};
constexpr Rectangle TREE_AREA_RECT    = {185, 62, 254, 306};

constexpr Rectangle BTN_UNDO          = {105, 286, 71, 18};
constexpr Rectangle BTN_CLEAR         = {105, 308, 71, 18};
constexpr Rectangle BTN_DONE          = {105, 330, 71, 21};

// House living room tree rect for ambient sparkle sync & direct click
constexpr Rectangle HOUSE_TREE_RECT   = {285, 39, 55, 64};

const char* CategoryDisplayName(DecoCategory cat) {
    switch (cat) {
        case DecoCategory::BOLAS:     return "Bolas";
        case DecoCategory::LACOS:     return "Laços";
        case DecoCategory::ESTRELAS:  return "Estrelas";
        case DecoCategory::SINOS:     return "Sinos";
        case DecoCategory::LUZES:     return "Luzes";
        case DecoCategory::PRESENTES: return "Presentes";
    }
    return "";
}

float EaseOutBack(float t) {
    t = Clamp(t, 0.0f, 1.0f);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    float u = t - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

Texture2D LoadPixelTexture(const std::string& path) {
    Texture2D t = LoadTexture(path.c_str());
    if (t.id != 0) {
        SetTextureFilter(t, TEXTURE_FILTER_POINT);
    }
    return t;
}

} // namespace

std::string ChristmasGame::AssetPath(const std::string& rel) const {
    return assetBase_ + "/" + rel;
}

bool ChristmasGame::Init(const std::string& assetBasePath) {
    assetBase_ = assetBasePath;
    saveFilePath_ = assetBasePath + "/../save_tree.txt";

    // Build Latin-1 codepoint table (32..255) for Portuguese accents
    std::vector<int> codepoints;
    for (int cp = 32; cp <= 255; ++cp) codepoints.push_back(cp);

    std::string fontPath = AssetPath("font.ttf");
    if (FileExists(fontPath.c_str())) {
        uiFont_ = LoadFontEx(fontPath.c_str(), 28, codepoints.data(), static_cast<int>(codepoints.size()));
        if (uiFont_.texture.id != 0) {
            SetTextureFilter(uiFont_.texture, TEXTURE_FILTER_BILINEAR);
            hasCustomFont_ = true;
        }
    }
    if (!hasCustomFont_) {
        uiFont_ = GetFontDefault();
    }

    // Audio setup
    InitAudioDevice();
    audioReady_ = IsAudioDeviceReady();
    if (audioReady_) {
        clickSfx_ = LoadSound(AssetPath("click.wav").c_str());
        SetSoundVolume(clickSfx_, sfxVolume_);

        std::string bgm1 = AssetPath("snow_theme/Snow Theme/BGM_Snow_Theme_Loop.ogg");
        std::string bgm2 = AssetPath("snow_theme/Snow Theme/BGM_Snow_Theme_Slowed_Loop.ogg");
        if (FileExists(bgm1.c_str())) {
            bgmNormal_ = LoadMusicStream(bgm1.c_str());
            bgmNormal_.looping = true;
            SetMusicVolume(bgmNormal_, musicVolume_);
            PlayMusicStream(bgmNormal_);
        }
        if (FileExists(bgm2.c_str())) {
            bgmSlowed_ = LoadMusicStream(bgm2.c_str());
            bgmSlowed_.looping = true;
            SetMusicVolume(bgmSlowed_, musicVolume_);
        }
    }

    // Load Menu & UI textures
    texTitleBg_     = LoadPixelTexture(AssetPath("decorações_/Sem título 5-d43a.png"));
    texTitleFg_     = LoadPixelTexture(AssetPath("decorações_/Sem título 5-d43c.png"));
    texPausePanel_  = LoadPixelTexture(AssetPath("decorações_/Sem título 5-d4f3.png"));
    texConfigPanel_ = LoadPixelTexture(AssetPath("decorações_/202-7178.png"));
    texConfigBars_  = LoadPixelTexture(AssetPath("decorações_/202-71ad.png"));
    texConfigIcons_ = LoadPixelTexture(AssetPath("decorações_/202-71c0.png"));

    // Load House & Character textures
    texHouse_ = LoadPixelTexture(AssetPath("casa com moveis.png"));
    texHouseDeco_[0] = LoadPixelTexture(AssetPath("decorações_/32_00.png"));
    texHouseDeco_[1] = LoadPixelTexture(AssetPath("decorações_/32_01.png"));
    texHouseDeco_[2] = LoadPixelTexture(AssetPath("decorações_/32_02.png"));
    texHouseDeco_[3] = LoadPixelTexture(AssetPath("decorações_/32_03.png"));
    texPlayer_ = LoadPixelTexture(AssetPath("personagem.png"));

    // Load Tree Editor textures
    texModalFrame_ = LoadPixelTexture(AssetPath("decorações_/tela.png"));
    texSidebar_    = LoadPixelTexture(AssetPath("decorações_/menu lateal.png"));
    texBolas_      = LoadPixelTexture(AssetPath("decorações_/bolas.png"));
    texLacos_      = LoadPixelTexture(AssetPath("decorações_/laços.png"));
    texEstrelas_   = LoadPixelTexture(AssetPath("decorações_/estrelas.png"));
    texSinos_      = LoadPixelTexture(AssetPath("decorações_/sinos.png"));

    // Load arvore.png via Image so we can build exact tree foliage mask
    Image treeImg = LoadImage(AssetPath("decorações_/arvore.png").c_str());
    if (treeImg.data != nullptr) {
        BuildTreeMaskFromImage(treeImg);
        texTreeRoom_ = LoadTextureFromImage(treeImg);
        SetTextureFilter(texTreeRoom_, TEXTURE_FILTER_POINT);
        UnloadImage(treeImg);
    }

    // Load 6 Light Strings (mapped directly to 2x3 slots)
    struct LightDef { const char* file; int slot; Color tint; };
    const LightDef lightDefs[6] = {
        {"decorações_/32 2-513e.png", 0, Color{255, 220, 120, 255}}, // Multicolor (col0 row0)
        {"decorações_/32 2-513c.png", 1, Color{245, 250, 255, 255}}, // White      (col1 row0)
        {"decorações_/32 2-5139.png", 2, Color{255, 210,  90, 255}}, // Gold       (col0 row1)
        {"decorações_/32 2-5137.png", 3, Color{110, 230, 255, 255}}, // Cyan       (col1 row1)
        {"decorações_/32 2-5135.png", 4, Color{255, 130, 210, 255}}, // Pink       (col0 row2)
        {"decorações_/32 2-5132.png", 5, Color{255, 160,  90, 255}}, // Warm Xmas  (col1 row2)
    };
    for (int i = 0; i < 6; ++i) {
        lights_[i].filename = lightDefs[i].file;
        lights_[i].slotIndex = lightDefs[i].slot;
        lights_[i].accentColor = lightDefs[i].tint;
        Image limg = LoadImage(AssetPath(lightDefs[i].file).c_str());
        if (limg.data != nullptr) {
            ExtractLightBulbs(lights_[i], limg);
            lights_[i].tex = LoadTextureFromImage(limg);
            SetTextureFilter(lights_[i].tex, TEXTURE_FILTER_POINT);
            UnloadImage(limg);
        }
        Rectangle slot = GetSlotRect(lightDefs[i].slot);
        lights_[i].iconRect = slot;
    }

    // Load 8 Presents (mapped directly to 2x4 slots, with bottomY for Y-sorting)
    struct PresentDef {
        const char* file;
        int slot;
        Rectangle scene;
        int bottomY;
    };
    const PresentDef presentDefs[8] = {
        {"decorações_/Presentes/32 2-94ba.png", 0, {184, 287, 64, 66}, 353}, // Orange hearts
        {"decorações_/Presentes/32 2-94cb.png", 1, {368, 275, 64, 66}, 341}, // Green polka
        {"decorações_/Presentes/32 2-94c9.png", 2, {269, 274, 58, 62}, 336}, // Magenta small
        {"decorações_/Presentes/32 2-94b4.png", 3, {282, 305, 58, 62}, 367}, // Gold green bow
        {"decorações_/Presentes/32 2-94c6.png", 4, {197, 249, 68, 94}, 343}, // Tall purple
        {"decorações_/Presentes/32 2-94ce.png", 5, {320, 237, 68, 94}, 331}, // Tall red
        {"decorações_/Presentes/32 2-94c1.png", 6, {329, 295, 60, 66}, 361}, // Blue gold bow
        {"decorações_/Presentes/32 2-94be.png", 7, {238, 302, 60, 66}, 368}, // Pink gold bow
    };
    for (int i = 0; i < 8; ++i) {
        presents_[i].filename = presentDefs[i].file;
        presents_[i].slotIndex = presentDefs[i].slot;
        presents_[i].sceneRect = presentDefs[i].scene;
        presents_[i].bottomY = presentDefs[i].bottomY;
        presents_[i].iconRect = GetSlotRect(presentDefs[i].slot);
        presents_[i].tex = LoadPixelTexture(AssetPath(presentDefs[i].file));
        presentDrawOrder_[i] = i;
        presentEnabled_[i] = false;
        presentPopAnim_[i] = 0.0f;
    }
    // Sort presents back-to-front by bottomY so front gifts overlap back gifts naturally
    std::sort(presentDrawOrder_.begin(), presentDrawOrder_.end(),
              [this](int a, int b) { return presents_[a].bottomY < presents_[b].bottomY; });

    BuildOrnamentRects();
    BuildHouseWorld();
    InitTitleSnow();
    LoadTreeState();

    loaded_ = (texHouse_.id != 0 && texTreeRoom_.id != 0 && texPlayer_.id != 0);
    return loaded_;
}

void ChristmasGame::Unload() {
    SaveTreeState();

    auto safeUnloadTex = [](Texture2D& t) {
        if (t.id != 0) { UnloadTexture(t); t.id = 0; }
    };
    safeUnloadTex(texTitleBg_);
    safeUnloadTex(texTitleFg_);
    safeUnloadTex(texPausePanel_);
    safeUnloadTex(texConfigPanel_);
    safeUnloadTex(texConfigBars_);
    safeUnloadTex(texConfigIcons_);
    safeUnloadTex(texHouse_);
    for (auto& t : texHouseDeco_) safeUnloadTex(t);
    safeUnloadTex(texPlayer_);
    safeUnloadTex(texModalFrame_);
    safeUnloadTex(texTreeRoom_);
    safeUnloadTex(texSidebar_);
    safeUnloadTex(texBolas_);
    safeUnloadTex(texLacos_);
    safeUnloadTex(texEstrelas_);
    safeUnloadTex(texSinos_);
    for (auto& l : lights_) safeUnloadTex(l.tex);
    for (auto& p : presents_) safeUnloadTex(p.tex);

    if (hasCustomFont_ && uiFont_.texture.id != 0) {
        UnloadFont(uiFont_);
        hasCustomFont_ = false;
    }

    if (audioReady_) {
        if (clickSfx_.frameCount > 0) UnloadSound(clickSfx_);
        if (bgmNormal_.frameCount > 0) UnloadMusicStream(bgmNormal_);
        if (bgmSlowed_.frameCount > 0) UnloadMusicStream(bgmSlowed_);
        CloseAudioDevice();
        audioReady_ = false;
    }
}

void ChristmasGame::BuildOrnamentRects() {
    // Pixel-verified sprite bounding rects inside each 480x408 ornament sheet
    bolaRects_ = {
        {111,  97, 18, 20},
        {151,  97, 18, 20},
        {111, 129, 18, 20},
        {151, 129, 18, 20},
        {111, 161, 18, 20},
        {151, 161, 18, 20}
    };
    lacoRects_ = {
        {109,  98, 22, 19},
        {149,  98, 22, 19},
        {109, 131, 22, 19},
        {149, 131, 22, 19},
        {109, 163, 22, 19},
        {149, 163, 22, 19}
    };
    estrelaRects_ = {
        {109,  96, 22, 21},
        {149,  96, 22, 21}
    };
    sinoRects_ = {
        {111,  97, 19, 20},
        {149,  97, 22, 20},
        {112, 131, 16, 20},
        {150, 129, 20, 21},
        {108, 161, 24, 23},
        {150, 161, 20, 22}
    };
}

void ChristmasGame::BuildTreeMaskFromImage(const Image& img) {
    treeMask_.assign(VIRTUAL_WIDTH * VIRTUAL_HEIGHT, 0);
    std::vector<unsigned char> raw(VIRTUAL_WIDTH * VIRTUAL_HEIGHT, 0);

    Color* pixels = LoadImageColors(img);
    if (!pixels) return;

    for (int y = 98; y < 330 && y < img.height; ++y) {
        for (int x = 200; x < 405 && x < img.width; ++x) {
            Color c = pixels[y * img.width + x];
            // Tree foliage is green-dominant (wall is warm pinkish-brown R > G)
            bool isGreen = (c.a > 200) && (int(c.g) > int(c.r) + 3) && (int(c.g) > int(c.b) + 12);
            // Also include dark pine outline pixels surrounded by foliage area (x 215..390, y 102..316)
            bool isDarkPine = (c.a > 200) && (int(c.g) >= int(c.r)) && (int(c.g) > int(c.b) + 5) && (c.g < 95);
            if (isGreen || isDarkPine) {
                raw[y * VIRTUAL_WIDTH + x] = 1;
            }
        }
    }
    UnloadImageColors(pixels);

    // Dilate by 7px so ornaments can sit comfortably right on branch tips
    const int rad = 7;
    for (int y = 85; y < 340; ++y) {
        for (int x = 192; x < 415; ++x) {
            bool hit = false;
            for (int dy = -rad; dy <= rad && !hit; dy += 2) {
                int ny = y + dy;
                if (ny < 0 || ny >= VIRTUAL_HEIGHT) continue;
                for (int dx = -rad; dx <= rad; dx += 2) {
                    int nx = x + dx;
                    if (nx < 0 || nx >= VIRTUAL_WIDTH) continue;
                    if (raw[ny * VIRTUAL_WIDTH + nx]) {
                        hit = true;
                        break;
                    }
                }
            }
            if (hit) treeMask_[y * VIRTUAL_WIDTH + x] = 1;
        }
    }

    // Always include treetop star zone around TREETOP_SNAP
    for (int y = 76; y <= 128; ++y) {
        for (int x = 280; x <= 328; ++x) {
            float d = Vector2Distance({float(x), float(y)}, TREETOP_SNAP);
            if (d <= 24.0f) treeMask_[y * VIRTUAL_WIDTH + x] = 1;
        }
    }
}

void ChristmasGame::ExtractLightBulbs(LightAsset& light, const Image& img) {
    light.bulbs.clear();
    Color* pixels = LoadImageColors(img);
    if (!pixels) return;

    // Sample local bright colored bulb pixels on the tree (x >= 200) and cluster within 8px
    for (int y = 120; y < 315 && y < img.height; y += 2) {
        for (int x = 205; x < 400 && x < img.width; x += 2) {
            Color c = pixels[y * img.width + x];
            if (c.a < 200) continue;
            int sum = int(c.r) + int(c.g) + int(c.b);
            // Ignore dark brown wire (sum < 160)
            if (sum < 220) continue;

            Vector2 p{float(x), float(y)};
            bool merged = false;
            for (auto& b : light.bulbs) {
                if (Vector2Distance(b.pos, p) < 8.5f) {
                    merged = true;
                    break;
                }
            }
            if (!merged) {
                float phase = float(light.bulbs.size()) * 0.73f;
                light.bulbs.push_back({p, c, phase});
            }
        }
    }
    UnloadImageColors(pixels);
}

void ChristmasGame::BuildHouseWorld() {
    // Walkable interior floors mapped cleanly from casa com moveis.png
    walkableZones_ = {
        { 54, 102, 122, 130}, // Kitchen
        {170, 208,  36,  24}, // Kitchen <-> Hallway passage
        {198, 172,  98, 158}, // Main Hallway
        {222, 326,  50,  24}, // Entryway welcome mat alcove
        {198,  92, 238,  94}, // Living Room
        { 54, 294, 122,  80}, // Bathroom
        {318, 246, 118,  84}  // Bedroom
    };

    // Solid furniture obstacles (footbox collides against these)
    solidObstacles_ = {
        // Kitchen
        { 54, 136,  13,  24}, // Pet bowls
        {108, 158,  64,  38}, // Dining table & chairs
        // Living room
        {200,  90,  34,  10}, // Record player + vinyl box
        {198, 108,  22,  30}, // Left wall gift pile
        {234,  90,  50,  12}, // Upper sofa
        {246, 108,  26,  20}, // Coffee table with candles
        {234, 134,  50,  24}, // Lower sofa
        {298,  90,  38,  14}, // Christmas tree base
        {340,  90,  46,  12}, // Bookcase
        {394,  90,  42,  12}, // Floor lamp + aquarium table
        {420,  96,  18,  86}, // Right wall cabinet
        {354, 114,  44,  36}, // Gifts on blue rug
        // Hallway
        {200, 276,  18,  46}, // Hallway potted plants
        {278, 282,  16,  40}, // Coat rack
        // Bathroom
        { 80, 294,  20,  10}, // Sink
        { 54, 310,  24,  26}, // Toilet
        {160, 320,  16,  22}, // Litter box
        { 90, 346,  46,  26}, // Bathtub
        // Bedroom
        {326, 246,  28,  20}, // Dresser
        {396, 246,  40,  40}, // Bed
        {402, 292,  28,  12}  // Pet bed
    };

    // Interactive spots in the cozy house
    interactiveSpots_ = {
        // Christmas tree — primary interaction!
        {
            {284, 92, 66, 36},
            "[E] Enfeitar árvore",
            "",
            InteractiveSpot::Action::OPEN_TREE,
            {0, 0}, Direction::UP
        },
        // Record player — switches between Normal and Slowed Snow Theme BGM!
        {
            {198, 92, 42, 22},
            "[E] Vitrola",
            "Trocando o disco de Natal na vitrola!",
            InteractiveSpot::Action::TOGGLE_MUSIC_SPEED,
            {0, 0}, Direction::UP
        },
        // Dining table (Christmas feast)
        {
            {100, 148, 78, 56},
            "[E] Ceia de Natal",
            "Hmm! Cheirinho delicioso de ceia de Natal!",
            InteractiveSpot::Action::MESSAGE,
            {0, 0}, Direction::DOWN
        },
        // Snow globe on kitchen counter
        {
            {116, 98, 42, 18},
            "[E] Globo de neve",
            "Olha a neve caindo dentro do globo!",
            InteractiveSpot::Action::MESSAGE,
            {0, 0}, Direction::UP
        },
        // Presents on living room blue rug
        {
            {344, 106, 64, 52},
            "[E] Presentes",
            "Mal posso esperar pela meia-noite para abrir!",
            InteractiveSpot::Action::MESSAGE,
            {0, 0}, Direction::DOWN
        },
        // Aquarium
        {
            {396, 96, 38, 22},
            "[E] Aquário",
            "Feliz Natal, peixinho!",
            InteractiveSpot::Action::MESSAGE,
            {0, 0}, Direction::UP
        },
        // Kitchen side -> Enter Bathroom
        {
            {120, 214, 36, 22},
            "[E] Entrar no banheiro",
            "",
            InteractiveSpot::Action::TELEPORT,
            {122, 278}, Direction::DOWN
        },
        // Bathroom side -> Exit to Kitchen
        {
            {120, 292, 36, 22},
            "[E] Voltar à cozinha",
            "",
            InteractiveSpot::Action::TELEPORT,
            {122, 198}, Direction::UP
        },
        // Bathtub ducky
        {
            {84, 336, 58, 38},
            "[E] Patinho",
            "Quack! Até o patinho entrou no clima de Natal!",
            InteractiveSpot::Action::MESSAGE,
            {0, 0}, Direction::DOWN
        },
        // Living room side -> Enter Bedroom
        {
            {358, 168, 40, 22},
            "[E] Entrar no quarto",
            "",
            InteractiveSpot::Action::TELEPORT,
            {362, 234}, Direction::DOWN
        },
        // Bedroom side -> Exit to Living Room
        {
            {358, 246, 40, 22},
            "[E] Voltar à sala",
            "",
            InteractiveSpot::Action::TELEPORT,
            {362, 152}, Direction::UP
        },
        // Bed
        {
            {382, 246, 54, 48},
            "[E] Cama",
            "Só vou dormir quando a árvore estiver linda!",
            InteractiveSpot::Action::MESSAGE,
            {0, 0}, Direction::RIGHT
        }
    };
}

void ChristmasGame::InitTitleSnow() {
    titleSnow_.clear();
    for (int i = 0; i < 42; ++i) {
        Particle p{};
        p.pos = {float(GetRandomValue(16, VIRTUAL_WIDTH - 16)), float(GetRandomValue(10, VIRTUAL_HEIGHT - 24))};
        p.vel = {float(GetRandomValue(-8, 8)) * 0.6f, float(GetRandomValue(10, 26))};
        p.size = float(GetRandomValue(1, 2));
        p.maxLife = float(GetRandomValue(40, 90)) * 0.1f;
        p.life = float(GetRandomValue(0, 90)) * 0.1f;
        p.starShape = (i % 3 == 0);
        p.color = p.starShape ? Color{255, 232, 158, 220} : Color{255, 246, 232, 180};
        titleSnow_.push_back(p);
    }
}

void ChristmasGame::PlayClick(float pitch) {
    if (!audioReady_ || clickSfx_.frameCount == 0) return;
    SetSoundPitch(clickSfx_, pitch);
    SetSoundVolume(clickSfx_, sfxVolume_);
    PlaySound(clickSfx_);
}

void ChristmasGame::StartTransition(GameState next) {
    pendingState_ = next;
    hasPendingTransition_ = true;
    fadeDir_ = 1.0f;
}

void ChristmasGame::ShowBubble(const std::string& text, float duration) {
    bubbleText_ = text;
    bubbleTimer_ = duration;
}

void ChristmasGame::ShowEditorToast(const std::string& text, float duration) {
    editorToast_ = text;
    editorToastTimer_ = duration;
}

void ChristmasGame::SpawnSparkles(Vector2 center, int count, Color baseColor) {
    for (int i = 0; i < count; ++i) {
        float ang = float(GetRandomValue(0, 359)) * DEG2RAD;
        float spd = float(GetRandomValue(14, 52));
        Particle p{};
        p.pos = center;
        p.vel = {std::cos(ang) * spd, std::sin(ang) * spd - 10.0f};
        p.maxLife = float(GetRandomValue(35, 75)) * 0.01f;
        p.life = p.maxLife;
        p.size = float(GetRandomValue(1, 2));
        p.color = baseColor;
        p.starShape = (i % 2 == 0);
        sparkles_.push_back(p);
    }
}

void ChristmasGame::PushUndoSnapshot() {
    TreeSnapshot snap{placedOrnaments_, activeLightIndex_, presentEnabled_};
    undoStack_.push_back(std::move(snap));
    if (undoStack_.size() > 40) {
        undoStack_.erase(undoStack_.begin());
    }
}

void ChristmasGame::PerformUndo() {
    if (undoStack_.empty()) {
        ShowEditorToast("Nada para desfazer", 1.4f);
        return;
    }
    TreeSnapshot snap = std::move(undoStack_.back());
    undoStack_.pop_back();
    placedOrnaments_ = std::move(snap.ornaments);
    activeLightIndex_ = snap.activeLight;
    presentEnabled_ = snap.presents;
    for (int i = 0; i < 8; ++i) {
        presentPopAnim_[i] = presentEnabled_[i] ? 1.0f : 0.0f;
    }
    PlayClick(0.92f);
    ShowEditorToast("Desfeito!", 1.2f);
}

void ChristmasGame::ClearTree() {
    if (placedOrnaments_.empty() && activeLightIndex_ < 0 &&
        std::none_of(presentEnabled_.begin(), presentEnabled_.end(), [](bool b){ return b; })) {
        ShowEditorToast("A árvore já está vazia", 1.4f);
        return;
    }
    PushUndoSnapshot();
    placedOrnaments_.clear();
    activeLightIndex_ = -1;
    presentEnabled_.fill(false);
    presentPopAnim_.fill(0.0f);
    celebrationActive_ = false;
    PlayClick(0.85f);
    ShowEditorToast("Árvore limpa!", 1.5f);
}

void ChristmasGame::SaveTreeState() const {
    std::ofstream out(saveFilePath_);
    if (!out.is_open()) return;
    out << "LIGHT " << activeLightIndex_ << "\n";
    out << "PRESENTS";
    for (int i = 0; i < 8; ++i) out << " " << (presentEnabled_[i] ? 1 : 0);
    out << "\n";
    for (const auto& o : placedOrnaments_) {
        out << "ORN " << static_cast<int>(o.category) << " " << o.variant
            << " " << o.pos.x << " " << o.pos.y << "\n";
    }
}

void ChristmasGame::LoadTreeState() {
    std::ifstream in(saveFilePath_);
    if (!in.is_open()) return;
    placedOrnaments_.clear();
    activeLightIndex_ = -1;
    presentEnabled_.fill(false);
    presentPopAnim_.fill(0.0f);

    std::string tag;
    while (in >> tag) {
        if (tag == "LIGHT") {
            int idx = -1;
            in >> idx;
            if (idx >= -1 && idx < 6) activeLightIndex_ = idx;
        } else if (tag == "PRESENTS") {
            for (int i = 0; i < 8; ++i) {
                int v = 0;
                in >> v;
                presentEnabled_[i] = (v != 0);
                presentPopAnim_[i] = presentEnabled_[i] ? 1.0f : 0.0f;
            }
        } else if (tag == "ORN") {
            int cat = 0, var = 0;
            float x = 0, y = 0;
            in >> cat >> var >> x >> y;
            if (cat >= 0 && cat <= 3) {
                DecoCategory dc = static_cast<DecoCategory>(cat);
                const auto& rects = GetCategoryRects(dc);
                if (var >= 0 && var < static_cast<int>(rects.size())) {
                    placedOrnaments_.push_back({dc, var, {x, y}, 1.0f, float(placedOrnaments_.size()) * 0.9f});
                }
            }
        }
    }
}

Rectangle ChristmasGame::GetSlotRect(int slotIdx) const {
    int row = slotIdx / 2;
    int col = slotIdx % 2;
    static constexpr float colX[2] = {107.0f, 147.0f};
    static constexpr float rowY[4] = {94.0f, 127.0f, 159.0f, 191.0f};
    return {colX[col], rowY[std::clamp(row, 0, 3)], 26.0f, 26.0f};
}

Rectangle ChristmasGame::GetTabRect(int tabIdx) const {
    static constexpr float tabY[6] = {95.0f, 137.0f, 179.0f, 221.0f, 263.0f, 305.0f};
    return {65.0f, tabY[std::clamp(tabIdx, 0, 5)], 24.0f, 24.0f};
}

const Texture2D& ChristmasGame::GetCategoryTexture(DecoCategory cat) const {
    switch (cat) {
        case DecoCategory::BOLAS:    return texBolas_;
        case DecoCategory::LACOS:    return texLacos_;
        case DecoCategory::ESTRELAS: return texEstrelas_;
        case DecoCategory::SINOS:    return texSinos_;
        default:                     return texBolas_;
    }
}

const std::vector<Rectangle>& ChristmasGame::GetCategoryRects(DecoCategory cat) const {
    switch (cat) {
        case DecoCategory::BOLAS:    return bolaRects_;
        case DecoCategory::LACOS:    return lacoRects_;
        case DecoCategory::ESTRELAS: return estrelaRects_;
        case DecoCategory::SINOS:    return sinoRects_;
        default:                     return bolaRects_;
    }
}

bool ChristmasGame::IsOnTree(Vector2 p) const {
    int ix = static_cast<int>(std::round(p.x));
    int iy = static_cast<int>(std::round(p.y));
    if (ix < 0 || ix >= VIRTUAL_WIDTH || iy < 0 || iy >= VIRTUAL_HEIGHT) return false;
    return treeMask_[iy * VIRTUAL_WIDTH + ix] != 0;
}

Rectangle ChristmasGame::GetPlayerFootRect(Vector2 pos) const {
    return {pos.x + 11.0f, pos.y + 23.0f, 10.0f, 7.0f};
}

bool ChristmasGame::IsFootRectWalkable(Rectangle foot) const {
    // All 4 corners of the footbox must lie inside the union of walkable floor zones
    const Vector2 corners[4] = {
        {foot.x, foot.y},
        {foot.x + foot.width, foot.y},
        {foot.x, foot.y + foot.height},
        {foot.x + foot.width, foot.y + foot.height}
    };
    for (const auto& c : corners) {
        bool inAny = false;
        for (const auto& z : walkableZones_) {
            if (CheckCollisionPointRec(c, z)) {
                inAny = true;
                break;
            }
        }
        if (!inAny) return false;
    }
    // Must not intersect any solid furniture obstacle
    for (const auto& obs : solidObstacles_) {
        if (CheckCollisionRecs(foot, obs)) return false;
    }
    return true;
}

bool ChristmasGame::HasCategoryPlaced(DecoCategory cat) const {
    if (cat == DecoCategory::LUZES) return activeLightIndex_ >= 0;
    if (cat == DecoCategory::PRESENTES) {
        return std::any_of(presentEnabled_.begin(), presentEnabled_.end(), [](bool b){ return b; });
    }
    for (const auto& o : placedOrnaments_) {
        if (o.category == cat) return true;
    }
    return false;
}

int ChristmasGame::GetDecorationScore() const {
    int score = 0;
    if (HasCategoryPlaced(DecoCategory::BOLAS)) score += 20;
    if (HasCategoryPlaced(DecoCategory::LACOS)) score += 15;
    if (HasCategoryPlaced(DecoCategory::ESTRELAS)) score += 20;
    if (HasCategoryPlaced(DecoCategory::SINOS)) score += 15;
    if (HasCategoryPlaced(DecoCategory::LUZES)) score += 15;
    if (HasCategoryPlaced(DecoCategory::PRESENTES)) score += 15;
    // Bonus for abundant ornaments up to 100
    int extra = std::min(15, static_cast<int>(placedOrnaments_.size()) * 2);
    return std::min(100, score + (score > 0 ? extra : 0));
}

void ChristmasGame::Update(float dt, const ViewportTransform& vp) {
    dt = std::min(dt, 0.05f);
    globalTime_ += dt;

    // Update music streams
    if (audioReady_) {
        Music& activeBgm = (useSlowedMusic_ && bgmSlowed_.frameCount > 0) ? bgmSlowed_ : bgmNormal_;
        if (activeBgm.frameCount > 0) {
            if (!IsMusicStreamPlaying(activeBgm)) PlayMusicStream(activeBgm);
            SetMusicVolume(activeBgm, musicVolume_);
            UpdateMusicStream(activeBgm);
        }
    }

    // Convert mouse coordinates into virtual 480x408 canvas space
    Vector2 rawMouse = GetMousePosition();
    vMouse_.x = (rawMouse.x - vp.offsetX) / vp.scale;
    vMouse_.y = (rawMouse.y - vp.offsetY) / vp.scale;

    // Fullscreen toggle (F11 or Alt+Enter)
    if (IsKeyPressed(KEY_F11) || (IsKeyPressed(KEY_ENTER) && (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)))) {
        ToggleFullscreen();
    }

    // Smooth fade transition between major states
    if (hasPendingTransition_) {
        fadeAlpha_ += fadeDir_ * dt * 4.5f;
        if (fadeDir_ > 0.0f && fadeAlpha_ >= 1.0f) {
            fadeAlpha_ = 1.0f;
            state_ = pendingState_;
            fadeDir_ = -1.0f;
            menuFocusIndex_ = 0;
        } else if (fadeDir_ < 0.0f && fadeAlpha_ <= 0.0f) {
            fadeAlpha_ = 0.0f;
            fadeDir_ = 0.0f;
            hasPendingTransition_ = false;
        }
        UpdateParticles(dt);
        return;
    }

    // House animation ticks continuously so background looks alive
    houseDecoTimer_ += dt;
    if (houseDecoTimer_ >= 0.34f) {
        houseDecoTimer_ -= 0.34f;
        houseDecoFrame_ = (houseDecoFrame_ + 1) % 4;
    }

    UpdateParticles(dt);

    switch (state_) {
        case GameState::TITLE_MENU:    UpdateTitleMenu(dt); break;
        case GameState::SETTINGS:      UpdateSettings(dt); break;
        case GameState::PAUSE_MENU:    UpdatePauseMenu(dt); break;
        case GameState::HOUSE_EXPLORE: UpdateHouseExplore(dt); break;
        case GameState::TREE_DECORATE: UpdateTreeDecorate(dt); break;
    }
}

void ChristmasGame::UpdateParticles(float dt) {
    for (auto& p : titleSnow_) {
        p.pos.x += (p.vel.x + std::sin(globalTime_ * 1.4f + p.maxLife) * 4.0f) * dt;
        p.pos.y += p.vel.y * dt;
        if (p.pos.y > VIRTUAL_HEIGHT - 16) {
            p.pos.y = 8.0f;
            p.pos.x = float(GetRandomValue(16, VIRTUAL_WIDTH - 16));
        }
        if (p.pos.x < 8) p.pos.x = VIRTUAL_WIDTH - 12;
        if (p.pos.x > VIRTUAL_WIDTH - 8) p.pos.x = 12;
    }

    for (auto& s : sparkles_) {
        s.pos = Vector2Add(s.pos, Vector2Scale(s.vel, dt));
        s.vel.y += 28.0f * dt;
        s.life -= dt;
    }
    sparkles_.erase(
        std::remove_if(sparkles_.begin(), sparkles_.end(), [](const Particle& p) { return p.life <= 0.0f; }),
        sparkles_.end()
    );

    // Ornament bounce-in animations
    for (auto& o : placedOrnaments_) {
        if (o.popTimer < 1.0f) {
            o.popTimer = std::min(1.0f, o.popTimer + dt * 5.2f);
        }
    }
    for (int i = 0; i < 8; ++i) {
        if (presentEnabled_[i] && presentPopAnim_[i] < 1.0f) {
            presentPopAnim_[i] = std::min(1.0f, presentPopAnim_[i] + dt * 4.5f);
        }
    }

    if (bubbleTimer_ > 0.0f) bubbleTimer_ = std::max(0.0f, bubbleTimer_ - dt);
    if (editorToastTimer_ > 0.0f) editorToastTimer_ = std::max(0.0f, editorToastTimer_ - dt);

    if (celebrationActive_) {
        celebrationTimer_ += dt;
        // Soft continuous golden sparkles over the decorated tree during celebration
        if (GetRandomValue(0, 100) < 28) {
            Vector2 sp{float(GetRandomValue(225, 385)), float(GetRandomValue(95, 300))};
            Color cols[3] = {{255, 232, 128, 255}, {255, 165, 165, 255}, {180, 245, 255, 255}};
            Particle p{};
            p.pos = sp;
            p.vel = {float(GetRandomValue(-10, 10)), float(GetRandomValue(-28, -10))};
            p.maxLife = 1.1f;
            p.life = p.maxLife;
            p.size = 2.0f;
            p.starShape = true;
            p.color = cols[GetRandomValue(0, 2)];
            sparkles_.push_back(p);
        }
        if (celebrationTimer_ > 6.0f) {
            celebrationActive_ = false;
        }
    }
}

void ChristmasGame::UpdateTitleMenu(float /*dt*/) {
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        menuFocusIndex_ = (menuFocusIndex_ + 1) % 3;
        PlayClick(1.08f);
    } else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        menuFocusIndex_ = (menuFocusIndex_ + 2) % 3;
        PlayClick(1.08f);
    }

    const Rectangle btns[3] = {TITLE_BTN_START, TITLE_BTN_CONFIG, TITLE_BTN_EXIT};
    for (int i = 0; i < 3; ++i) {
        if (CheckCollisionPointRec(vMouse_, btns[i])) {
            menuFocusIndex_ = i;
        }
    }

    auto trigger = [this](int idx) {
        PlayClick(1.0f);
        if (idx == 0) {
            StartTransition(GameState::HOUSE_EXPLORE);
            if (!hasOpenedTreeOnce_) {
                ShowBubble("Vamos enfeitar a árvore de Natal na sala!", 4.0f);
            }
        } else if (idx == 1) {
            settingsReturnState_ = GameState::TITLE_MENU;
            state_ = GameState::SETTINGS;
        } else if (idx == 2) {
            shouldQuit_ = true;
        }
    };

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < 3; ++i) {
            if (CheckCollisionPointRec(vMouse_, btns[i])) {
                trigger(i);
                return;
            }
        }
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        trigger(menuFocusIndex_);
    }
}

void ChristmasGame::UpdateSettings(float /*dt*/) {
    if (IsKeyPressed(KEY_ESCAPE)) {
        PlayClick(0.95f);
        draggingSfxSlider_ = false;
        draggingMusicSlider_ = false;
        state_ = settingsReturnState_;
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(vMouse_, CFG_BTN_BACK)) {
            PlayClick(0.95f);
            state_ = settingsReturnState_;
            return;
        }
        if (CheckCollisionPointRec(vMouse_, CFG_SFX_ICON)) {
            if (sfxVolume_ > 0.01f) {
                prevSfxVolume_ = sfxVolume_;
                sfxVolume_ = 0.0f;
            } else {
                sfxVolume_ = std::max(0.25f, prevSfxVolume_);
                PlayClick(1.0f);
            }
        } else if (CheckCollisionPointRec(vMouse_, CFG_MUS_ICON)) {
            if (musicVolume_ > 0.01f) {
                prevMusicVolume_ = musicVolume_;
                musicVolume_ = 0.0f;
            } else {
                musicVolume_ = std::max(0.25f, prevMusicVolume_);
            }
            PlayClick(1.0f);
        } else if (CheckCollisionPointRec(vMouse_, CFG_SFX_HIT)) {
            draggingSfxSlider_ = true;
        } else if (CheckCollisionPointRec(vMouse_, CFG_MUS_HIT)) {
            draggingMusicSlider_ = true;
        }
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (draggingSfxSlider_) {
            draggingSfxSlider_ = false;
            PlayClick(1.0f);
        }
        draggingMusicSlider_ = false;
    }

    if (draggingSfxSlider_) {
        sfxVolume_ = Clamp((vMouse_.x - CFG_SFX_BAR.x) / CFG_SFX_BAR.width, 0.0f, 1.0f);
    }
    if (draggingMusicSlider_) {
        musicVolume_ = Clamp((vMouse_.x - CFG_MUS_BAR.x) / CFG_MUS_BAR.width, 0.0f, 1.0f);
    }
}

void ChristmasGame::UpdatePauseMenu(float /*dt*/) {
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) {
        PlayClick(0.95f);
        state_ = GameState::HOUSE_EXPLORE;
        return;
    }

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        menuFocusIndex_ = (menuFocusIndex_ + 1) % 3;
        PlayClick(1.08f);
    } else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        menuFocusIndex_ = (menuFocusIndex_ + 2) % 3;
        PlayClick(1.08f);
    }

    const Rectangle btns[3] = {PAUSE_BTN_RESUME, PAUSE_BTN_CONFIG, PAUSE_BTN_EXIT};
    for (int i = 0; i < 3; ++i) {
        if (CheckCollisionPointRec(vMouse_, btns[i])) menuFocusIndex_ = i;
    }

    auto trigger = [this](int idx) {
        PlayClick(1.0f);
        if (idx == 0) {
            state_ = GameState::HOUSE_EXPLORE;
        } else if (idx == 1) {
            settingsReturnState_ = GameState::PAUSE_MENU;
            state_ = GameState::SETTINGS;
        } else if (idx == 2) {
            SaveTreeState();
            StartTransition(GameState::TITLE_MENU);
        }
    };

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < 3; ++i) {
            if (CheckCollisionPointRec(vMouse_, btns[i])) {
                trigger(i);
                return;
            }
        }
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        trigger(menuFocusIndex_);
    }
}

void ChristmasGame::UpdateHouseExplore(float dt) {
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) {
        PlayClick(0.95f);
        menuFocusIndex_ = 0;
        state_ = GameState::PAUSE_MENU;
        return;
    }

    // 4-way / diagonal movement with normalized speed
    Vector2 move{0.0f, 0.0f};
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  move.x -= 1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move.x += 1.0f;
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    move.y -= 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  move.y += 1.0f;

    playerMoving_ = (move.x != 0.0f || move.y != 0.0f);
    if (playerMoving_) {
        if (std::fabs(move.x) > std::fabs(move.y)) {
            playerDir_ = (move.x < 0.0f) ? Direction::LEFT : Direction::RIGHT;
        } else {
            playerDir_ = (move.y < 0.0f) ? Direction::UP : Direction::DOWN;
        }

        const float speed = 78.0f;
        Vector2 delta = Vector2Scale(Vector2Normalize(move), speed * dt);

        // Separate X and Y collision resolution for smooth sliding along walls/furniture
        Vector2 tryX = {playerPos_.x + delta.x, playerPos_.y};
        if (IsFootRectWalkable(GetPlayerFootRect(tryX))) {
            playerPos_.x = tryX.x;
        }
        Vector2 tryY = {playerPos_.x, playerPos_.y + delta.y};
        if (IsFootRectWalkable(GetPlayerFootRect(tryY))) {
            playerPos_.y = tryY.y;
        }

        playerAnimTimer_ += dt;
        if (playerAnimTimer_ >= 0.14f) {
            playerAnimTimer_ -= 0.14f;
            playerAnimStep_ = (playerAnimStep_ + 1) % 4;
        }
    } else {
        playerAnimStep_ = 0;
        playerAnimTimer_ = 0.0f;
    }

    // Find closest active interactive spot touching the player's foot/body center
    Rectangle foot = GetPlayerFootRect(playerPos_);
    Vector2 footCenter = {foot.x + foot.width * 0.5f, foot.y + foot.height * 0.5f};
    activeSpotIndex_ = -1;
    float bestDist = 9999.0f;
    for (int i = 0; i < static_cast<int>(interactiveSpots_.size()); ++i) {
        if (CheckCollisionPointRec(footCenter, interactiveSpots_[i].trigger)) {
            Vector2 sc = {
                interactiveSpots_[i].trigger.x + interactiveSpots_[i].trigger.width * 0.5f,
                interactiveSpots_[i].trigger.y + interactiveSpots_[i].trigger.height * 0.5f
            };
            float d = Vector2Distance(footCenter, sc);
            if (d < bestDist) {
                bestDist = d;
                activeSpotIndex_ = i;
            }
        }
    }

    // Trigger interaction via E / Space / Enter
    bool interactPressed = IsKeyPressed(KEY_E) || IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER);
    if (interactPressed && activeSpotIndex_ >= 0) {
        const auto& spot = interactiveSpots_[activeSpotIndex_];
        PlayClick(1.05f);
        switch (spot.action) {
            case InteractiveSpot::Action::OPEN_TREE:
                hasOpenedTreeOnce_ = true;
                bubbleTimer_ = 0.0f;
                state_ = GameState::TREE_DECORATE;
                return;
            case InteractiveSpot::Action::TOGGLE_MUSIC_SPEED:
                if (audioReady_ && bgmNormal_.frameCount > 0 && bgmSlowed_.frameCount > 0) {
                    if (useSlowedMusic_) {
                        StopMusicStream(bgmSlowed_);
                        useSlowedMusic_ = false;
                        PlayMusicStream(bgmNormal_);
                        ShowBubble("Vitrola: Melodia alegre de Natal!", 2.8f);
                    } else {
                        StopMusicStream(bgmNormal_);
                        useSlowedMusic_ = true;
                        PlayMusicStream(bgmSlowed_);
                        ShowBubble("Vitrola: Melodia suave de inverno!", 2.8f);
                    }
                } else {
                    ShowBubble(spot.message, 2.5f);
                }
                break;
            case InteractiveSpot::Action::TELEPORT:
                playerPos_ = spot.teleportDest;
                playerDir_ = spot.teleportFacing;
                break;
            case InteractiveSpot::Action::MESSAGE:
                ShowBubble(spot.message, 2.8f);
                break;
        }
    }

    // Direct mouse click on the living room Christmas tree
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(vMouse_, HOUSE_TREE_RECT)) {
        if (activeSpotIndex_ == 0) {
            PlayClick(1.05f);
            hasOpenedTreeOnce_ = true;
            bubbleTimer_ = 0.0f;
            state_ = GameState::TREE_DECORATE;
        } else {
            PlayClick(0.9f);
            ShowBubble("Preciso chegar mais perto da árvore!", 2.4f);
        }
    }
}

void ChristmasGame::UpdateTreeDecorate(float /*dt*/) {
    // Close modal with ESC or E (when not dragging)
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_E)) {
        PlayClick(0.95f);
        isDraggingNew_ = false;
        draggingPlacedIndex_ = -1;
        SaveTreeState();
        state_ = GameState::HOUSE_EXPLORE;
        return;
    }

    // Undo shortcut (Ctrl+Z or Z)
    if (IsKeyPressed(KEY_Z) && (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL))) {
        PerformUndo();
        return;
    }

    // Number keys 1..6 switch categories quickly
    for (int k = 0; k < 6; ++k) {
        if (IsKeyPressed(KEY_ONE + k)) {
            activeCategory_ = static_cast<DecoCategory>(k);
            selectedSlot_ = (k <= 3) ? 0 : -1;
            isDraggingNew_ = false;
            PlayClick(1.05f);
        }
    }

    // Right-click: remove hovered placed ornament (or clear brush selection)
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        if (isDraggingNew_ || draggingPlacedIndex_ >= 0) {
            if (draggingPlacedIndex_ >= 0) {
                placedOrnaments_[draggingPlacedIndex_].pos = dragOriginalPos_;
                draggingPlacedIndex_ = -1;
            }
            isDraggingNew_ = false;
            PlayClick(0.88f);
            return;
        }

        // Check placed ornaments top-most first
        for (int i = static_cast<int>(placedOrnaments_.size()) - 1; i >= 0; --i) {
            const auto& o = placedOrnaments_[i];
            const auto& rects = GetCategoryRects(o.category);
            Rectangle r = rects[o.variant];
            Rectangle hit = {o.pos.x - r.width * 0.5f - 2.0f, o.pos.y - r.height * 0.5f - 2.0f,
                             r.width + 4.0f, r.height + 4.0f};
            if (CheckCollisionPointRec(vMouse_, hit)) {
                PushUndoSnapshot();
                SpawnSparkles(o.pos, 8, Color{255, 220, 180, 255});
                placedOrnaments_.erase(placedOrnaments_.begin() + i);
                PlayClick(0.82f);
                return;
            }
        }

        // Check placed presents (front-to-back) when right-clicking under tree
        for (int k = 7; k >= 0; --k) {
            int idx = presentDrawOrder_[k];
            if (presentEnabled_[idx] && CheckCollisionPointRec(vMouse_, presents_[idx].sceneRect)) {
                PushUndoSnapshot();
                presentEnabled_[idx] = false;
                presentPopAnim_[idx] = 0.0f;
                PlayClick(0.85f);
                return;
            }
        }

        // Otherwise clear brush selection so user can freely drag existing ornaments
        if (selectedSlot_ >= 0) {
            selectedSlot_ = -1;
            PlayClick(0.9f);
        }
        return;
    }

    // Handle active drag of an existing placed ornament
    if (draggingPlacedIndex_ >= 0) {
        Vector2 target = Vector2Subtract(vMouse_, dragGrabOffset_);
        if (placedOrnaments_[draggingPlacedIndex_].category == DecoCategory::ESTRELAS &&
            Vector2Distance(target, TREETOP_SNAP) < TREETOP_SNAP_RADIUS) {
            target = TREETOP_SNAP;
        }
        placedOrnaments_[draggingPlacedIndex_].pos = target;

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            if (!IsOnTree(target)) {
                // Dropped outside tree -> remove ornament cleanly
                SpawnSparkles(dragOriginalPos_, 8, Color{255, 200, 180, 255});
                placedOrnaments_.erase(placedOrnaments_.begin() + draggingPlacedIndex_);
                PlayClick(0.84f);
            } else {
                placedOrnaments_[draggingPlacedIndex_].popTimer = 0.35f;
                SpawnSparkles(target, 7, Color{255, 240, 150, 255});
                PlayClick(1.12f);
            }
            draggingPlacedIndex_ = -1;
        }
        return;
    }

    // Handle active drag of a brand-new ornament pulled from the sidebar
    if (isDraggingNew_) {
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            isDraggingNew_ = false;
            Vector2 placePos = vMouse_;
            if (activeCategory_ == DecoCategory::ESTRELAS &&
                Vector2Distance(placePos, TREETOP_SNAP) < TREETOP_SNAP_RADIUS) {
                placePos = TREETOP_SNAP;
            }
            if (CheckCollisionPointRec(vMouse_, TREE_AREA_RECT)) {
                if (IsOnTree(placePos)) {
                    PushUndoSnapshot();
                    // If placing a star at the treetop, replace any previous treetop star cleanly
                    if (activeCategory_ == DecoCategory::ESTRELAS &&
                        Vector2Distance(placePos, TREETOP_SNAP) < 12.0f) {
                        placedOrnaments_.erase(
                            std::remove_if(placedOrnaments_.begin(), placedOrnaments_.end(),
                                [](const PlacedOrnament& o) {
                                    return o.category == DecoCategory::ESTRELAS &&
                                           Vector2Distance(o.pos, TREETOP_SNAP) < 14.0f;
                                }),
                            placedOrnaments_.end()
                        );
                    }
                    placedOrnaments_.push_back({
                        activeCategory_, selectedSlot_, placePos, 0.0f, globalTime_
                    });
                    SpawnSparkles(placePos, 12, Color{255, 236, 140, 255});
                    PlayClick(1.15f);
                } else {
                    ShowEditorToast("Coloque o enfeite na árvore!", 1.6f);
                    PlayClick(0.8f);
                }
            }
        }
        return;
    }

    // Left mouse press handling
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        // 1. Close button [X]
        if (CheckCollisionPointRec(vMouse_, MODAL_CLOSE_BTN)) {
            PlayClick(0.95f);
            SaveTreeState();
            state_ = GameState::HOUSE_EXPLORE;
            return;
        }

        // 2. Category tabs on left sidebar
        for (int t = 0; t < 6; ++t) {
            if (CheckCollisionPointRec(vMouse_, GetTabRect(t))) {
                activeCategory_ = static_cast<DecoCategory>(t);
                selectedSlot_ = (t <= 3) ? 0 : -1;
                PlayClick(1.06f);
                return;
            }
        }

        // 3. Action buttons in lower sidebar
        if (CheckCollisionPointRec(vMouse_, BTN_UNDO)) {
            PerformUndo();
            return;
        }
        if (CheckCollisionPointRec(vMouse_, BTN_CLEAR)) {
            ClearTree();
            return;
        }
        if (CheckCollisionPointRec(vMouse_, BTN_DONE)) {
            SaveTreeState();
            if (GetDecorationScore() >= 35) {
                celebrationActive_ = true;
                celebrationTimer_ = 0.0f;
                SpawnSparkles({304, 180}, 32, Color{255, 235, 130, 255});
                PlayClick(1.25f);
                ShowEditorToast("Feliz Natal! Árvore linda!", 3.2f);
            } else {
                PlayClick(1.0f);
                ShowEditorToast("Adicione mais enfeites na árvore!", 2.2f);
            }
            return;
        }

        // 4. Item slots inside sidebar
        if (activeCategory_ == DecoCategory::LUZES) {
            for (int i = 0; i < 6; ++i) {
                if (CheckCollisionPointRec(vMouse_, lights_[i].iconRect)) {
                    PushUndoSnapshot();
                    if (activeLightIndex_ == i) {
                        activeLightIndex_ = -1;
                        PlayClick(0.9f);
                        ShowEditorToast("Luzes desligadas", 1.3f);
                    } else {
                        activeLightIndex_ = i;
                        PlayClick(1.16f);
                        SpawnSparkles({304, 210}, 16, lights_[i].accentColor);
                    }
                    return;
                }
            }
        } else if (activeCategory_ == DecoCategory::PRESENTES) {
            for (int i = 0; i < 8; ++i) {
                if (CheckCollisionPointRec(vMouse_, presents_[i].iconRect)) {
                    PushUndoSnapshot();
                    presentEnabled_[i] = !presentEnabled_[i];
                    if (presentEnabled_[i]) {
                        presentPopAnim_[i] = 0.0f;
                        Vector2 c = {
                            presents_[i].sceneRect.x + presents_[i].sceneRect.width * 0.5f,
                            presents_[i].sceneRect.y + presents_[i].sceneRect.height * 0.5f
                        };
                        SpawnSparkles(c, 12, Color{255, 225, 130, 255});
                        PlayClick(1.14f);
                    } else {
                        presentPopAnim_[i] = 0.0f;
                        PlayClick(0.88f);
                    }
                    return;
                }
            }
        } else {
            const auto& rects = GetCategoryRects(activeCategory_);
            for (int i = 0; i < static_cast<int>(rects.size()); ++i) {
                if (CheckCollisionPointRec(vMouse_, GetSlotRect(i))) {
                    selectedSlot_ = i;
                    isDraggingNew_ = true;
                    PlayClick(1.08f);
                    return;
                }
            }
        }

        // 5. Click on the tree area: either pick up an existing ornament (if no brush or holding Shift) or stamp current brush!
        if (CheckCollisionPointRec(vMouse_, TREE_AREA_RECT)) {
            // If no brush selected (e.g. on Luzes/Presentes tab or after right-click clear), allow dragging existing ornaments
            bool allowPickup = (selectedSlot_ < 0 || activeCategory_ == DecoCategory::LUZES ||
                                activeCategory_ == DecoCategory::PRESENTES ||
                                IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT));
            if (allowPickup) {
                for (int i = static_cast<int>(placedOrnaments_.size()) - 1; i >= 0; --i) {
                    const auto& o = placedOrnaments_[i];
                    const auto& rects = GetCategoryRects(o.category);
                    Rectangle r = rects[o.variant];
                    Rectangle hit = {o.pos.x - r.width * 0.5f - 2.0f, o.pos.y - r.height * 0.5f - 2.0f,
                                     r.width + 4.0f, r.height + 4.0f};
                    if (CheckCollisionPointRec(vMouse_, hit)) {
                        PushUndoSnapshot();
                        draggingPlacedIndex_ = i;
                        dragOriginalPos_ = o.pos;
                        dragGrabOffset_ = Vector2Subtract(vMouse_, o.pos);
                        PlayClick(1.02f);
                        return;
                    }
                }
            }

            // Stamp currently selected ornament brush directly onto the tree
            if (selectedSlot_ >= 0 && activeCategory_ != DecoCategory::LUZES &&
                activeCategory_ != DecoCategory::PRESENTES) {
                Vector2 placePos = vMouse_;
                if (activeCategory_ == DecoCategory::ESTRELAS &&
                    Vector2Distance(placePos, TREETOP_SNAP) < TREETOP_SNAP_RADIUS) {
                    placePos = TREETOP_SNAP;
                }
                if (IsOnTree(placePos)) {
                    PushUndoSnapshot();
                    if (activeCategory_ == DecoCategory::ESTRELAS &&
                        Vector2Distance(placePos, TREETOP_SNAP) < 12.0f) {
                        placedOrnaments_.erase(
                            std::remove_if(placedOrnaments_.begin(), placedOrnaments_.end(),
                                [](const PlacedOrnament& o) {
                                    return o.category == DecoCategory::ESTRELAS &&
                                           Vector2Distance(o.pos, TREETOP_SNAP) < 14.0f;
                                }),
                            placedOrnaments_.end()
                        );
                    }
                    placedOrnaments_.push_back({
                        activeCategory_, selectedSlot_, placePos, 0.0f, globalTime_
                    });
                    SpawnSparkles(placePos, 11, Color{255, 236, 140, 255});
                    PlayClick(1.15f);
                } else {
                    ShowEditorToast("Clique sobre os galhos da árvore!", 1.5f);
                    PlayClick(0.82f);
                }
            }
        }
    }
}

void ChristmasGame::RenderCanvas() {
    ClearBackground(Color{10, 6, 10, 255});

    switch (state_) {
        case GameState::TITLE_MENU:
            DrawTitleMenuCanvas();
            break;
        case GameState::SETTINGS:
            if (settingsReturnState_ == GameState::TITLE_MENU) {
                DrawTitleMenuCanvas();
            } else {
                DrawHouseExploreCanvas();
            }
            DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Color{0, 0, 0, 120});
            DrawSettingsCanvas();
            break;
        case GameState::PAUSE_MENU:
            DrawHouseExploreCanvas();
            DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Color{0, 0, 0, 130});
            DrawPauseMenuCanvas();
            break;
        case GameState::HOUSE_EXPLORE:
            DrawHouseExploreCanvas();
            break;
        case GameState::TREE_DECORATE:
            DrawHouseExploreCanvas();
            DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Color{0, 0, 0, 115});
            DrawTreeDecorateCanvas();
            break;
    }

    // Draw celebratory/placement sparkles on top of canvas
    for (const auto& s : sparkles_) {
        float alpha = Clamp(s.life / std::max(0.01f, s.maxLife), 0.0f, 1.0f);
        Color c = Fade(s.color, alpha);
        int x = static_cast<int>(std::round(s.pos.x));
        int y = static_cast<int>(std::round(s.pos.y));
        if (s.starShape) {
            DrawRectangle(x - 1, y, 3, 1, c);
            DrawRectangle(x, y - 1, 1, 3, c);
        } else {
            DrawRectangle(x, y, static_cast<int>(s.size), static_cast<int>(s.size), c);
        }
    }

    // Fade transition veil
    if (fadeAlpha_ > 0.005f) {
        DrawRectangle(0, 0, VIRTUAL_WIDTH, VIRTUAL_HEIGHT, Fade(BLACK, Clamp(fadeAlpha_, 0.0f, 1.0f)));
    }
}

void ChristmasGame::DrawTitleMenuCanvas() {
    DrawTexture(texTitleBg_, 0, 0, WHITE);

    // Gentle snow & twinkling stars behind panel
    for (const auto& p : titleSnow_) {
        float twinkle = 0.65f + 0.35f * std::sin(globalTime_ * 3.0f + p.maxLife * 2.0f);
        Color c = Fade(p.color, twinkle);
        int x = static_cast<int>(p.pos.x);
        int y = static_cast<int>(p.pos.y);
        if (p.starShape) {
            DrawRectangle(x - 1, y, 3, 1, c);
            DrawRectangle(x, y - 1, 1, 3, c);
        } else {
            DrawRectangle(x, y, static_cast<int>(p.size), static_cast<int>(p.size), c);
        }
    }

    if (state_ == GameState::TITLE_MENU) {
        DrawTexture(texTitleFg_, 0, 0, WHITE);

        // Warm golden highlight around focused / hovered button
        const Rectangle btns[3] = {TITLE_BTN_START, TITLE_BTN_CONFIG, TITLE_BTN_EXIT};
        for (int i = 0; i < 3; ++i) {
            bool hovered = CheckCollisionPointRec(vMouse_, btns[i]) || (menuFocusIndex_ == i);
            if (hovered) {
                float pulse = 0.6f + 0.35f * std::sin(globalTime_ * 6.0f);
                DrawRectangleRoundedLinesEx(
                    {btns[i].x, btns[i].y, btns[i].width, btns[i].height},
                    0.42f, 6, 1.5f, Fade(Color{255, 232, 140, 255}, pulse)
                );
                DrawRectangleRounded(btns[i], 0.42f, 6, Color{255, 240, 180, 24});
            }
        }
    }
}

void ChristmasGame::DrawSettingsCanvas() {
    DrawTexture(texConfigPanel_, 0, 0, WHITE);

    // Paint over the baked full slider bars with the exact panel burgundy interior color
    const Color panelBg = {83, 29, 25, 255};
    const Color trackEmpty = {48, 16, 15, 255};
    DrawRectangleRec({CFG_SFX_BAR.x - 1, CFG_SFX_BAR.y - 1, CFG_SFX_BAR.width + 2, CFG_SFX_BAR.height + 2}, panelBg);
    DrawRectangleRec({CFG_MUS_BAR.x - 1, CFG_MUS_BAR.y - 1, CFG_MUS_BAR.width + 2, CFG_MUS_BAR.height + 2}, panelBg);

    // Draw recessed empty tracks
    DrawRectangleRec(CFG_SFX_BAR, trackEmpty);
    DrawRectangleRec(CFG_MUS_BAR, trackEmpty);

    // Draw filled slider bars cropped directly from 202-71ad.png
    float sfxW = std::round(CFG_SFX_BAR.width * sfxVolume_);
    if (sfxW > 0.0f) {
        Rectangle src{CFG_SFX_BAR.x, CFG_SFX_BAR.y, sfxW, CFG_SFX_BAR.height};
        DrawTextureRec(texConfigBars_, src, {CFG_SFX_BAR.x, CFG_SFX_BAR.y}, WHITE);
    }
    float musW = std::round(CFG_MUS_BAR.width * musicVolume_);
    if (musW > 0.0f) {
        Rectangle src{CFG_MUS_BAR.x, CFG_MUS_BAR.y, musW, CFG_MUS_BAR.height};
        DrawTextureRec(texConfigBars_, src, {CFG_MUS_BAR.x, CFG_MUS_BAR.y}, WHITE);
    }

    // Cute pixel slider handles
    auto drawKnob = [](Rectangle bar, float val, bool active) {
        float kx = bar.x + val * bar.width;
        Rectangle k{kx - 3.0f, bar.y - 2.0f, 6.0f, bar.height + 4.0f};
        DrawRectangleRec(k, active ? Color{255, 240, 175, 255} : Color{240, 198, 148, 255});
        DrawRectangleLinesEx(k, 1.0f, Color{58, 18, 14, 255});
    };
    drawKnob(CFG_SFX_BAR, sfxVolume_, draggingSfxSlider_ || CheckCollisionPointRec(vMouse_, CFG_SFX_HIT));
    drawKnob(CFG_MUS_BAR, musicVolume_, draggingMusicSlider_ || CheckCollisionPointRec(vMouse_, CFG_MUS_HIT));

    // Subtle slash over muted icons
    if (sfxVolume_ <= 0.01f) {
        DrawLine(165, 218, 179, 202, Color{235, 90, 80, 255});
    }
    if (musicVolume_ <= 0.01f) {
        DrawLine(164, 250, 177, 235, Color{235, 90, 80, 255});
    }

    if (CheckCollisionPointRec(vMouse_, CFG_BTN_BACK)) {
        DrawRectangleRoundedLinesEx(CFG_BTN_BACK, 0.45f, 6, 1.5f, Color{255, 232, 140, 230});
        DrawRectangleRounded(CFG_BTN_BACK, 0.45f, 6, Color{255, 240, 180, 26});
    }
}

void ChristmasGame::DrawPauseMenuCanvas() {
    DrawTexture(texPausePanel_, 0, 0, WHITE);
    const Rectangle btns[3] = {PAUSE_BTN_RESUME, PAUSE_BTN_CONFIG, PAUSE_BTN_EXIT};
    for (int i = 0; i < 3; ++i) {
        if (CheckCollisionPointRec(vMouse_, btns[i]) || menuFocusIndex_ == i) {
            float pulse = 0.6f + 0.35f * std::sin(globalTime_ * 6.0f);
            DrawRectangleRoundedLinesEx(btns[i], 0.42f, 6, 1.5f, Fade(Color{255, 232, 140, 255}, pulse));
            DrawRectangleRounded(btns[i], 0.42f, 6, Color{255, 240, 180, 24});
        }
    }
}

void ChristmasGame::DrawHouseExploreCanvas() {
    DrawTexture(texHouse_, 0, 0, WHITE);
    DrawTexture(texHouseDeco_[houseDecoFrame_], 0, 0, WHITE);

    // Subtle magical glow over the living room Christmas tree reflecting player's decorations!
    int score = GetDecorationScore();
    if (score > 0 || activeLightIndex_ >= 0) {
        Color aura = (activeLightIndex_ >= 0) ? lights_[activeLightIndex_].accentColor : Color{255, 230, 120, 255};
        float pulse = 0.14f + 0.08f * std::sin(globalTime_ * 3.5f);
        DrawCircleGradient(316, 72, 26.0f, Fade(aura, pulse), Fade(aura, 0.0f));
    }

    // Subtle ground shadow under the little girl
    DrawEllipse(static_cast<int>(playerPos_.x + 16), static_cast<int>(playerPos_.y + 29), 7.0f, 3.0f, Color{0, 0, 0, 85});

    // Draw the little girl sprite (4x4 sheet of 32x32 frames; row 2 idle frame is col 1!)
    static constexpr int rightCycle[4] = {1, 2, 3, 0};
    int row = static_cast<int>(playerDir_);
    int col = (playerDir_ == Direction::RIGHT) ? rightCycle[playerAnimStep_] : playerAnimStep_;
    Rectangle src{float(col * 32), float(row * 32), 32.0f, 32.0f};
    DrawTextureRec(texPlayer_, src, {std::round(playerPos_.x), std::round(playerPos_.y)}, WHITE);

    // Subtle floating golden star indicator above the Christmas tree if player hasn't decorated yet
    if (state_ == GameState::HOUSE_EXPLORE && score == 0) {
        float bob = std::sin(globalTime_ * 4.5f) * 2.5f;
        int sx = 316;
        int sy = static_cast<int>(33.0f + bob);
        DrawRectangle(sx - 2, sy, 5, 1, Color{255, 235, 120, 230});
        DrawRectangle(sx, sy - 2, 1, 5, Color{255, 235, 120, 230});
    }
}

void ChristmasGame::DrawTreeDecorateCanvas() {
    // 1. Modal teal frame + close-up living room & tree
    DrawTexture(texModalFrame_, 0, 0, WHITE);
    DrawTexture(texTreeRoom_, 0, 0, WHITE);

    // 2. Active string lights on the tree (right side x >= 184) + gentle twinkling bulbs
    if (activeLightIndex_ >= 0 && activeLightIndex_ < 6) {
        const auto& light = lights_[activeLightIndex_];
        Rectangle treeLightsSrc{184.0f, 0.0f, float(VIRTUAL_WIDTH - 184), float(VIRTUAL_HEIGHT)};
        DrawTextureRec(light.tex, treeLightsSrc, {184.0f, 0.0f}, WHITE);

        for (const auto& b : light.bulbs) {
            float tw = 0.5f + 0.5f * std::sin(globalTime_ * 3.8f + b.phase);
            if (tw > 0.35f) {
                float a = (tw - 0.35f) * 0.55f;
                DrawCircleGradient(static_cast<int>(b.pos.x), static_cast<int>(b.pos.y),
                                   6.5f, Fade(b.color, a), Fade(b.color, 0.0f));
            }
        }
    }

    // 3. Placed tree ornaments (bolas, laços, sinos, estrelas)
    for (int i = 0; i < static_cast<int>(placedOrnaments_.size()); ++i) {
        const auto& o = placedOrnaments_[i];
        const Texture2D& tex = GetCategoryTexture(o.category);
        const auto& rects = GetCategoryRects(o.category);
        Rectangle src = rects[o.variant];
        float s = EaseOutBack(o.popTimer);
        float sway = (o.category == DecoCategory::ESTRELAS) ? 0.0f : std::sin(globalTime_ * 2.0f + o.swayPhase) * 2.2f;
        Rectangle dst{o.pos.x, o.pos.y, src.width * s, src.height * s};
        Vector2 origin{dst.width * 0.5f, dst.height * 0.5f};

        // Subtle golden aura behind treetop star
        if (o.category == DecoCategory::ESTRELAS) {
            float glow = 0.22f + 0.12f * std::sin(globalTime_ * 4.0f);
            DrawCircleGradient(static_cast<int>(o.pos.x), static_cast<int>(o.pos.y),
                               18.0f, Fade(Color{255, 232, 120, 255}, glow), Fade(GOLD, 0.0f));
        }
        DrawTexturePro(tex, src, dst, origin, sway, WHITE);
    }

    // 4. Enabled presents under the tree in Y-sorted back-to-front order!
    for (int k = 0; k < 8; ++k) {
        int idx = presentDrawOrder_[k];
        if (!presentEnabled_[idx]) continue;
        const auto& p = presents_[idx];
        float s = EaseOutBack(presentPopAnim_[idx]);
        Rectangle src = p.sceneRect;
        float w = src.width * s;
        float h = src.height * s;
        // Anchor scale at bottom center so each gift pops up from the wooden floor
        Rectangle dst{
            src.x + (src.width - w) * 0.5f,
            src.y + (src.height - h),
            w, h
        };
        DrawTexturePro(p.tex, src, dst, {0, 0}, 0.0f, WHITE);
    }

    // 5. Left Sidebar
    DrawTexture(texSidebar_, 0, 0, WHITE);

    // Highlight active category tab on left column
    Rectangle activeTab = GetTabRect(static_cast<int>(activeCategory_));
    DrawRectangleLinesEx({activeTab.x - 2, activeTab.y - 2, activeTab.width + 4, activeTab.height + 4},
                         1.5f, Color{255, 224, 122, 255});
    for (int t = 0; t < 6; ++t) {
        Rectangle tr = GetTabRect(t);
        if (CheckCollisionPointRec(vMouse_, tr) && t != static_cast<int>(activeCategory_)) {
            DrawRectangleLinesEx({tr.x - 1, tr.y - 1, tr.width + 2, tr.height + 2},
                                 1.0f, Color{180, 235, 255, 200});
        }
    }

    // Draw items for the currently selected category inside sidebar slots
    if (activeCategory_ == DecoCategory::LUZES) {
        for (int i = 0; i < 6; ++i) {
            Rectangle slot = lights_[i].iconRect;
            if (activeLightIndex_ == i) {
                DrawRectangleRec(slot, Color{255, 230, 130, 52});
                DrawRectangleLinesEx(slot, 1.5f, Color{255, 224, 120, 255});
            } else if (CheckCollisionPointRec(vMouse_, slot)) {
                DrawRectangleLinesEx(slot, 1.0f, Color{210, 245, 255, 200});
            }
            // Crop ONLY the sidebar icon area (x < 180)
            DrawTextureRec(lights_[i].tex, slot, {slot.x, slot.y}, WHITE);
        }
    } else if (activeCategory_ == DecoCategory::PRESENTES) {
        // Draw matching subtle 4th-row slot frames (slots 6 and 7) so all 8 presents look cohesive
        for (int s = 6; s < 8; ++s) {
            Rectangle r = GetSlotRect(s);
            DrawRectangleRec(r, Color{64, 124, 154, 150});
            DrawRectangleLinesEx(r, 1.0f, Color{44, 92, 118, 220});
        }
        for (int i = 0; i < 8; ++i) {
            Rectangle slot = presents_[i].iconRect;
            if (presentEnabled_[i]) {
                DrawRectangleRec(slot, Color{255, 228, 128, 60});
                DrawRectangleLinesEx(slot, 1.5f, Color{255, 224, 120, 255});
            } else if (CheckCollisionPointRec(vMouse_, slot)) {
                DrawRectangleLinesEx(slot, 1.0f, Color{210, 245, 255, 200});
            }
            DrawTextureRec(presents_[i].tex, slot, {slot.x, slot.y}, WHITE);
            if (presentEnabled_[i]) {
                // Small bright green badge dot showing this gift is placed
                DrawCircle(static_cast<int>(slot.x + slot.width - 4), static_cast<int>(slot.y + 4), 2.5f,
                           Color{110, 235, 130, 255});
            }
        }
    } else {
        const Texture2D& tex = GetCategoryTexture(activeCategory_);
        const auto& rects = GetCategoryRects(activeCategory_);
        // Draw slot highlights first
        for (int i = 0; i < static_cast<int>(rects.size()); ++i) {
            Rectangle slot = GetSlotRect(i);
            if (selectedSlot_ == i) {
                DrawRectangleRec(slot, Color{255, 230, 130, 50});
                DrawRectangleLinesEx(slot, 1.5f, Color{255, 224, 120, 255});
            } else if (CheckCollisionPointRec(vMouse_, slot)) {
                DrawRectangleLinesEx(slot, 1.0f, Color{210, 245, 255, 200});
            }
        }
        DrawTexture(tex, 0, 0, WHITE);
    }

    // 6. Lower Sidebar Progress Bar & Compact Cozy Buttons (inside empty lower blue region y=224..355)
    int score = GetDecorationScore();
    Rectangle progBg{105, 252, 71, 7};
    DrawRectangleRec(progBg, Color{24, 56, 74, 255});
    if (score > 0) {
        Color barCol = (score >= 85) ? Color{130, 235, 135, 255} : Color{255, 212, 102, 255};
        DrawRectangleRec({progBg.x + 1, progBg.y + 1, (progBg.width - 2) * (score / 100.0f), progBg.height - 2}, barCol);
    }
    DrawRectangleLinesEx(progBg, 1.0f, Color{20, 42, 56, 255});

    // Category checklist dots (6 tiny lights for Bolas/Laços/Estrela/Sino/Luzes/Presente)
    for (int c = 0; c < 6; ++c) {
        bool ok = HasCategoryPlaced(static_cast<DecoCategory>(c));
        float cx = 110.0f + c * 12.2f;
        float cy = 269.0f;
        DrawCircle(static_cast<int>(cx), static_cast<int>(cy), 3.0f,
                   ok ? Color{255, 226, 112, 255} : Color{30, 66, 86, 255});
        DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 3.0f, Color{18, 40, 54, 255});
    }

    auto drawMiniBtn = [this](Rectangle r, Color fill, Color hoverFill, Color border) {
        bool hov = CheckCollisionPointRec(vMouse_, r);
        DrawRectangleRec(r, hov ? hoverFill : fill);
        DrawRectangleLinesEx(r, 1.0f, hov ? Color{255, 236, 150, 255} : border);
    };
    drawMiniBtn(BTN_UNDO,  Color{35, 76, 98, 255},  Color{52, 104, 132, 255}, Color{20, 44, 58, 255});
    drawMiniBtn(BTN_CLEAR, Color{88, 46, 52, 255},  Color{122, 62, 70, 255},  Color{48, 22, 26, 255});
    drawMiniBtn(BTN_DONE,  Color{154, 44, 42, 255}, Color{192, 58, 52, 255},  Color{235, 194, 112, 255});

    // Close button hover feedback
    if (CheckCollisionPointRec(vMouse_, MODAL_CLOSE_BTN)) {
        DrawRectangleLinesEx({410, 40, 16, 16}, 1.0f, Color{255, 240, 180, 255});
    }

    // 7. Live ghost preview when dragging or hovering on the tree with an ornament brush
    bool showBrushPreview = (isDraggingNew_ ||
                             (selectedSlot_ >= 0 &&
                              activeCategory_ != DecoCategory::LUZES &&
                              activeCategory_ != DecoCategory::PRESENTES &&
                              draggingPlacedIndex_ < 0 &&
                              CheckCollisionPointRec(vMouse_, TREE_AREA_RECT)));
    if (showBrushPreview && selectedSlot_ >= 0) {
        const Texture2D& tex = GetCategoryTexture(activeCategory_);
        const auto& rects = GetCategoryRects(activeCategory_);
        if (selectedSlot_ < static_cast<int>(rects.size())) {
            Rectangle src = rects[selectedSlot_];
            Vector2 p = vMouse_;
            bool snappedStar = false;
            if (activeCategory_ == DecoCategory::ESTRELAS &&
                Vector2Distance(p, TREETOP_SNAP) < TREETOP_SNAP_RADIUS) {
                p = TREETOP_SNAP;
                snappedStar = true;
            }
            bool valid = IsOnTree(p);
            if (snappedStar) {
                DrawCircleLines(static_cast<int>(TREETOP_SNAP.x), static_cast<int>(TREETOP_SNAP.y),
                                13.0f, Color{255, 232, 128, 220});
            }
            unsigned char ghostAlpha = isDraggingNew_ ? 235 : 175;
            Color tint = valid ? Color{255, 255, 255, ghostAlpha}
                               : Color{255, 120, 120, 140};
            Rectangle dst{p.x, p.y, src.width, src.height};
            DrawTexturePro(tex, src, dst, {src.width * 0.5f, src.height * 0.5f}, 0.0f, tint);
        }
    }
}

void ChristmasGame::DrawCrispText(const ViewportTransform& vp, const std::string& text,
                                  float vx, float vy, float vSize, Color color,
                                  bool centered, bool shadow) const {
    float fontSize = std::max(10.0f, vSize * vp.scale);
    float spacing = 0.8f;
    Vector2 sz = MeasureTextEx(uiFont_, text.c_str(), fontSize, spacing);
    float sx = vp.offsetX + vx * vp.scale;
    float sy = vp.offsetY + vy * vp.scale;
    if (centered) sx -= sz.x * 0.5f;

    if (shadow) {
        DrawTextEx(uiFont_, text.c_str(), {std::round(sx + 1.0f), std::round(sy + 1.0f)},
                   fontSize, spacing, Color{0, 0, 0, static_cast<unsigned char>(color.a * 0.75f)});
    }
    DrawTextEx(uiFont_, text.c_str(), {std::round(sx), std::round(sy)}, fontSize, spacing, color);
}

Vector2 ChristmasGame::MeasureCrispText(const ViewportTransform& vp, const std::string& text, float vSize) const {
    float fontSize = std::max(10.0f, vSize * vp.scale);
    Vector2 sz = MeasureTextEx(uiFont_, text.c_str(), fontSize, 0.8f);
    return {sz.x / vp.scale, sz.y / vp.scale};
}

void ChristmasGame::RenderScreenOverlay(const ViewportTransform& vp) {
    if (fadeAlpha_ > 0.6f) return;

    switch (state_) {
        case GameState::TITLE_MENU:
            DrawTitleOverlay(vp);
            break;
        case GameState::SETTINGS:
            DrawSettingsOverlay(vp);
            break;
        case GameState::HOUSE_EXPLORE:
            DrawHouseOverlay(vp);
            break;
        case GameState::TREE_DECORATE:
            DrawTreeOverlay(vp);
            break;
        case GameState::PAUSE_MENU:
            break;
    }
}

void ChristmasGame::DrawTitleOverlay(const ViewportTransform& vp) {
    DrawCrispText(vp, "Use o mouse ou setas + Enter  |  F11 Tela cheia",
                  VIRTUAL_WIDTH * 0.5f, 389.0f, 7.0f, Color{240, 205, 175, 190}, true, true);
}

void ChristmasGame::DrawSettingsOverlay(const ViewportTransform& vp) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::round(sfxVolume_ * 100.0f)));
    DrawCrispText(vp, buf, 318.0f, 204.0f, 7.5f, Color{245, 206, 165, 240}, false, true);

    std::snprintf(buf, sizeof(buf), "%d%%", static_cast<int>(std::round(musicVolume_ * 100.0f)));
    DrawCrispText(vp, buf, 318.0f, 237.0f, 7.5f, Color{245, 206, 165, 240}, false, true);
}

void ChristmasGame::DrawHouseOverlay(const ViewportTransform& vp) {
    // Top black margin: subtle non-intrusive status bar (zero overlap on house artwork!)
    int score = GetDecorationScore();
    std::string status = (score >= 85)
        ? "Árvore de Natal: Pronta e brilhando!"
        : TextFormat("Árvore de Natal: %d%% decorada", score);
    DrawCrispText(vp, status, 50.0f, 9.0f, 8.0f,
                  (score >= 85) ? Color{255, 232, 130, 255} : Color{235, 215, 195, 230}, false, true);

    DrawCrispText(vp, "[WASD / Setas] Andar   [E] Interagir   [ESC] Pausa",
                  VIRTUAL_WIDTH * 0.5f, 388.0f, 7.5f, Color{220, 205, 190, 225}, true, true);

    // Floating interaction prompt above active spot
    if (activeSpotIndex_ >= 0) {
        const auto& spot = interactiveSpots_[activeSpotIndex_];
        float px = playerPos_.x + 16.0f;
        float py = playerPos_.y - 14.0f + std::sin(globalTime_ * 5.0f) * 1.5f;
        Vector2 tsz = MeasureCrispText(vp, spot.prompt, 7.5f);
        px = Clamp(px, tsz.x * 0.5f + 8.0f, VIRTUAL_WIDTH - tsz.x * 0.5f - 8.0f);
        py = std::max(28.0f, py);

        Rectangle pill{
            vp.offsetX + (px - tsz.x * 0.5f - 5.0f) * vp.scale,
            vp.offsetY + (py - 2.5f) * vp.scale,
            (tsz.x + 10.0f) * vp.scale,
            (tsz.y + 5.0f) * vp.scale
        };
        DrawRectangleRounded(pill, 0.35f, 6, Color{24, 18, 28, 215});
        DrawRectangleRoundedLinesEx(pill, 0.35f, 6, 1.5f, Color{255, 224, 130, 235});
        DrawCrispText(vp, spot.prompt, px, py, 7.5f, Color{255, 244, 205, 255}, true, false);
    }

    // Speech bubble when inspecting cozy objects in the house
    if (bubbleTimer_ > 0.0f && !bubbleText_.empty()) {
        float alpha = Clamp(bubbleTimer_ * 1.5f, 0.0f, 1.0f);
        Vector2 tsz = MeasureCrispText(vp, bubbleText_, 8.0f);
        float bx = VIRTUAL_WIDTH * 0.5f;
        float by = 358.0f;
        Rectangle box{
            vp.offsetX + (bx - tsz.x * 0.5f - 8.0f) * vp.scale,
            vp.offsetY + (by - 4.0f) * vp.scale,
            (tsz.x + 16.0f) * vp.scale,
            (tsz.y + 8.0f) * vp.scale
        };
        DrawRectangleRounded(box, 0.35f, 6, Fade(Color{42, 18, 22, 235}, alpha));
        DrawRectangleRoundedLinesEx(box, 0.35f, 6, 1.5f, Fade(Color{240, 196, 130, 240}, alpha));
        DrawCrispText(vp, bubbleText_, bx, by, 8.0f, Fade(Color{255, 244, 226, 255}, alpha), true, false);
    }
}

void ChristmasGame::DrawTreeOverlay(const ViewportTransform& vp) {
    // Category title cleanly centered in the top blue strip of menu lateal.png (y=75)
    DrawCrispText(vp, CategoryDisplayName(activeCategory_), 140.5f, 76.0f, 8.2f,
                  Color{235, 248, 255, 255}, true, true);

    // Lower sidebar decoration progress label
    int score = GetDecorationScore();
    std::string progLabel = TextFormat("Enfeites: %d%%", score);
    DrawCrispText(vp, progLabel, 140.5f, 239.0f, 6.8f, Color{225, 242, 252, 240}, true, true);

    // Mini action button labels
    DrawCrispText(vp, "Desfazer", BTN_UNDO.x + BTN_UNDO.width * 0.5f, BTN_UNDO.y + 4.5f, 7.0f,
                  Color{230, 245, 255, 255}, true, true);
    DrawCrispText(vp, "Limpar", BTN_CLEAR.x + BTN_CLEAR.width * 0.5f, BTN_CLEAR.y + 4.5f, 7.0f,
                  Color{255, 225, 225, 255}, true, true);
    DrawCrispText(vp, "Pronto!", BTN_DONE.x + BTN_DONE.width * 0.5f, BTN_DONE.y + 5.5f, 7.5f,
                  Color{255, 244, 200, 255}, true, true);

    // Top modal title strip (in the dark teal border of tela.png at y=40)
    DrawCrispText(vp, "Decore a Árvore de Natal", 245.0f, 41.0f, 8.5f,
                  Color{238, 248, 255, 245}, true, true);

    // Bottom subtle control hint inside bottom black margin
    const char* hint = (activeCategory_ == DecoCategory::LUZES || activeCategory_ == DecoCategory::PRESENTES)
        ? "Clique no item para colocar ou remover   |   Botão direito remove   |   [ESC] Voltar"
        : "Arraste ou clique na árvore para enfeitar   |   Botão direito remove   |   [Ctrl+Z] Desfazer";
    DrawCrispText(vp, hint, VIRTUAL_WIDTH * 0.5f, 391.0f, 6.6f, Color{215, 228, 238, 220}, true, true);

    // Toast or festive celebration banner
    if (editorToastTimer_ > 0.0f && !editorToast_.empty()) {
        float alpha = Clamp(editorToastTimer_ * 1.4f, 0.0f, 1.0f);
        Vector2 tsz = MeasureCrispText(vp, editorToast_, 8.2f);
        float cx = 312.0f;
        float cy = 67.0f;
        Rectangle box{
            vp.offsetX + (cx - tsz.x * 0.5f - 8.0f) * vp.scale,
            vp.offsetY + (cy - 3.5f) * vp.scale,
            (tsz.x + 16.0f) * vp.scale,
            (tsz.y + 7.0f) * vp.scale
        };
        Color bg = celebrationActive_ ? Color{135, 32, 34, 235} : Color{22, 52, 70, 230};
        Color bd = celebrationActive_ ? Color{255, 224, 118, 255} : Color{170, 225, 245, 220};
        DrawRectangleRounded(box, 0.4f, 6, Fade(bg, alpha));
        DrawRectangleRoundedLinesEx(box, 0.4f, 6, 1.5f, Fade(bd, alpha));
        DrawCrispText(vp, editorToast_, cx, cy, 8.2f, Fade(Color{255, 248, 225, 255}, alpha), true, false);
    }
}

void ChristmasGame::SetStateForVerify(GameState state) {
    state_ = state;
    fadeAlpha_ = 0.0f;
    hasPendingTransition_ = false;
    if (state == GameState::HOUSE_EXPLORE) {
        playerPos_ = {298.0f, 100.0f}; // standing right in front of the Christmas tree
        playerDir_ = Direction::UP;
        activeSpotIndex_ = 0;
        ShowBubble("Que árvore linda! Hora de enfeitar!", 5.0f);
    }
}

void ChristmasGame::PopulateSampleTreeForVerify() {
    placedOrnaments_.clear();
    activeLightIndex_ = 0; // Multicolor lights
    for (int i = 0; i < 8; ++i) {
        presentEnabled_[i] = true;
        presentPopAnim_[i] = 1.0f;
    }
    // Star on treetop
    placedOrnaments_.push_back({DecoCategory::ESTRELAS, 0, TREETOP_SNAP, 1.0f, 0.0f});
    // Baubles
    placedOrnaments_.push_back({DecoCategory::BOLAS, 0, {285, 165}, 1.0f, 0.3f});
    placedOrnaments_.push_back({DecoCategory::BOLAS, 2, {326, 180}, 1.0f, 0.9f});
    placedOrnaments_.push_back({DecoCategory::BOLAS, 3, {268, 225}, 1.0f, 1.4f});
    placedOrnaments_.push_back({DecoCategory::BOLAS, 4, {345, 232}, 1.0f, 2.0f});
    placedOrnaments_.push_back({DecoCategory::BOLAS, 1, {305, 210}, 1.0f, 2.5f});
    // Bows
    placedOrnaments_.push_back({DecoCategory::LACOS, 2, {305, 145}, 1.0f, 0.7f});
    placedOrnaments_.push_back({DecoCategory::LACOS, 0, {248, 260}, 1.0f, 1.8f});
    // Bells
    placedOrnaments_.push_back({DecoCategory::SINOS, 4, {360, 260}, 1.0f, 1.1f});
    placedOrnaments_.push_back({DecoCategory::SINOS, 1, {288, 245}, 1.0f, 2.2f});
    activeCategory_ = DecoCategory::BOLAS;
    selectedSlot_ = 2;
    celebrationActive_ = true;
    ShowEditorToast("Feliz Natal! Árvore linda!", 5.0f);
}
