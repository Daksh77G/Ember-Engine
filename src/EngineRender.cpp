#include "Engine.h"
#include "GameObject.h"
#include "Enemy.h"
#include "Font.h"
#include <cmath>

void DrawPixelString(SDL_Renderer* ren, const char* text, int x, int y, int size) {
    int spacing = size + 6;
    for (int i = 0; text[i] != '\0'; ++i) {
        if (text[i] != ' ') {
            DrawPixelChar(ren, text[i], x + (i * spacing), y, size);
        }
    }
}

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 16, 16, 22, 255); 
    SDL_RenderClear(renderer);

    float parallaxOffsetX = camera.GetX() * 0.3f;
    for (int i = 0; i < 15; ++i) {
        int pX = (i * 240) - (int)parallaxOffsetX;
        SDL_Rect body = { pX, -50, 45, 770 }, cap = { pX - 5, -50, 55, 15 }, bse = { pX - 5, 705, 55, 15 };
        SDL_SetRenderDrawColor(renderer, 22, 23, 30, 255); SDL_RenderFillRect(renderer, &body);
        SDL_SetRenderDrawColor(renderer, 26, 28, 36, 255); SDL_RenderFillRect(renderer, &cap); SDL_RenderFillRect(renderer, &bse);

        int lantY = 180 + (i % 2 * 60); 
        SDL_Rect ironHanger = { pX + 45, lantY, 14, 4 }, lantCap = { pX + 53, lantY + 4, 10, 4 }, lantGlass = { pX + 55, lantY + 8, 6, 10 };
        SDL_SetRenderDrawColor(renderer, 44, 53, 64, 255); SDL_RenderFillRect(renderer, &ironHanger); SDL_RenderFillRect(renderer, &lantCap);
        Uint8 lanternGlow = (Uint8)(190 + sin(shrineGlowTimer + i) * 65);
        SDL_SetRenderDrawColor(renderer, 230, 126, 34, lanternGlow); SDL_RenderFillRect(renderer, &lantGlass);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (int slice = 0; slice < 6; ++slice) {
            int beamW = 6 + (slice * 12), beamX = (pX + 58) - (beamW / 2), beamY = lantY + 18 + (slice * 20);
            SDL_Rect lightCone = { beamX, beamY, beamW, 20 };
            Uint8 beamAlpha = (Uint8)(18 - (slice * 2.5));
            SDL_SetRenderDrawColor(renderer, 230, 126, 34, beamAlpha); SDL_RenderFillRect(renderer, &lightCone);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    if (currentRoom == 0) {
        int bX = 220 - (int)camera.GetX();
        SDL_Rect plate = { bX, 180, 400, 240 }, trim = { bX, 180, 400, 4 };
        SDL_SetRenderDrawColor(renderer, 28, 30, 40, 255); SDL_RenderFillRect(renderer, &plate);
        SDL_SetRenderDrawColor(renderer, 52, 73, 94, 255); SDL_RenderFillRect(renderer, &trim);
        DrawPixelString(renderer, "A-D MOVE", bX + 30, 205, 12);
        DrawPixelString(renderer, "W JUMP", bX + 30, 245, 12);
        DrawPixelString(renderer, "E ATTACK", bX + 30, 285, 12);
        DrawPixelString(renderer, "SHIFT DASH", bX + 30, 325, 12);
        DrawPixelString(renderer, "H HEAL", bX + 30, 365, 12);
    }

    // Platforms
    SDL_SetRenderDrawColor(renderer, 36, 43, 54, 255); 
    for (size_t i = 0; i < room.platforms.size(); ++i) {
        SDL_Rect r = { (int)(room.platforms[i].x - camera.GetX()), room.platforms[i].y, room.platforms[i].w, room.platforms[i].h }, t = { (int)(room.platforms[i].x - camera.GetX()), room.platforms[i].y, room.platforms[i].w, 4 };
        SDL_SetRenderDrawColor(renderer, 36, 43, 54, 255); SDL_RenderFillRect(renderer, &r);
        SDL_SetRenderDrawColor(renderer, 65, 78, 96, 255); SDL_RenderFillRect(renderer, &t);
    }

    // TEMPORARY TILESET DEBUG
    if (stoneTilesTexture.IsLoaded()) {
        SDL_Rect atlasPreview = {900, 20, 300, 155};
        stoneTilesTexture.Render(renderer, atlasPreview);
    }

    // Jail Bars
    if (!isPrisonDoorBroken && currentRoom == 0) {
        int startGateX = (int)(prisonDoorRect.x - camera.GetX());
        SDL_SetRenderDrawColor(renderer, 142, 68, 173, 255); 
        for (int barOffset = 0; barOffset < prisonDoorRect.w; barOffset += 6) {
            SDL_Rect thinBar = { startGateX + barOffset, prisonDoorRect.y, 3, prisonDoorRect.h };
            SDL_RenderFillRect(renderer, &thinBar);
        }
        SDL_Rect topHinge = { startGateX - 2, prisonDoorRect.y, prisonDoorRect.w + 4, 8 }, bottomHinge = { startGateX - 2, prisonDoorRect.y + prisonDoorRect.h - 8, prisonDoorRect.w + 4, 8 };
        SDL_RenderFillRect(renderer, &topHinge); SDL_RenderFillRect(renderer, &bottomHinge);

        SDL_SetRenderDrawColor(renderer, 192, 57, 43, 255); 
        if (prisonDoorHP <= 2) { SDL_Rect c1 = { startGateX, prisonDoorRect.y + 40, prisonDoorRect.w, 8 }; SDL_RenderFillRect(renderer, &c1); }
        if (prisonDoorHP <= 1) { SDL_Rect c2 = { startGateX, prisonDoorRect.y + 120, prisonDoorRect.w, 8 }; SDL_RenderFillRect(renderer, &c2); }
    }

    // Cylinder pillar
    if (isPrisonDoorBroken && currentRoom == 0) {
        int arcX = 700 - (int)camera.GetX();
        SDL_Rect edgeL = { arcX, 0, 6, 260 }, mid = { arcX + 6, 0, 24, 260 }, edgeR = { arcX + 30, 0, 6, 260 };
        SDL_SetRenderDrawColor(renderer, 28, 33, 41, 255);  SDL_RenderFillRect(renderer, &edgeL);
        SDL_SetRenderDrawColor(renderer, 44, 53, 64, 255);  SDL_RenderFillRect(renderer, &mid);
        SDL_SetRenderDrawColor(renderer, 20, 24, 30, 255);  SDL_RenderFillRect(renderer, &edgeR);
        
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (int slice = 0; slice < 12; ++slice) {
            int beamWidth = 36 + (slice * 14), beamX = (arcX + 18) - (beamWidth / 2), beamY = 260 + (slice * 30);
            SDL_Rect lightSlice = { beamX, beamY, beamWidth, 30 };
            Uint8 alphaGlow = (Uint8)(22 - (slice * 1.5));
            SDL_SetRenderDrawColor(renderer, 240, 240, 250, alphaGlow); SDL_RenderFillRect(renderer, &lightSlice);
        }
        // TYPO FIXED HERE
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    // Gateways
    for (size_t dIndex = 0; dIndex < doors.size(); dIndex++) {
        Door door = doors[dIndex];
        int dX = (int)(door.hitbox.x - camera.GetX()), dY = door.hitbox.y;
        SDL_Rect doorRect = { dX, dY, door.hitbox.w, door.hitbox.h }, lintel = { dX - 4, dY - 8, door.hitbox.w + 8, 8 };
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); SDL_RenderFillRect(renderer, &doorRect);
        SDL_SetRenderDrawColor(renderer, 76, 92, 107, 255); SDL_RenderFillRect(renderer, &lintel);
    }

    // Advanced Shaped Beetle Enemy
    for (size_t i = 0; i < enemyManager.GetEnemies().size(); ++i) {
        Enemy* enemy = enemyManager.GetEnemies()[i].get();

        float oX = enemy->GetX() - camera.GetX();
        float oY = enemy->GetY();
        int oW = enemy->GetWidth();
        int oH = enemy->GetHeight();

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        int eDir = enemy->GetDirection();
        for (int f = 0; f < 10; ++f) {
            int sliceW = 15 + (f * 12);
            int sliceX = (eDir == 1) ? (int)oX + oW + (f * 25) : (int)oX - (f * 25) - sliceW;
            int sliceY = (int)oY + (oH / 2) - (sliceW / 2);
            SDL_Rect fovSlice = { sliceX, sliceY, sliceW, sliceW };
            
            Uint8 fovAlpha = (Uint8)(enemy->GetIsAggroed() ? (24 - f * 2) : (12 - f * 1.2));
            if (enemy->GetIsAggroed()) SDL_SetRenderDrawColor(renderer, 231, 76, 60, fovAlpha);
            else SDL_SetRenderDrawColor(renderer, 230, 126, 34, fovAlpha);
            SDL_RenderFillRect(renderer, &fovSlice);
        }
        // TYPO FIXED HERE
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        SDL_SetRenderDrawColor(renderer, 24, 25, 30, 255); 
        int scuttleCycle = (int)(sin(shrineGlowTimer * 6.0f) * 8.0f);
        SDL_Rect legFront = { (int)oX + 10, (int)oY + oH - 6, 4, 10 + scuttleCycle };
        SDL_Rect legMid   = { (int)oX + 28, (int)oY + oH - 6, 4, 10 - scuttleCycle };
        SDL_Rect legBack  = { (int)oX + 46, (int)oY + oH - 6, 4, 10 + scuttleCycle };
        SDL_RenderFillRect(renderer, &legFront); SDL_RenderFillRect(renderer, &legMid); SDL_RenderFillRect(renderer, &legBack);

        SDL_Rect coreBody  = { (int)oX + 6,  (int)oY + 12, oW - 12, oH - 18 }; 
        SDL_Rect upperDome = { (int)oX + 12, (int)oY + 4,  oW - 24, 8 };       
        SDL_SetRenderDrawColor(renderer, 53, 59, 72, 255); 
        SDL_RenderFillRect(renderer, &coreBody); SDL_RenderFillRect(renderer, &upperDome);

        SDL_Rect scaleRidge = { (int)oX + 28, (int)oY + 4, 4, oH - 10 };
        SDL_SetRenderDrawColor(renderer, 44, 47, 57, 255); SDL_RenderFillRect(renderer, &scaleRidge);

        SDL_Rect bugHead = { (int)oX + 16, (int)oY + 14, 28, 20 };
        SDL_SetRenderDrawColor(renderer, 47, 54, 64, 255); SDL_RenderFillRect(renderer, &bugHead);

        SDL_Rect eyeL = { (int)oX + 22, (int)oY + 20, 6, 8 };
        SDL_Rect eyeR = { (int)oX + 32, (int)oY + 20, 6, 8 };
        SDL_SetRenderDrawColor(renderer, 243, 156, 18, 255); SDL_RenderFillRect(renderer, &eyeL); SDL_RenderFillRect(renderer, &eyeR);

        if (enemy->GetIsMonsterAttacking()) {
            int mSlashX = (eDir == 1) ? (int)oX + oW : (int)oX - 40;
            SDL_Rect mandibleStrike = { mSlashX, (int)oY + 10, 40, 30 };
            SDL_SetRenderDrawColor(renderer, 236, 240, 241, 240);
            SDL_RenderFillRect(renderer, &mandibleStrike);
        }

        if (enemy->GetCurrentHP() < 3) {
            SDL_Rect hpBg = { (int)oX + 4, (int)oY - 14, oW - 8, 6 };
            SDL_Rect hpFg = { (int)oX + 4, (int)oY - 14, (int)((oW - 8) * ((float)enemy->GetCurrentHP() / 3.0f)), 6 };
            SDL_SetRenderDrawColor(renderer, 44, 53, 64, 255); SDL_RenderFillRect(renderer, &hpBg);
            SDL_SetRenderDrawColor(renderer, 192, 57, 43, 255); SDL_RenderFillRect(renderer, &hpFg);
        }
    }

    for (auto& p : particles) { float origPX = p.x; p.x -= camera.GetX(); p.Render(renderer); p.x = origPX; }

    float plX = player.x - camera.GetX(), plY = player.y;
    bool isMoving = player.moveLeft || player.moveRight;
    int frame = isMoving
        ? static_cast<int>((SDL_GetTicks() / 100) % 6)
        : 0;

    SDL_Rect playerSprite = {
        static_cast<int>(plX),
        static_cast<int>(plY) - 16,
        64,
        80
    };

    if (isMoving && playerWalkTextures[frame].IsLoaded()) {
        playerWalkTextures[frame].Render(
            renderer, playerSprite, nullptr, player.facingDirection != 1
        );
    } else if (playerIdleTexture.IsLoaded()) {
        playerIdleTexture.Render(
            renderer, playerSprite, nullptr, player.facingDirection != 1
        );
    } else {
        SDL_Rect cloak = { (int)plX + 8, (int)plY + 20, 48, 44 };

        if (player.currentState == PlayerState::DODGING)
            SDL_SetRenderDrawColor(renderer, 41, 128, 185, 180);
        else if (player.currentState == PlayerState::HEALING)
            SDL_SetRenderDrawColor(renderer, 240, 240, 245, 220);
        else
            SDL_SetRenderDrawColor(renderer, 108, 113, 125, 255);

        SDL_RenderFillRect(renderer, &cloak);

        SDL_Rect head = {
            (int)plX + 6, (int)plY - 4, 52, 28
        };
        SDL_Rect pEyeL = {
            (int)plX + 16 + ((player.facingDirection == 1) ? 6 : -6),
            (int)plY + 6, 10, 14
        };
        SDL_Rect pEyeR = {
            (int)plX + 36 + ((player.facingDirection == 1) ? 6 : -6),
            (int)plY + 6, 10, 14
        };

        SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255);
        SDL_RenderFillRect(renderer, &head);

        SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255);
        SDL_RenderFillRect(renderer, &pEyeL);
        SDL_RenderFillRect(renderer, &pEyeR);
    }
