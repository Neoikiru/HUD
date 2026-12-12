#pragma once

#include <string>

#include "Core/AppConfig.hpp"

namespace Core {

class HomeAssistantClient {
   public:
    explicit HomeAssistantClient(HomeAssistantConfig config);

    // Non-blocking service call. Logs only when dryRun is enabled or credentials are missing.
    void CallService(const std::string& domain, const std::string& service, const std::string& jsonPayload) const;

   private:
    HomeAssistantConfig m_config;
};

}  // namespace Core
