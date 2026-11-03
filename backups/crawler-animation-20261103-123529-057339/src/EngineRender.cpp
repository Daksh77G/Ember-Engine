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
    SDL_SetRenderDrawColor(renderer, room.background.r, room.background.g, room.background.b, 255); 
    SDL_RenderClear(renderer);

    // OUTDOOR_SCENERY_V1
    if (room.outdoors) {
        // Muted daylight sky. Leave foreground platforms to their normal pass.
        for (int y = 0; y < 720; y += 4) {
            const float t = static_cast<float>(y) / 720.0f;
            SDL_SetRenderDrawColor(renderer,
                static_cast<Uint8>(48 + 52 * t),
                static_cast<Uint8>(65 + 53 * t),
                static_cast<Uint8>(83 + 47 * t), 255);
            SDL_Rect band = {0, y, 1280, 4};
            SDL_RenderFillRect(renderer, &band);
        }

        // Pale sun, distant enough to move only slightly with the camera.
        const int sunX = 1010 - static_cast<int>(camera.GetX() * 0.04f);
        const int sunY = 112;
        const int radius = 34;
        SDL_SetRenderDrawColor(renderer, 191, 181, 155, 255);
        for (int y = -radius; y <= radius; ++y) {
            const int half = static_cast<int>(std::sqrt(
                static_cast<float>(radius * radius - y * y)));
            SDL_RenderDrawLine(renderer, sunX - half, sunY + y,
                              sunX + half, sunY + y);
        }

        // Three continuous hill layers with different parallax speeds.
        for (int layer = 0; layer < 3; ++layer) {
            const float speed = 0.08f + layer * 0.07f;
            const int baseY = 385 + layer * 68;
            SDL_SetRenderDrawColor(renderer,
                static_cast<Uint8>(66 - layer * 10),
                static_cast<Uint8>(84 - layer * 9),
                static_cast<Uint8>(93 - layer * 10), 255);
            for (int x = 0; x < 1280; x += 8) {
                const float worldX = x + camera.GetX() * speed;
                const int top = baseY + static_cast<int>(
                    std::sin(worldX * 0.005f + layer * 1.9f) * 43.0f +
                    std::sin(worldX * 0.011f + layer) * 18.0f);
                SDL_Rect hill = {x, top, 8, 720 - top};
                SDL_RenderFillRect(renderer, &hill);
            }
        }

        // Distant conifers, behind the playable ground and actors.
        const float treeOffset = camera.GetX() * 0.35f;
        for (int i = 0; i < 20; ++i) {
            const int x = i * 270 - static_cast<int>(treeOffset) - 90;
            if (x < -120 || x > 1400) continue;
            const int height = 130 + (i % 3) * 28;
            const int top = 620 - height;
            SDL_SetRenderDrawColor(renderer, 31, 49, 51, 255);
            SDL_Rect trunk = {x - 5, top + 35, 10, height - 35};
            SDL_RenderFillRect(renderer, &trunk);
            for (int tier = 0; tier < 3; ++tier) {
                const int tip = top + tier * 31;
                const int halfWidth = 25 + tier * 13;
                for (int y = 0; y < 66; y += 3) {
                    const int half = halfWidth * y / 66;
                    SDL_Rect branch = {x - half, tip + y, half * 2 + 1, 3};
                    SDL_RenderFillRect(renderer, &branch);
                }
            }
        }
    }

    // ASHEN_LIGHTING_V1
    // Layered radial glow; ordinary SDL blending, no shaders required.
    auto drawGlow = [&](int cx, int cy, int radius,
                        Uint8 red, Uint8 green, Uint8 blue,
                        float strength) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);

        for (int layer = 0; layer < 8; ++layer) {
            const int r = radius * (8 - layer) / 8;
            const Uint8 alpha =
                static_cast<Uint8>(strength * (2.0f + layer * 0.7f));
            SDL_SetRenderDrawColor(renderer, red, green, blue, alpha);

            for (int y = -r; y < r; y += 4) {
                const int sampleY = y + 2;
                const int squared = r * r - sampleY * sampleY;
                if (squared <= 0) continue;

                const int halfWidth =
                    static_cast<int>(std::sqrt(static_cast<float>(squared)));
                SDL_Rect band = {
                    cx - halfWidth, cy + y, halfWidth * 2, 4
                };
                SDL_RenderFillRect(renderer, &band);
            }
        }

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    };

    const float parallaxOffsetX = camera.GetX() * 0.3f;

    if (!room.outdoors) {
    for (int i = 0; i < 15; ++i) {
        const int pX = i * 240 - static_cast<int>(parallaxOffsetX);
        if (pX < -220 || pX > 1500) continue;

        // Distant columns: lit face, dark side, restrained edge highlight.
        SDL_Rect body = {pX, -50, 45, 770};
        SDL_Rect side = {pX + 34, -50, 11, 770};
        SDL_Rect edge = {pX + 2, -50, 3, 770};

        SDL_SetRenderDrawColor(renderer, 45, 40, 59, 255);
        SDL_RenderFillRect(renderer, &body);
        SDL_SetRenderDrawColor(renderer, 37, 33, 49, 255);
        SDL_RenderFillRect(renderer, &side);
        SDL_SetRenderDrawColor(renderer, 53, 46, 67, 255);
        SDL_RenderFillRect(renderer, &edge);

        const int lantY = 180 + (i % 2) * 60;
        SDL_Rect hanger = {pX + 45, lantY, 14, 4};
        SDL_Rect cap = {pX + 53, lantY + 4, 10, 4};
        SDL_Rect glass = {pX + 55, lantY + 8, 6, 10};

        SDL_SetRenderDrawColor(renderer, 65, 58, 66, 255);
        SDL_RenderFillRect(renderer, &hanger);
        SDL_RenderFillRect(renderer, &cap);

        SDL_SetRenderDrawColor(renderer, 255, 181, 83, 255);
        SDL_RenderFillRect(renderer, &glass);
    }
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
    // Visual textures only: room.platforms remains unchanged.
    for (const SDL_Rect& platform : room.platforms) {
        // Tall rectangles are collision-only, not background pillars.
        // Keep their physics, but do not paint them over the floor.
        if (platform.h > platform.w) continue;

        SDL_Rect screenRect = {
            static_cast<int>(platform.x - camera.GetX()),
            platform.y,
            platform.w,
            platform.h
        };

        // Preserve a solid backing and the existing wall/barrier appearance.
        SDL_SetRenderDrawColor(renderer, 36, 43, 54, 255);
        SDL_RenderFillRect(renderer, &screenRect);

        const bool horizontalSurface = platform.w > platform.h;
        const bool atlasReady =
            stoneTilesTexture.IsLoaded() &&
            stoneTilesTexture.GetWidth() == 600 &&
            stoneTilesTexture.GetHeight() == 310;

        if (horizontalSurface && atlasReady) {
            // Interior of the second stone slab in the top row.
            // A conservative crop avoids the outer atlas margins.
            const SDL_Rect stoneSource = {124, 26, 64, 64};
            const int tileSize = 64;

            for (int y = 0; y < platform.h; y += tileSize) {
                for (int x = 0; x < platform.w; x += tileSize) {
                    const int remainingW = platform.w - x;
                    const int remainingH = platform.h - y;
                    const int drawW =
                        remainingW < tileSize ? remainingW : tileSize;
                    const int drawH =
                        remainingH < tileSize ? remainingH : tileSize;

                    SDL_Rect source = {
                        stoneSource.x, stoneSource.y, drawW, drawH
                    };
                    SDL_Rect destination = {
                        screenRect.x + x,
                        screenRect.y + y,
                        drawW,
                        drawH
                    };

                    // Skip tiles outside the logical screen.
                    if (destination.x >= 1280 ||
                        destination.x + destination.w <= 0 ||
                        destination.y >= 720 ||
                        destination.y + destination.h <= 0) {
                        continue;
                    }

                    stoneTilesTexture.Render(
                        renderer, destination, &source
                    );
                }
            }
        }

        SDL_Rect topEdge = {
            screenRect.x, screenRect.y, screenRect.w, 3
        };
        SDL_SetRenderDrawColor(renderer, 95, 83, 115, 255);
        SDL_RenderFillRect(renderer, &topEdge);
    }

    // Decorative ledge layer. Collision geometry stays unchanged.
    if (platformPiecesTexture.IsLoaded() &&
        platformPiecesTexture.GetWidth() == 800 &&
        platformPiecesTexture.GetHeight() == 400) {
        // First long ledge: stone cap plus hanging rubble.
        const SDL_Rect ledgeSource = {15, 33, 280, 74};

        for (const SDL_Rect& platform : room.platforms) {
            if (platform.w <= platform.h) continue;

            const int screenX =
                static_cast<int>(platform.x - camera.GetX());

            for (int offset = 0; offset < platform.w;
                 offset += ledgeSource.w) {
                const int remaining = platform.w - offset;
                const int drawWidth =
                    remaining < ledgeSource.w
                    ? remaining : ledgeSource.w;

                SDL_Rect source = ledgeSource;
                source.w = drawWidth;

                SDL_Rect destination = {
                    screenX + offset,
                    platform.y,
                    drawWidth,
                    ledgeSource.h
                };

                if (destination.x >= 1280 ||
                    destination.x + destination.w <= 0) {
                    continue;
                }

                platformPiecesTexture.Render(
                    renderer, destination, &source
                );
            }
        }
    }

    // Separate jail architecture from collision debug geometry.
    if (currentRoom == 0) {
        const int supportX =
            static_cast<int>(700.0f - camera.GetX());
        const int supportHeight =
            isPrisonDoorBroken ? 260 : prisonDoorRect.y;

        SDL_Rect support = {supportX, 0, 40, supportHeight};
        SDL_SetRenderDrawColor(renderer, 57, 48, 72, 255);
        SDL_RenderFillRect(renderer, &support);

        if (stoneTilesTexture.IsLoaded() &&
            stoneTilesTexture.GetWidth() == 600 &&
            stoneTilesTexture.GetHeight() == 310) {
            for (int y = 0; y < supportHeight; y += 64) {
                const int remaining = supportHeight - y;
                const int h = remaining < 64 ? remaining : 64;
                SDL_Rect source = {124, 26, 40, h};
                SDL_Rect destination = {supportX, y, 40, h};
                stoneTilesTexture.Render(renderer, destination, &source);
            }
        }

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

        SDL_Rect darkSide = {supportX + 29, 0, 11, supportHeight};
        SDL_SetRenderDrawColor(renderer, 12, 10, 22, 110);
        SDL_RenderFillRect(renderer, &darkSide);

        SDL_Rect litEdge = {supportX + 1, 0, 3, supportHeight};
        SDL_SetRenderDrawColor(renderer, 181, 151, 211, 65);
        SDL_RenderFillRect(renderer, &litEdge);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

        SDL_Rect capital = {
            supportX - 4, supportHeight - 12, 48, 12
        };
        SDL_Rect capitalEdge = {
            supportX - 4, supportHeight - 12, 48, 3
        };
        SDL_SetRenderDrawColor(renderer, 71, 59, 87, 255);
        SDL_RenderFillRect(renderer, &capital);
        SDL_SetRenderDrawColor(renderer, 114, 94, 137, 255);
        SDL_RenderFillRect(renderer, &capitalEdge);
    }

    // A little moss on outdoor ruins; purely visual.
    if (room.outdoors) {
        for (const SDL_Rect& platform : room.platforms) {
            if (platform.w <= platform.h) continue;
            const int x = static_cast<int>(platform.x - camera.GetX());
            SDL_Rect moss = {x, platform.y, platform.w, 3};
            SDL_SetRenderDrawColor(renderer, 104, 124, 83, 255);
            SDL_RenderFillRect(renderer, &moss);
            SDL_SetRenderDrawColor(renderer, 76, 98, 65, 255);
            for (int offset = 16; offset < platform.w; offset += 43) {
                const int screenX = x + offset;
                if (screenX < -10 || screenX > 1290) continue;
                SDL_Rect tuft = {screenX, platform.y - 4, 3, 6};
                SDL_RenderFillRect(renderer, &tuft);
            }
        }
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

        const EnemyAttackPhase phase = enemy->GetAttackPhase();
        if (phase == EnemyAttackPhase::WINDUP ||
            phase == EnemyAttackPhase::ACTIVE) {
            SDL_Rect strike = enemy->GetAttackHitbox();
            strike.x = static_cast<int>(strike.x - camera.GetX());
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
            if (phase == EnemyAttackPhase::WINDUP) {
                // Amber range preview: warning only, not a damaging hitbox yet.
                SDL_SetRenderDrawColor(renderer, 240, 167, 58, 36);
                SDL_RenderFillRect(renderer, &strike);
                SDL_SetRenderDrawColor(renderer, 250, 184, 76, 170);
                SDL_RenderDrawRect(renderer, &strike);
                SDL_Rect warning = {
                    static_cast<int>(oX) + oW / 2 - 3,
                    static_cast<int>(oY) - 19, 6, 10
                };
                SDL_Rect warningDot = {
                    warning.x, warning.y + 13, 6, 4
                };
                SDL_SetRenderDrawColor(renderer, 255, 202, 93, 255);
                SDL_RenderFillRect(renderer, &warning);
                SDL_RenderFillRect(renderer, &warningDot);
            } else {
                SDL_SetRenderDrawColor(renderer, 255, 191, 130, 165);
                SDL_RenderFillRect(renderer, &strike);
                SDL_SetRenderDrawColor(renderer, 255, 240, 211, 245);
                SDL_RenderDrawRect(renderer, &strike);
                const int slashX = eDir == 1
                    ? strike.x + strike.w - 8 : strike.x + 8;
                SDL_RenderDrawLine(renderer, slashX, strike.y,
                    slashX - eDir * 18, strike.y + strike.h);
            }
            SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
        } else if (phase == EnemyAttackPhase::RECOVERY) {
            SDL_Rect tired = {
                static_cast<int>(oX) + 12, static_cast<int>(oY) + 4,
                oW - 24, 4
            };
            SDL_SetRenderDrawColor(renderer, 74, 62, 78, 255);
            SDL_RenderFillRect(renderer, &tired);
        }

        if (enemy->GetCurrentHP() < 3) {
            SDL_Rect hpBg = { (int)oX + 4, (int)oY - 14, oW - 8, 6 };
            SDL_Rect hpFg = { (int)oX + 4, (int)oY - 14, (int)((oW - 8) * ((float)enemy->GetCurrentHP() / 3.0f)), 6 };
            SDL_SetRenderDrawColor(renderer, 44, 53, 64, 255); SDL_RenderFillRect(renderer, &hpBg);
            SDL_SetRenderDrawColor(renderer, 192, 57, 43, 255); SDL_RenderFillRect(renderer, &hpFg);
        }
    }

    for (auto& p : particles) { float origPX = p.x; p.x -= camera.GetX(); p.Render(renderer); p.x = origPX; }

    // Soft contact shadow, drawn behind the player.
    if (player.isGrounded) {
        const int footX = static_cast<int>(
            player.x - camera.GetX() + Player::SIZE / 2
        );
        const int footY = static_cast<int>(player.y + Player::SIZE);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        for (int layer = 0; layer < 4; ++layer) {
            SDL_Rect shadow = {
                footX - 25 + layer * 4,
                footY - 1 + layer,
                50 - layer * 8,
                6 - layer
            };
            SDL_SetRenderDrawColor(renderer, 9, 7, 17, 20);
            SDL_RenderFillRect(renderer, &shadow);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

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

    // Floor depth shading; do not darken the sky/background.
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (const SDL_Rect& platform : room.platforms) {
        if (platform.w <= platform.h) continue;

        const int screenX =
            static_cast<int>(platform.x - camera.GetX());
        const int depth = platform.h > 74 ? platform.h : 74;

        for (int y = 20; y < depth; y += 4) {
            const float fade =
                static_cast<float>(y - 20) / static_cast<float>(depth - 20);
            const int remaining = depth - y;
            SDL_Rect shade = {
                screenX, platform.y + y, platform.w,
                remaining < 4 ? remaining : 4
            };
            SDL_SetRenderDrawColor(
                renderer, 13, 9, 25,
                static_cast<Uint8>(fade * 65.0f)
            );
            SDL_RenderFillRect(renderer, &shade);
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    // Animated lantern light over the world, but below the HUD.
    if (!room.outdoors) {
    for (int i = 0; i < 15; ++i) {
        const int lampX =
            i * 240 - static_cast<int>(parallaxOffsetX) + 58;
        const int lampY = 180 + (i % 2) * 60 + 13;

        if (lampX < -180 || lampX > 1460) continue;

        const float phase = shrineGlowTimer + i * 1.73f;
        const float flicker =
            0.84f +
            0.10f * std::sin(phase * 2.1f) +
            0.06f * std::sin(phase * 5.7f);

        drawGlow(lampX, lampY, 155, 255, 139, 54, flicker);
        drawGlow(lampX, lampY, 38, 255, 190, 94, flicker * 0.8f);
    }
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

this->RenderHUD();
}