// Sweeping Weapon Crescent
if (player.isAttackActive) {
int aX = (int)((float)player.attackHitbox.x - camera.GetX());
int aY = player.attackHitbox.y;
int aW = player.attackHitbox.w;
int aH = player.attackHitbox.h;
SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
for (int slice = 0; slice < aH; slice += 4) {
float percentage = (float)slice / (float)aH;
float curveFactor = sin(percentage * 3.14159f);
int sliceW = (int)(aW * curveFactor);
int sliceX = (player.facingDirection == 1) ? aX + (int)(slice * 0.4f) : (aX + aW - sliceW) - (int)(slice * 0.4f);
SDL_Rect bladeSlice = { sliceX, aY + slice, sliceW, 4 };
Uint8 slashAlpha = (Uint8)(160 + (curveFactor * 95));
SDL_SetRenderDrawColor(renderer, 245, 246, 250, slashAlpha); SDL_RenderFillRect(renderer, &bladeSlice);
}
SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
if (!isPrisonDoorBroken && currentRoom == 0 && (player.x + Player::SIZE >= prisonDoorRect.x - 20)) {
SDL_Rect b = { (int)plX + 14, (int)plY - 42, 36, 26 }, t1 = { (int)plX + 22, (int)plY - 36, 18, 4 }, t2 = { (int)plX + 22, (int)plY - 31, 14, 4 }, t3 = { (int)plX + 22, (int)plY - 26, 18, 4 }, t4 = { (int)plX + 22, (int)plY - 36, 4, 14 };
SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); SDL_RenderFillRect(renderer, &b);
SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255); SDL_RenderFillRect(renderer, &t1); SDL_RenderFillRect(renderer, &t2); SDL_RenderFillRect(renderer, &t3); SDL_RenderFillRect(renderer, &t4);
}

this->RenderHUD();
}
