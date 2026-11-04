#ifndef ENGINE_H
#define ENGINE_H

#include <SDL2/SDL.h>
#include <chrono>
#include <string>
#include <vector>

#include "Player.h"
#include "Particle.h"
#include "Room.h"
#include "EnemyManager.h"
#include "Camera.h"
#include "InputManager.h"
#include "Texture.h"
#include "ShrineState.h"
#include "Progression.h"
#include "FrontendState.h"
#include "SaveStore.h"
#include "LightingSystem.h"
#include "PolishState.h"
#include "GraveboundCombat.h"
#include "CathedralKnight.h"
#include "TownResident.h"
#include <map>
#include <set>
#include <unordered_set>

struct Door {
    SDL_Rect hitbox;
    int targetRoom;
    float spawnPlayerX;
    float spawnPlayerY;
    bool fade = false;
    bool drawMarker = true;
    std::string connectionId;
};

class Engine {
private:
    bool isRunning;
    SDL_Window* window;
    SDL_Renderer* renderer;

    const int TARGET_FPS = 60;
    const std::chrono::milliseconds FRAME_DELAY{1000 / TARGET_FPS};

    int windowWidth;
    int windowHeight;
    std::string windowTitle;

    Player player;
    Camera camera;
    InputManager inputManager;
    Texture playerIdleTexture;
    Texture playerWalkTextures[6];
    std::map<const Texture*, int> playerFootRows;
    Texture stoneTilesTexture;
    Texture artPolishTexture;
    Texture platformPiecesTexture;
    Texture architectureTexture;
    LightingSystem lighting;
    mutable std::map<std::string, SDL_Rect> propVisibleCache;


    int currentRoom;
    int prisonDoorHP;
    bool isPrisonDoorBroken;
    bool hasHitDoorThisSwing;
    SDL_Rect prisonDoorRect;
    SDL_Rect shrineHitbox;
    bool isShrineActivated;
    ShrineState shrineState;
    Progression progression;
    FrontendState frontend;
    PolishState polish;
    std::set<int> discoveredAreas;
    std::unordered_set<Enemy*> hitEnemiesThisSwing;
    std::vector<TownResident> townResidents;
    bool townDialogueOpen = false;
    int townSpeaker = -1;
    int townTopic = 0;
    int townLine = 0;
    bool townChoosing = true;
    bool townGateTransitionActive = false;
    int townGateStage = 0;
    float townGateTime = 0.0f;
    Door townGatePendingDoor{};
    Inventory inventory;
    std::set<std::string> openedChests;
    bool inventoryOpen = false;
    int inventorySelection = 0;
    int inventoryFilter = 0;
    std::string inventoryNotice;
    float inventoryNoticeUntil = 0.0f;
    float playerHurtTimer = 0.0f;
    bool townEntranceRevealed = false;
    bool playerWasInWater = false;
    float waterSplashCooldown = 0.0f;
    bool graveyardSignOpen = false;
    bool gravekeeperDialogueOpen = false;
    int gravekeeperLine = 0;
    int gravekeeperChoice = 0;
    bool gravekeeperChoosing = true;
    bool graveyardArenaTriggered = false;
    bool graveyardArenaFocusActive = false;
    float graveyardIntroTime = -1.0f;
    bool graveyardSkullAwake = false;
    GraveboundCombatState graveboundCombat;
    bool graveboundDefeated = false;
    CathedralKnightState cathedralKnight;
    bool cathedralKnightDefeated = false;
    bool graveboundIntroSeen = false;
    float shrineGlowTimer;
    float areaTitleCardTimer;
    const char* currentAreaName;

    Room room;
    std::vector<Door> doors;
    EnemyManager enemyManager;
    std::vector<Particle> particles;

