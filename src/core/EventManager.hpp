#ifndef STRATOS_CORE_EVENTMANAGER_HPP
#define STRATOS_CORE_EVENTMANAGER_HPP

#include <nlohmann/json.hpp>

#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace stratos::core {

using EventHandler = std::function<void(const std::string&, const nlohmann::json&)>;

class EventManager {
public:
    static EventManager& getInstance();
    
    bool initialize();
    void shutdown();
    
    void dispatch(const std::string& event, const nlohmann::json& data = nullptr);
    void subscribe(const std::string& event, EventHandler handler);
    void unsubscribe(const std::string& event, const std::string& handlerId);
    
private:
    EventManager() = default;
    ~EventManager() = default;
    
    EventManager(const EventManager&) = delete;
    EventManager& operator=(const EventManager&) = delete;
    
    std::map<std::string, std::vector<EventHandler>> handlers;
    std::mutex mutex;
};

} // namespace stratos::core

#endif // STRATOS_CORE_EVENTMANAGER_HPP
