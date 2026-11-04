#include "Engine.h"
#include "Font.h"
#include <cmath>
#include <string>
#include <algorithm>

void DrawPixelString(SDL_Renderer* ren, const char* text, int x, int y, int size);

void Engine::RenderHUD() {
    // 1. ANCIENT MYTHIC CHECKPOINT REST SYSTEM
    if (room.hasShrine) {
        const int sX =
            static_cast<int>(shrineHitbox.x - camera.GetX());
        const int sY = shrineHitbox.y;

        // The altar and flame are now rendered in the lit world pass.

        const float distanceX = std::abs(
            player.x + Player::SIZE / 2.0f -
            (shrineHitbox.x + shrineHitbox.w / 2.0f)
        );
        const float feetDistance = std::abs(
            player.y + Player::SIZE -
            (shrineHitbox.y + shrineHitbox.h)
        );

        if (shrineState.resting) {
            DrawPixelString(renderer, "RESTING", sX - 40, sY - 55, 10);

            SDL_Rect back = {sX - 40, sY - 28, 120, 6};
            const float progress =
                1.0f - shrineState.remaining / ShrineState::REST_DURATION;
            SDL_Rect fill = {
                sX - 40, sY - 28,
                static_cast<int>(120.0f * progress), 6
            };

            SDL_SetRenderDrawColor(renderer, 48, 40, 59, 255);
            SDL_RenderFillRect(renderer, &back);
            SDL_SetRenderDrawColor(renderer, 244, 181, 91, 255);
            SDL_RenderFillRect(renderer, &fill);
        } else if (shrineState.noticeTimer > 0.0f) {
            DrawPixelString(renderer, "RESTORED", sX - 55, sY - 40, 10);
        } else if (distanceX < 110.0f && feetDistance < 30.0f) {
            DrawPixelString(renderer, "R SHRINE", sX - 55, sY - 40, 10);
        }
    }

    // Corridor navigation is communicated by the layout, not a floor overlay.

    // =================================================================
    // FIXED CHRONO SYNCHRONIZED TITLE FADING OVERLAYS
    // =================================================================
    if (areaTitleCardTimer > 0.0f) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        
        Uint8 alphaText = 255;
        if (areaTitleCardTimer < 1.0f) {
            alphaText = static_cast<Uint8>(areaTitleCardTimer * 255.0f);
        }

        // FIX: The dark banner backing mask now scales its opacity perfectly along with the text!
        SDL_Rect cinBar = { 0, 300, 1280, 60 };
        SDL_SetRenderDrawColor(renderer, 10, 10, 14, static_cast<Uint8>(alphaText * 0.75f));
        SDL_RenderFillRect(renderer, &cinBar);

        SDL_SetRenderDrawColor(renderer, 236, 240, 241, alphaText);
        DrawPixelString(renderer, currentAreaName, 460, 318, 14);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    // POLISH_A: maximum capacity stays visible after taking damage.
    SDL_Rect soulBack={25,25,50,50};
    const float soulRatio=std::clamp(player.soulEnergy/Player::MAX_SOUL,0.0f,1.0f);
    const int soulHeight=static_cast<int>(50*soulRatio);
    SDL_Rect soulFill={25,75-soulHeight,50,soulHeight};
    SDL_SetRenderDrawColor(renderer,35,36,47,255);
    SDL_RenderFillRect(renderer,&soulBack);
    SDL_SetRenderDrawColor(renderer,205,205,235,255);
    SDL_RenderFillRect(renderer,&soulFill);
    SDL_SetRenderDrawColor(renderer,polish.soulPulse>0.0f?240:105,
        polish.soulPulse>0.0f?105:95,polish.soulPulse>0.0f?105:134,255);
    SDL_RenderDrawRect(renderer,&soulBack);
    DrawPixelString(renderer,"SOUL",25,83,6);

    for(int m=0;m<player.maxHealth;++m) {
        const int x=95+m*26, y=32;
        SDL_Rect pip={x,y,18,22};
        if(m<player.health) {
            SDL_SetRenderDrawColor(renderer,236,240,241,255);
            SDL_RenderFillRect(renderer,&pip);
            SDL_Rect eyeA={x+3,y+6,4,6},eyeB={x+11,y+6,4,6};
            SDL_SetRenderDrawColor(renderer,14,15,22,255);
            SDL_RenderFillRect(renderer,&eyeA);
            SDL_RenderFillRect(renderer,&eyeB);
        } else {
            SDL_SetRenderDrawColor(renderer,45,38,54,255);
            SDL_RenderFillRect(renderer,&pip);
            SDL_SetRenderDrawColor(renderer,99,78,109,255);
            SDL_RenderDrawRect(renderer,&pip);
        }
    }
    const std::string healthText="HEALTH "+std::to_string(player.health)+
        " / "+std::to_string(player.maxHealth);
    DrawPixelString(renderer,healthText.c_str(),95,64,6);
    DrawPixelString(renderer,"STAMINA",95,85,6);
    SDL_Rect staminaBack={95,102,200,10};
    SDL_Rect staminaFill={95,102,
        static_cast<int>(200*std::clamp(player.stamina/Player::MAX_STAMINA,0.0f,1.0f)),10};
    SDL_SetRenderDrawColor(renderer,43,43,56,255);
    SDL_RenderFillRect(renderer,&staminaBack);
    if(polish.staminaPulse>0.0f) SDL_SetRenderDrawColor(renderer,234,111,87,255);
    else SDL_SetRenderDrawColor(renderer,58,195,120,255);
    SDL_RenderFillRect(renderer,&staminaFill);
    SDL_SetRenderDrawColor(renderer,polish.staminaPulse>0.0f?240:78,
        polish.staminaPulse>0.0f?105:81,polish.staminaPulse>0.0f?87:99,255);
    SDL_RenderDrawRect(renderer,&staminaBack);
    {
        const float ready=player.attackCooldownRemaining<=0?1.0f:std::clamp(1.0f-player.attackCooldownRemaining/std::max(.01f,player.attackCooldownDuration),0.0f,1.0f);
        SDL_Rect back={95,116,200,4},fill={95,116,static_cast<int>(200*ready),4};
        SDL_SetRenderDrawColor(renderer,43,43,56,255);SDL_RenderFillRect(renderer,&back);
        SDL_SetRenderDrawColor(renderer,ready>=1?139:187,ready>=1?159:141,ready>=1?147:83,255);SDL_RenderFillRect(renderer,&fill);
        DrawPixelString(renderer,ready>=1?"E READY":"RECOVERING",305,113,3);
    }
    if(polish.playerFlash>0.0f) {
        SDL_Rect damageOutline={89,26,player.maxHealth*26+7,34};
        SDL_SetRenderDrawColor(renderer,221,112,101,255);
        SDL_RenderDrawRect(renderer,&damageOutline);
    }
    if(polish.messageTimer>0.0f && !shrineState.menuOpen &&
       frontend.mode==FrontendMode::PLAYING) {
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
        SDL_Rect messageBack={20,128,480,32};
        SDL_SetRenderDrawColor(renderer,11,9,20,210);
        SDL_RenderFillRect(renderer,&messageBack);
        SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
        DrawPixelString(renderer,polish.message.c_str(),30,138,9);
    }

    const std::string ashText = "ASH " + std::to_string(progression.ash);
    DrawPixelString(renderer, ashText.c_str(), 1030, 35, 12);
    if (progression.rewardNoticeTimer > 0.0f) {
        const std::string rewardText = "+" +
            std::to_string(progression.rewardNoticeAmount) + " ASH";
        DrawPixelString(renderer, rewardText.c_str(), 1030, 68, 9);
    }
    RenderShrineMenu();
    RenderGraveboundIntroUI();
    RenderGraveyardSignUI();
    RenderGravekeeperUI();
    RenderTownResidentsUI();
    RenderWorldSkeletonUI();
    RenderHouseUI();
    RenderCathedralKnightUI();
    RenderInventory();
    RenderFrontendOverlay();
    SDL_RenderPresent(renderer);
}













