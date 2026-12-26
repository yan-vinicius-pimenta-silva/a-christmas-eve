#pragma once

#include "raylib.h"
#include "raymath.h"

#include <array>
#include <string>
#include <vector>

constexpr int VIRTUAL_WIDTH = 480;
constexpr int VIRTUAL_HEIGHT = 408;

enum class GameState {
    TITLE_MENU,
    HOUSE_EXPLORE,
    TREE_DECORATE,
    PAUSE_MENU,
    SETTINGS,
    MIDNIGHT_PROMPT,
    MIDNIGHT_CUTSCENE,
    SLEEP_ENDING
};

enum class Direction {
    DOWN = 0,
    LEFT = 1,
    RIGHT = 2,
    UP = 3
};

enum class DecoCategory {
    BOLAS = 0,
    LACOS = 1,
    ESTRELAS = 2,
    SINOS = 3,
    LUZES = 4,
    PRESENTES = 5
};

struct PlacedOrnament {
    DecoCategory category;
    int variant;
    Vector2 pos;       // center in virtual 480x408 coordinates
    float popTimer;    // 0..1 bounce-in animation
    float swayPhase;
};

struct BulbGlow {
    Vector2 pos;
    Color color;
    float phase;
};

struct Particle {
    Vector2 pos;
    Vector2 vel;
    float life;
    float maxLife;
    float size;
    Color color;
    bool starShape;
};

struct InteractiveSpot {
    Rectangle trigger;
    std::string prompt;
    std::string message;
    enum class Action {
        MESSAGE,
        OPEN_TREE,
        OPEN_CLOCK,
        OPEN_BED,
        TOGGLE_MUSIC_SPEED,
        TELEPORT
    } action;
    Vector2 teleportDest;
    Direction teleportFacing;
};

struct PresentAsset {
    std::string filename;
    Texture2D tex{};
    Rectangle iconRect{};
    Rectangle sceneRect{};
    int bottomY = 0;
    int slotIndex = 0;
};

struct LightAsset {
    std::string filename;
    Texture2D tex{};
    Rectangle iconRect{};
    int slotIndex = 0;
    Color accentColor{};
    std::vector<BulbGlow> bulbs;
};

struct ViewportTransform {
    float scale = 2.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;
    Rectangle destRect{0, 0, VIRTUAL_WIDTH * 2.0f, VIRTUAL_HEIGHT * 2.0f};
};

class ChristmasGame {
public:
    bool Init(const std::string& assetBasePath);
    void Unload();

    void Update(float dt, const ViewportTransform& vp);
    void RenderCanvas();
    void RenderScreenOverlay(const ViewportTransform& vp);

    bool ShouldQuit() const { return shouldQuit_; }

    // Helpers for automated verification
    void SetStateForVerify(GameState state);
    void PopulateSampleTreeForVerify();
    void SetCategoryForVerify(DecoCategory cat) { activeCategory_ = cat; }
    void SetCutsceneTimeForVerify(float t);
    void SetSleepTimeForVerify(float t);

private:
    std::string assetBase_;
    std::string saveFilePath_;
    bool loaded_ = false;
    bool shouldQuit_ = false;
    bool audioReady_ = false;

    GameState state_ = GameState::TITLE_MENU;
    GameState settingsReturnState_ = GameState::TITLE_MENU;
    float globalTime_ = 0.0f;
    float fadeAlpha_ = 0.0f;
    float fadeDir_ = 0.0f;
    GameState pendingState_ = GameState::TITLE_MENU;
    bool hasPendingTransition_ = false;

    // Fonts
    Font uiFont_{};
    bool hasCustomFont_ = false;

    // Audio
    Sound clickSfx_{};
    Sound clockChimeSfx_{};
    Sound sleighBellsSfx_{};
    Music bgmNormal_{};
    Music bgmSlowed_{};
    bool useSlowedMusic_ = false;
    float sfxVolume_ = 0.75f;
    float musicVolume_ = 0.55f;
    float prevSfxVolume_ = 0.75f;
    float prevMusicVolume_ = 0.55f;
    bool draggingSfxSlider_ = false;
    bool draggingMusicSlider_ = false;

