#include "stratos/core/EventManager.hpp"
#include "stratos/core/Logger.hpp"

namespace stratos::core {

EventManager& EventManager::getInstance() {
    static EventManager instance;
    return instance;
}

bool EventManager::initialize() {
    LOG_INFO("EventManager", "Event manager initialized");
    return true;
}

void EventManager::shutdown() {
    LOG_INFO("EventManager", "Event manager shutdown");
}

void EventManager::dispatch(const std::string& event, const nlohmann::json& data) {
    std::lock_guard<std::mutex> lock(mutex);
    
    auto it = handlers.find(event);
    if (it != handlers.end()) {
        for (auto& handler : it->second) {
            try {
                handler(event, data);
            } catch (const std::exception& e) {
                LOG_ERROR("EventManager", std::string("Handler exception: ") + e.what());
            }
        }
    }
}

void EventManager::subscribe(const std::string& event, EventHandler handler) {
    std::lock_guard<std::mutex> lock(mutex);
    handlers[event].push_back(std::move(handler));
}

void EventManager::unsubscribe(const std::string& event, const std::string& handlerId) {
    std::lock_guard<std::mutex> lock(mutex);
    // TODO: Implement unsubscribe
}

} // namespace stratos::core
