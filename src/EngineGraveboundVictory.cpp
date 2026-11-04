#include "Engine.h"

void Engine::CompleteGraveboundVictory() {
    if (graveboundDefeated) return;
    // Completion and currency are serialized in the same save-file replacement.
    graveboundDefeated = true;
    RefreshWorldConnections();
    graveboundIntroSeen = true;
    graveyardArenaTriggered = true;
    graveyardArenaFocusActive = false;
    camera.ClearFocus();
    camera.SetShake(0.0f);
    graveboundCombat.bolts.clear();
    graveboundCombat.boneTargets.clear();
    AwardAsh(GraveboundCombatState::VICTORY_REWARD);
    ShowActionFeedback("VICTORY - 100 ASH");
    polish.messageTimer = 3.0f;
    SaveGame();
}