    // Textures — Menus & House
    Texture2D texTitleBg_{};
    Texture2D texTitleFg_{};
    Texture2D texPausePanel_{};
    Texture2D texConfigPanel_{};
    Texture2D texConfigBars_{};
    Texture2D texConfigIcons_{};

    Texture2D texHouse_{};
    std::array<Texture2D, 4> texHouseDeco_{};
    std::array<Texture2D, 4> texHouseLightsOnly_{};
    Texture2D texPlayer_{};

    // Textures — Tree Editor
    Texture2D texModalFrame_{};
    Texture2D texTreeRoom_{};
    Texture2D texTreeRoomWindowCutout_{};
    Texture2D texSidebar_{};
    Texture2D texBolas_{};
    Texture2D texLacos_{};
    Texture2D texEstrelas_{};
    Texture2D texSinos_{};

    std::array<LightAsset, 6> lights_{};
    std::array<PresentAsset, 8> presents_{};
    std::array<int, 8> presentDrawOrder_{}; // Y-sorted indices

    // Sprite crop rectangles for ornament sheets (in 480x408 sheet coordinates)
    std::vector<Rectangle> bolaRects_;
    std::vector<Rectangle> lacoRects_;
    std::vector<Rectangle> estrelaRects_;
    std::vector<Rectangle> sinoRects_;

    // Tree foliage hit mask
    std::vector<unsigned char> treeMask_;

    // Menu keyboard navigation
    int menuFocusIndex_ = 0;

    // House exploration state
    Vector2 playerPos_{242.0f, 188.0f}; // top-left of 32x32 sprite
    Direction playerDir_ = Direction::UP;
    int playerAnimStep_ = 0;
    float playerAnimTimer_ = 0.0f;
    bool playerMoving_ = false;
    float houseDecoTimer_ = 0.0f;
    int houseDecoFrame_ = 0;

    std::vector<Rectangle> walkableZones_;
    std::vector<Rectangle> solidObstacles_;
    std::vector<InteractiveSpot> interactiveSpots_;
    int activeSpotIndex_ = -1;

    std::string bubbleText_;
    float bubbleTimer_ = 0.0f;
    bool hasOpenedTreeOnce_ = false;

    // Tree decoration state
    DecoCategory activeCategory_ = DecoCategory::BOLAS;
    int selectedSlot_ = 0;             // brush variant (-1 = none)
    bool isDraggingNew_ = false;       // dragging straight from sidebar
    int draggingPlacedIndex_ = -1;     // moving an existing ornament on tree
    Vector2 dragOriginalPos_{0, 0};
    Vector2 dragGrabOffset_{0, 0};

    std::vector<PlacedOrnament> placedOrnaments_;
    int activeLightIndex_ = -1;        // -1 = off, 0..5 = light style
    std::array<bool, 8> presentEnabled_{};
    std::array<float, 8> presentPopAnim_{};

    struct TreeSnapshot {
        std::vector<PlacedOrnament> ornaments;
        int activeLight;
        std::array<bool, 8> presents;
    };
    std::vector<TreeSnapshot> undoStack_;

    std::string editorToast_;
    float editorToastTimer_ = 0.0f;
    bool celebrationActive_ = false;
    float celebrationTimer_ = 0.0f;

    // Ambient & effect particles (in virtual 480x408 coordinates)
    std::vector<Particle> titleSnow_;
    std::vector<Particle> sparkles_;
    std::vector<Particle> windowSnow_;
    std::vector<Particle> sleighTrail_;

