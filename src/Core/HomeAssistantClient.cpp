#include "Core/HomeAssistantClient.hpp"

#include <SDL3/SDL_log.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include <thread>
#include <vector>

namespace Core {

HomeAssistantClient::HomeAssistantClient(HomeAssistantConfig config) : m_config(std::move(config)) {}

void HomeAssistantClient::CallService(const std::string& domain, const std::string& service,
                                      const std::string& jsonPayload) const {
    if (m_config.dryRun || m_config.baseUrl.empty() || m_config.token.empty()) {
        SDL_Log("[HomeAssistant] (dry-run) %s.%s payload=%s", domain.c_str(), service.c_str(), jsonPayload.c_str());
        return;
    }

    std::string endpoint = m_config.baseUrl;
    if (!endpoint.empty() && endpoint.back() == '/') {
        endpoint.pop_back();
    }
    endpoint += "/api/services/" + domain + "/" + service;

    std::string authHeader = "Authorization: Bearer " + m_config.token;
    std::string payloadCopy = jsonPayload;

    // Dispatch asynchronously using fork+execvp (no shell invocation / injection surface)
    std::thread([endpoint = std::move(endpoint), authHeader = std::move(authHeader),
                 payloadCopy = std::move(payloadCopy), domain, service]() {
        pid_t pid = fork();
        if (pid == 0) {
            int devNull = open("/dev/null", O_WRONLY);
            if (devNull >= 0) {
                dup2(devNull, STDOUT_FILENO);
                dup2(devNull, STDERR_FILENO);
                close(devNull);
            }

            std::vector<char*> args = {
                const_cast<char*>("curl"),
                const_cast<char*>("-sS"),
                const_cast<char*>("--max-time"),
                const_cast<char*>("5"),
                const_cast<char*>("-X"),
                const_cast<char*>("POST"),
                const_cast<char*>("-H"),
                const_cast<char*>(authHeader.c_str()),
                const_cast<char*>("-H"),
                const_cast<char*>("Content-Type: application/json"),
                const_cast<char*>("-d"),
                const_cast<char*>(payloadCopy.c_str()),
                const_cast<char*>(endpoint.c_str()),
                nullptr,
            };
            execvp("curl", args.data());
            _exit(127);
        } else if (pid > 0) {
            int status = 0;
            waitpid(pid, &status, 0);
            if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
                SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "[HomeAssistant] %s.%s request failed (status=%d)",
                            domain.c_str(), service.c_str(), status);
            }
        } else {
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "[HomeAssistant] Failed to fork curl for %s.%s", domain.c_str(),
                         service.c_str());
        }
    }).detach();

    SDL_Log("[HomeAssistant] Dispatched: %s.%s", domain.c_str(), service.c_str());
}

}  // namespace Core
