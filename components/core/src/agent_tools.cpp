#include "agent_tools.h"

namespace javit {

AgentTools::AgentTools(Settings& settings, SettingsStore& store, MemoryStore& memory)
    : _settings(settings), _store(store), _memory(memory) {}

bool AgentTools::setHomeLayout(HomeLayout layout) {
    _settings.homeLayout = layout;
    const bool ok = _store.save(_settings);
    if (onUiStateChanged) onUiStateChanged();
    return ok;
}

bool AgentTools::setFaceTheme(FaceTheme theme) {
    _settings.faceTheme = theme;
    const bool ok = _store.save(_settings);
    if (onUiStateChanged) onUiStateChanged();
    return ok;
}

SaveResult AgentTools::handleSaveMemory(const std::string& category, const std::string& text, bool confirmOverwrite) {
    return _memory.saveFact(category, text, confirmOverwrite);
}

bool AgentTools::handleUpdateMemory(uint32_t id, const std::string& category, const std::string& text) {
    return _memory.updateFact(id, category, text);
}

bool AgentTools::handleForgetMemory(uint32_t id) {
    return _memory.forgetFact(id);
}

}  // namespace javit
