// aTeare keybinds
// Developer: aTeare
// Target: Geometry Dash 2.2091, Geode 6.1.0, Android arm64-v8a
//
// Adds extra rebindable keys (jump, platformer movement, a few editor actions)
// using Geode's own keybind settings. The keys appear in the mod's settings
// and, with Geode 6, in the game's keybinds screen as well.

#include <Geode/Geode.hpp>
#include <Geode/loader/GameEvent.hpp>
#include <Geode/loader/SettingV3.hpp>

#include <array>

using namespace geode::prelude;

// ---------------------------------------------------------------------------
// ATEARE_TRY(object, "name", expression using `self`)
//
// Runs the expression only if it compiles against the GD bindings you build
// with. If a function signature differs, the mod still builds and just logs a
// warning when that action is used (instead of failing the whole build).
// ---------------------------------------------------------------------------
#define ATEARE_TRY(obj, what, ...)                                                     \
    [&](auto* self) {                                                                  \
        if constexpr (requires { __VA_ARGS__; }) {                                     \
            __VA_ARGS__;                                                               \
            return true;                                                               \
        } else {                                                                       \
            log::warn("aTeare keybinds: '{}' is not available in these bindings", what); \
            return false;                                                              \
        }                                                                              \
    }(obj)

namespace {
    // PlayerButton values used by GD: 1 = jump, 2 = left, 3 = right
    constexpr int BTN_JUMP = 1;
    constexpr int BTN_LEFT = 2;
    constexpr int BTN_RIGHT = 3;

    // The layer that currently receives gameplay input:
    // PlayLayer in a level, or LevelEditorLayer while playtesting.
    GJBaseGameLayer* activeGameLayer() {
        auto layer = GJBaseGameLayer::get();
        if (!layer) return nullptr;

        if (auto editor = typeinfo_cast<LevelEditorLayer*>(layer)) {
            // In the editor only react while a playtest is running
            // (playback mode 0 = not playing).
            bool playing = [&](auto* e) -> bool {
                if constexpr (requires { static_cast<int>(e->m_playbackMode); }) {
                    return static_cast<int>(e->m_playbackMode) != 0;
                } else {
                    return true;
                }
            }(editor);
            if (!playing) return nullptr;
        }
        return layer;
    }

    bool pauseMenuOpen() {
        auto scene = CCDirector::sharedDirector()->getRunningScene();
        if (!scene || !scene->getChildren()) return false;
        for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
            if (typeinfo_cast<PauseLayer*>(child)) return true;
        }
        return false;
    }

    void sendButton(GJBaseGameLayer* layer, bool down, int button, bool player1) {
        [&](auto* self) {
            if constexpr (requires { self->handleButton(down, button, player1); }) {
                self->handleButton(down, button, player1);
            } else if constexpr (requires { self->queueButton(button, down, !player1); }) {
                self->queueButton(button, down, !player1);
            } else {
                log::error("aTeare keybinds: no handleButton/queueButton in these bindings");
            }
        }(layer);
    }

    void gameButton(int button, bool player1, bool down, bool repeat) {
        if (repeat) return;

        auto layer = activeGameLayer();
        if (!layer) return;

        // Don't start a jump while the pause menu is open.
        // Releases are always sent so a button can never get stuck.
        if (down && pauseMenuOpen()) return;

        sendButton(layer, down, button, player1);
    }
}

$on_game(Loaded) {
    // ---- Gameplay -------------------------------------------------------
    struct GameBind {
        char const* key;
        int button;
        bool player1;
    };

    for (auto const& bind : std::array<GameBind, 6>{{
        {"jump-p1", BTN_JUMP, true},
        {"jump-p2", BTN_JUMP, false},
        {"left-p1", BTN_LEFT, true},
        {"right-p1", BTN_RIGHT, true},
        {"left-p2", BTN_LEFT, false},
        {"right-p2", BTN_RIGHT, false},
    }}) {
        listenForKeybindSettingPresses(bind.key, [bind](Keybind const&, bool down, bool repeat, double) {
            gameButton(bind.button, bind.player1, down, repeat);
        });
    }

    // ---- Editor ---------------------------------------------------------
    auto editorBind = [](char const* key, char const* what, auto action) {
        listenForKeybindSettingPresses(key, [what, action](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) return;
            auto editor = LevelEditorLayer::get();
            if (!editor || !editor->m_editorUI) return;
            action(editor->m_editorUI, what);
        });
    };

    editorBind("editor-playtest", "playtest", [](auto* ui, char const* what) {
        ATEARE_TRY(ui, what, self->onPlaytest(nullptr));
    });
    editorBind("editor-undo", "undo", [](auto* ui, char const* what) {
        ATEARE_TRY(ui, what, self->undoLastAction(nullptr));
    });
    editorBind("editor-redo", "redo", [](auto* ui, char const* what) {
        ATEARE_TRY(ui, what, self->redoLastAction(nullptr));
    });
    editorBind("editor-copy", "copy", [](auto* ui, char const* what) {
        ATEARE_TRY(ui, what, self->onCopy(nullptr));
    });
    editorBind("editor-paste", "paste", [](auto* ui, char const* what) {
        ATEARE_TRY(ui, what, self->onPaste(nullptr));
    });
    editorBind("editor-duplicate", "duplicate", [](auto* ui, char const* what) {
        ATEARE_TRY(ui, what, self->onDuplicate(nullptr));
    });
    editorBind("editor-delete", "delete", [](auto* ui, char const* what) {
        ATEARE_TRY(ui, what, self->onDeleteSelected(nullptr));
    });

    log::info("aTeare keybinds loaded");
}