    void LoadConfiguration();
    void Initialize();
    void ProcessInput();
    void Update(double deltaTime);
    void Render();
    void RenderHUD();
    void Clean();
    void LoadRoom(int roomID);
    void RefreshWorldConnections();
    void RenderWorldSkeletonMarkers();
    void RenderWorldSkeletonUI();
    void RenderCathedralApproachBackdrop();
    void RenderCathedralApproachTrail();
    bool UpdateShrineRest(double deltaTime);
    void RespawnAtCheckpoint();
    void TryOpenShrineMenu();
    void HandleShrineMenuKey(SDL_Keycode key);
    void RenderShrineMenu();
    void AwardAsh(int amount);
    float GetGravekeeperX() const;
    bool CanTalkToGravekeeper() const;
    bool HandleGravekeeperEvent(const SDL_Event& event);
    void RenderGravekeeperWorld();
    void RenderGravekeeperUI();
    void RenderShrineControls();
    void CompleteGraveboundVictory();
    bool UpdateGraveboundCombat(double deltaTime);
    void ResetCathedralKnight();
    bool CommitCathedralKnightVictory();
    bool ApplyCathedralKnightHit(int direction);
    bool UpdateCathedralKnight(double deltaTime);
    void RenderCathedralKnightWorld();
    void RenderCathedralKnightUI();
    float GetGraveboundVisualLift() const;
    void RenderGraveboundCombatFX();
    int GetGraveboundBoneHeight() const;
    bool ApplyGraveboundHit(int direction);
    bool IsGraveyardIntroActive() const;
    void BeginGraveyardIntro();
    void AdvanceGraveyardIntro(double deltaTime);
    void RenderGraveboundIntroWorld();
    void RenderGraveboundIntroUI();
    void ResetGraveyardArena();
    void UpdateGraveyardArena();
    void RenderGraveyardArenaMarker();
    bool CanReadGraveyardSign() const;
    bool HandleGraveyardSignEvent(const SDL_Event& event);
    void RenderGraveyardSignWorld();
    void RenderGraveyardBackdrop();
    void RenderGraveyardGround();
    void RenderGraveyardSignUI();
    void UpdatePolish(double deltaTime, bool active);
    void ResetPolish();
    void NotifyPlayerHit();
    void ShowActionFeedback(const std::string& message, bool stamina = false, bool soul = false);
    bool ResolvePlayerPlatforms(float previousX, float previousY);
    void RenderRoomDecor();
    void RenderGrassTerrainEdges();
    void RenderNaturalTerrain();
    bool RenderPolishedNaturalTerrain();
    void RenderPolishedStone(const SDL_Rect& bounds,bool background=false,bool cap=false);
    void RenderPolishedCathedralBackdrop();
    void RenderConnectedStoneCaps();
    void UpdateTownEntrance();
    void RenderTownEntranceBackdrop();
    void RenderTownEntranceRoad();
    void RenderTownEntranceForeground();
    void RenderTownInteriorSky();
    void RenderTownInteriorBackdrop();
    void RenderTownInteriorRoad();
    void RenderTownInteriorForeground();
    void BeginTownGateTransition(const Door& door);
    bool HandleTownGateTransitionEvent(const SDL_Event& event);
    void UpdateTownGateTransition(double deltaTime);
    void RenderTownGateTransitionOverlay();
    void ResetTownResidents();
    void UpdateTownResidents(double deltaTime);
    int NearestTownResident() const;
    bool HandleTownResidentEvent(const SDL_Event& event);
    void CloseTownDialogue();
    void RenderTownResidentsWorld();
    void RenderTownResidentsUI();
    bool IsPlayerInCausewayWater() const;
    void UpdateCausewayWater(double deltaTime);
    void RenderCausewayWaterBack();
    void RenderCausewayWaterFront();
    SDL_Rect GetPropSource(const std::string& kind) const;
    SDL_Rect GetGroundedPropBounds(const AreaProp& prop) const;
    void RenderWorldContactShadows();
    void RenderShrineWorld();
    void RenderWorldLighting();
    void RenderPlayerWeapon(const SDL_Rect& sprite,int frame,bool walking);
    void SyncInventoryWeapon();
    void CloseInventory();
    bool HandleInventoryEvent(const SDL_Event& event);
    void RenderInventory();
    bool ClaimVesperGreatsword(bool feedback);
    bool HandleVesperSwordPickupEvent(const SDL_Event& event);
    bool CanInteractWithHouse() const;
    const WorldConnection* NearestUpConnection() const;
    void ActivateUpConnection(const WorldConnection& connection);
    bool HandleHouseEvent(const SDL_Event& event);
    void TryLootHouseChest();
    void RenderHouseBackdrop();
    void RenderHouseFloor();
    void RenderHouseWorld();
    void RenderHouseUI();
    bool UpdateFrontend(double deltaTime);
    bool HandleFrontendEvent(const SDL_Event& event);
    bool ShouldRenderTitle() const;
    void RenderTitleScreen();
    void RenderFrontendOverlay();
    void RefreshContinue();
    bool FindValidSave(SaveData& data, bool& recovered);
    bool ValidateSaveWorld(const SaveData& data);
    bool StartSession(const SaveData& data);
    bool SaveGame();
    void OpenPauseMenu();
    void BeginQuit();

public:
    Engine();
    void Run();
    void Stop();
};

#endif





