    // Midnight prompt & cutscene state
    int midnightPromptFocus_ = 0;
    float cutsceneTime_ = 0.0f;
    int cutsceneChimesPlayed_ = 0;
    bool cutsceneLightsClicked_ = false;
    bool cutsceneSleighBellsPlayed_ = false;
    bool hasSeenMidnightOnce_ = false;
    bool hasSleptOnce_ = false;
    bool savedSlowedMusicBeforeCutscene_ = false;
    float sleepTime_ = 0.0f;

    // Cached mouse position in virtual coordinates
    Vector2 vMouse_{0, 0};

    // Setup helpers
    std::string AssetPath(const std::string& rel) const;
    void BuildHouseWorld();
    void BuildOrnamentRects();
    void BuildTreeMaskFromImage(const Image& img);
    void BuildWindowCutoutFromImage(const Image& img);
    void BuildHouseLightsOnlyTexture(int frameIdx, const Image& img);
    void BuildProceduralSounds();
    void ExtractLightBulbs(LightAsset& light, const Image& img);
    void InitTitleSnow();
    void InitWindowSnow();

    // Gameplay helpers
    void PlayClick(float pitch = 1.0f);
    void PlayClockChime(float pitch = 1.0f);
    void PlaySleighBells();
    void StartMidnightCutscene();
    void EndMidnightCutscene();
    void StartSleepEnding();
    void WakeUpFromSleep(bool toTitleMenu);
    void StartTransition(GameState next);
    void ShowBubble(const std::string& text, float duration = 2.8f);
    void ShowEditorToast(const std::string& text, float duration = 2.0f);
    void SpawnSparkles(Vector2 center, int count, Color baseColor);
    void PushUndoSnapshot();
    void PerformUndo();
    void ClearTree();
    void SaveTreeState() const;
    void LoadTreeState();

    // Update per state
    void UpdateTitleMenu(float dt);
    void UpdateSettings(float dt);
    void UpdatePauseMenu(float dt);
    void UpdateHouseExplore(float dt);
    void UpdateTreeDecorate(float dt);
    void UpdateMidnightPrompt(float dt);
    void UpdateMidnightCutscene(float dt);
    void UpdateSleepEnding(float dt);
    void UpdateParticles(float dt);

    // Render per state (virtual 480x408 canvas)
    void DrawTitleMenuCanvas();
    void DrawSettingsCanvas();
    void DrawPauseMenuCanvas();
    void DrawHouseExploreCanvas();
    void DrawTreeDecorateCanvas();
    void DrawMidnightPromptCanvas();
    void DrawMidnightCutsceneCanvas();
    void DrawSleepEndingCanvas();
    void DrawSantaSleighPixelArt(Vector2 pos, float animTime) const;

    // Render screen-space crisp typography overlays
    void DrawHouseOverlay(const ViewportTransform& vp);
    void DrawTreeOverlay(const ViewportTransform& vp);
    void DrawSettingsOverlay(const ViewportTransform& vp);
    void DrawTitleOverlay(const ViewportTransform& vp);
    void DrawMidnightPromptOverlay(const ViewportTransform& vp);
    void DrawMidnightCutsceneOverlay(const ViewportTransform& vp);
    void DrawSleepEndingOverlay(const ViewportTransform& vp);

    // Collision & ornament helpers
    Rectangle GetPlayerFootRect(Vector2 pos) const;
    bool IsFootRectWalkable(Rectangle foot) const;
    bool IsOnTree(Vector2 p) const;
    const Texture2D& GetCategoryTexture(DecoCategory cat) const;
    const std::vector<Rectangle>& GetCategoryRects(DecoCategory cat) const;
    Rectangle GetSlotRect(int slotIdx) const;
    Rectangle GetTabRect(int tabIdx) const;
    int GetDecorationScore() const;
    bool HasCategoryPlaced(DecoCategory cat) const;
    void DrawCrispText(const ViewportTransform& vp, const std::string& text,
                       float vx, float vy, float vSize, Color color,
                       bool centered = false, bool shadow = true) const;
    Vector2 MeasureCrispText(const ViewportTransform& vp, const std::string& text, float vSize) const;
};
