#include "../Hacks.hpp"

#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelTools.hpp>
#include <Geode/modify/MoreSearchLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/SongSelectNode.hpp>

using namespace geode::prelude;

// Creator hacks: copying, verifying, the editor itself.

// ---- Copy hack: any online level can be copied ----
class $modify(FBCopyLevelInfo, LevelInfoLayer) {
    struct Fields {
        int password = 0;
    };
    bool init(GJGameLevel* level, bool challenge) {
        if (level) {
            m_fields->password = level->m_password;
            if (hacks::copyHack) level->m_password = 1;
        }
        return LevelInfoLayer::init(level, challenge);
    }
    void onBack(CCObject* sender) {
        if (m_level) m_level->m_password = m_fields->password;
        LevelInfoLayer::onBack(sender);
    }
    void confirmClone(CCObject* sender) {
        if (m_level) m_level->m_password = m_fields->password;
        LevelInfoLayer::confirmClone(sender);
    }
};

class $modify(FBCreatorEditLevel, EditLevelLayer) {
    // ---- Verify hack: upload without verifying ----
    bool init(GJGameLevel* level) {
        if (hacks::verifyHack && level) level->m_isVerified = true;
        return EditLevelLayer::init(level);
    }
    // ---- No (C) mark on uploads ----
    void onShare(CCObject* sender) {
        if (hacks::noCopyMark && m_level) m_level->m_originalLevel = 0;
        EditLevelLayer::onShare(sender);
    }
};

// ---- Level edit: open any level in the editor from the pause menu ----
class $modify(FBCreatorPause, PauseLayer) {
    void customSetup() {
        auto* pl = PlayLayer::get();
        if (!hacks::levelEdit || !pl || !pl->m_level) return PauseLayer::customSetup();
        auto type = pl->m_level->m_levelType;
        pl->m_level->m_levelType = GJLevelType::Editor;
        PauseLayer::customSetup();
        pl->m_level->m_levelType = type;
    }
    void onEdit(CCObject* sender) {
        auto* pl = PlayLayer::get();
        if (!hacks::levelEdit || !pl || !pl->m_level) return PauseLayer::onEdit(sender);
        auto type = pl->m_level->m_levelType;
        pl->m_level->m_levelType = GJLevelType::Editor;
        PauseLayer::onEdit(sender);
        pl->m_level->m_levelType = type;
    }
};

class $modify(FBCreatorLevelTools, LevelTools) {
    static bool verifyLevelIntegrity(std::string levelString, int levelID) {
        if (LevelTools::verifyLevelIntegrity(levelString, levelID)) return true;
        return hacks::levelEdit;
    }
};

namespace {
    std::vector<Ref<GameObject>> s_hiddenTriggers;

    bool isSpeedPortal(int id) {
        return id == 200 || id == 201 || id == 202 || id == 203 || id == 1334;
    }
}

class $modify(FBCreatorEditorUI, EditorUI) {
    struct Fields {
        bool hidden = false;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        this->schedule(schedule_selector(FBCreatorEditorUI::updateHideUi));
        return true;
    }

    // ---- Hide editor UI ----
    void updateHideUi(float) {
        if (m_fields->hidden == hacks::hideEditorUi) return;
        m_fields->hidden = hacks::hideEditorUi;
        this->setVisible(!hacks::hideEditorUi);
    }

    // ---- Free scroll: no limits on where the camera can go ----
    void constrainGameLayerPosition(float x, float y) {
        if (hacks::freeScroll) return;
        EditorUI::constrainGameLayerPosition(x, y);
    }

    // ---- Custom object bypass: no 1000-object limit on saved objects ----
    void onNewCustomItem(CCObject* sender) {
        if (!hacks::customObjectBypass) return EditorUI::onNewCustomItem(sender);
        CCArray* objects = m_selectedObjects;
        if (!objects || objects->count() == 0) {
            if (!m_selectedObject) return;
            objects = CCArray::create();
            objects->addObject(m_selectedObject);
        }
        GameManager::get()->addNewCustomObject(this->copyObjects(objects, false, false));
        m_selectedObjectIndex = 0;
        this->reloadCustomItems();
    }

    // ---- Hide triggers while playtesting ----
    void onPlaytest(CCObject* sender) {
        EditorUI::onPlaytest(sender);
        s_hiddenTriggers.clear();
        if (!hacks::hideTriggers || !m_editorLayer || !m_editorLayer->m_objects) return;
        for (auto* object : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (object->m_objectType == GameObjectType::Modifier && !isSpeedPortal(object->m_objectID) && object->m_objectID != 2063) {
                s_hiddenTriggers.push_back(object);
            }
        }
    }
};

class $modify(FBCreatorEditorLayer, LevelEditorLayer) {
    void onStopPlaytest() {
        LevelEditorLayer::onStopPlaytest();
        for (auto& object : s_hiddenTriggers) object->setVisible(true);
        s_hiddenTriggers.clear();
    }
    void updateVisibility(float dt) {
        LevelEditorLayer::updateVisibility(dt);
        for (auto& object : s_hiddenTriggers) object->setVisible(false);
    }
    // ---- Smooth editor trail: update the playtest trail every frame ----
    void postUpdate(float dt) {
        if (hacks::smoothTrail) m_trailTimer = 0.1f;
        LevelEditorLayer::postUpdate(dt);
    }
};

// ---- Reset percent on save: your own levels show 0% after editing ----
class $modify(FBCreatorEditorPause, EditorPauseLayer) {
    void resetPercent() {
        if (!hacks::resetPercentOnSave || !m_editorLayer || !m_editorLayer->m_level) return;
        if (m_editorLayer->m_level->m_levelType == GJLevelType::Editor) m_editorLayer->m_level->m_normalPercent = 0;
    }
    void onSave(CCObject* sender) {
        this->resetPercent();
        EditorPauseLayer::onSave(sender);
    }
    void onSaveAndPlay(CCObject* sender) {
        this->resetPercent();
        EditorPauseLayer::onSaveAndPlay(sender);
    }
    void onSaveAndExit(CCObject* sender) {
        this->resetPercent();
        EditorPauseLayer::onSaveAndExit(sender);
    }
};

// ---- Default song bypass: pick any built-in song number ----
class $modify(FBCreatorSongSelect, SongSelectNode) {
    void audioPrevious(CCObject* sender) {
        if (!hacks::defaultSongBypass) return SongSelectNode::audioPrevious(sender);
        m_selectedSongID = std::max(0, m_selectedSongID - 1);
        this->updateAudioLabel();
    }
    void audioNext(CCObject* sender) {
        if (!hacks::defaultSongBypass) return SongSelectNode::audioNext(sender);
        m_selectedSongID = std::max(0, m_selectedSongID + 1);
        this->updateAudioLabel();
    }
};

class $modify(FBCreatorMoreSearch, MoreSearchLayer) {
    void audioPrevious(CCObject* sender) {
        if (!hacks::defaultSongBypass) return MoreSearchLayer::audioPrevious(sender);
        this->selectSong(GameLevelManager::get()->getIntForKey("song_filter") - 1);
    }
    void audioNext(CCObject* sender) {
        if (!hacks::defaultSongBypass) return MoreSearchLayer::audioNext(sender);
        this->selectSong(GameLevelManager::get()->getIntForKey("song_filter") + 1);
    }
    void selectSong(int songID) {
        if (!hacks::defaultSongBypass) return MoreSearchLayer::selectSong(songID);
        songID = std::max(1, songID);
        GameLevelManager::get()->setIntForKey(songID, "song_filter");
        this->updateAudioLabel();
    }
};
