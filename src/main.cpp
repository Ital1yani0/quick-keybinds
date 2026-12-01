#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>

using namespace geode::prelude;

// Rebinding UI comes from Geode itself: every "keybind" setting in mod.json
// shows up in the mod's settings and in Geode's keybinds popup, grouped by
// its "category". This file only maps each setting key to what it does.

struct BindAction {
    char const* settingKey;
    void (*run)();
};

// ---- Jump ------------------------------------------------------------------
// Jump needs press AND release, because holding the key must hold the jump
// button (orbs, ship, ufo, etc.), so it isn't part of the ACTIONS table below.

static constexpr int BUTTON_JUMP = 1; // PlayerButton::Jump

static void sendJump(bool down) {
    auto pl = PlayLayer::get();
    if (!pl) return;
    // ignore new presses while the pause menu is open, but always let release through
    if (down && CCScene::get()->getChildByType<PauseLayer>(0)) return;
    pl->handleButton(down, BUTTON_JUMP, true);
}

// ---- Gameplay --------------------------------------------------------------

static void restartLevel() {
    if (auto pl = PlayLayer::get()) pl->resetLevel();
}

static void pauseLevel() {
    auto pl = PlayLayer::get();
    if (!pl) return;
    // don't stack a second pause menu on top of an open one
    if (CCScene::get()->getChildByType<PauseLayer>(0)) return;
    pl->pauseGame(true);
}

static void togglePractice() {
    if (auto pl = PlayLayer::get()) pl->togglePracticeMode(!pl->m_isPracticeMode);
}

static void placeCheckpoint() {
    if (auto pl = PlayLayer::get(); pl && pl->m_isPracticeMode) pl->createCheckpoint();
}

static void removeCheckpoint() {
    auto pl = PlayLayer::get();
    if (!pl || !pl->m_isPracticeMode) return;
    if (pl->m_checkpointArray && pl->m_checkpointArray->count() > 0) {
        pl->removeCheckpoint(false);
    }
}

// ---- Editor ----------------------------------------------------------------

static void togglePlaytest() {
    auto ui = EditorUI::get();
    if (!ui) return;
    if (ui->m_editorLayer->m_playbackMode == PlaybackMode::Playing) {
        ui->onStopPlaytest(nullptr);
    } else {
        ui->onPlaytest(nullptr);
    }
}

static void editorDeselectAll() {
    if (auto ui = EditorUI::get()) ui->deselectAll();
}

static void editorUndo() {
    if (auto ui = EditorUI::get()) ui->undoLastAction(nullptr);
}

static void editorRedo() {
    if (auto ui = EditorUI::get()) ui->redoLastAction(nullptr);
}

// ---- Registration ----------------------------------------------------------
// To add an action: write a function above, add a "keybind" setting to
// mod.json, and add one line here.

static constexpr BindAction ACTIONS[] = {
    {"restart-level",     &restartLevel},
    {"pause-level",       &pauseLevel},
    {"toggle-practice",   &togglePractice},
    {"place-checkpoint",  &placeCheckpoint},
    {"remove-checkpoint", &removeCheckpoint},
    {"toggle-playtest",   &togglePlaytest},
    {"deselect-all",      &editorDeselectAll},
    {"editor-undo",       &editorUndo},
    {"editor-redo",       &editorRedo},
};

$on_game(Loaded) {
    listenForKeybindSettingPresses(
        "jump",
        [](Keybind const&, bool down, bool repeat, double) {
            if (!repeat) sendJump(down);
        },
        Mod::get()
    );

    for (auto const& action : ACTIONS) {
        listenForKeybindSettingPresses(
            action.settingKey,
            [run = action.run](Keybind const&, bool down, bool repeat, double) {
                // fire once per press, ignore key repeat and release
                if (down && !repeat) run();
            },
            Mod::get()
        );
    }
}
