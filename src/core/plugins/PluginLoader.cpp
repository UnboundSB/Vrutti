#include "PluginLoader.h"
#include "../utils/ErrorCodes.h"
#include <iostream>
#include <mutex>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace vrutti::core::plugins {

    // Static members for caching failed plugin loads
    std::unordered_map<std::string, bool> PluginLoader::s_failedPlugins;
    std::mutex PluginLoader::s_failedMutex;

    PluginLoader::PluginLoader() {}

    PluginLoader::~PluginLoader() {
        std::vector<std::string> names;
        {
            std::lock_guard<std::mutex> lock(m_loaderMutex);
            for (const auto& pair : m_loadedPlugins) {
                names.push_back(pair.first);
            }
        }
        for (const auto& name : names) {
            unloadPlugin(name);
        }
    }

    IPlugin* PluginLoader::loadPlugin(const std::string& path) {
        std::lock_guard<std::mutex> lock(m_loaderMutex);

        // Check if this plugin has already failed to load
        // If so, don't try again to prevent CPU spikes from retry loops
        {
            std::lock_guard<std::mutex> failedLock(s_failedMutex);
            if (s_failedPlugins.find(path) != s_failedPlugins.end()) {
                // Plugin previously failed, skip loading
                return nullptr;
            }
        }

        void* handle = nullptr;

#ifdef _WIN32
        handle = LoadLibraryA(path.c_str());
#else
        handle = dlopen(path.c_str(), RTLD_LAZY);
#endif

        if (!handle) {
            vrutti::core::utils::reportError("PluginLoader",
                vrutti::core::utils::ErrorCode::PluginLoadFailed,
                "could not load " + path);
            
            // Cache the failure to prevent repeated attempts
            {
                std::lock_guard<std::mutex> failedLock(s_failedMutex);
                s_failedPlugins[path] = true;
            }
            return nullptr;
        }

        CreatePluginFunc createFunc = nullptr;
        DestroyPluginFunc destroyFunc = nullptr;

#ifdef _WIN32
        createFunc = reinterpret_cast<CreatePluginFunc>(GetProcAddress(static_cast<HMODULE>(handle), "createPlugin"));
        destroyFunc = reinterpret_cast<DestroyPluginFunc>(GetProcAddress(static_cast<HMODULE>(handle), "destroyPlugin"));
#else
        createFunc = reinterpret_cast<CreatePluginFunc>(dlsym(handle, "createPlugin"));
        destroyFunc = reinterpret_cast<DestroyPluginFunc>(dlsym(handle, "destroyPlugin"));
#endif

        if (!createFunc || !destroyFunc) {
            vrutti::core::utils::reportError("PluginLoader",
                vrutti::core::utils::ErrorCode::PluginLoadFailed,
                "no entry points in " + path);
#ifdef _WIN32
            FreeLibrary(static_cast<HMODULE>(handle));
#else
            dlclose(handle);
#endif
            
            // Cache the failure to prevent repeated attempts
            {
                std::lock_guard<std::mutex> failedLock(s_failedMutex);
                s_failedPlugins[path] = true;
            }
            return nullptr;
        }

        IPlugin* plugin = createFunc();
        if (!plugin) {
            vrutti::core::utils::reportError("PluginLoader",
                vrutti::core::utils::ErrorCode::PluginLoadFailed,
                "createPlugin returned null for " + path);
#ifdef _WIN32
            FreeLibrary(static_cast<HMODULE>(handle));
#else
            dlclose(handle);
#endif
            
            // Cache the failure to prevent repeated attempts
            {
                std::lock_guard<std::mutex> failedLock(s_failedMutex);
                s_failedPlugins[path] = true;
            }
            return nullptr;
        }

        if (!plugin->initialize()) {
            std::cerr << "[PluginLoader] Plugin failed to initialize: " << plugin->getName() << std::endl;
            destroyFunc(plugin);
#ifdef _WIN32
            FreeLibrary(static_cast<HMODULE>(handle));
#else
            dlclose(handle);
#endif
            
            // Cache the failure to prevent repeated attempts
            {
                std::lock_guard<std::mutex> failedLock(s_failedMutex);
                s_failedPlugins[path] = true;
            }
            return nullptr;
        }

        std::string name = plugin->getName();

        // A plugin that has the same name as one that is already loaded
        // takes its place. The old one is shut down and given back first:
        // the old code threw it away without shutting it down, so the old
        // plugin kept running and its memory was never given back.
        auto existing = m_loadedPlugins.find(name);
        if (existing != m_loadedPlugins.end()) {
            existing->second.instance->shutdown();
            existing->second.destroyFunc(existing->second.instance);
#ifdef _WIN32
            FreeLibrary(static_cast<HMODULE>(existing->second.osHandle));
#else
            dlclose(existing->second.osHandle);
#endif
            m_loadedPlugins.erase(existing);
        }

        m_loadedPlugins[name] = { handle, plugin, destroyFunc };
        
        return plugin;
    }

    void PluginLoader::unloadPlugin(const std::string& name) {
        std::lock_guard<std::mutex> lock(m_loaderMutex);
        auto it = m_loadedPlugins.find(name);
        if (it != m_loadedPlugins.end()) {
            it->second.instance->shutdown();
            it->second.destroyFunc(it->second.instance);

#ifdef _WIN32
            FreeLibrary(static_cast<HMODULE>(it->second.osHandle));
#else
            dlclose(it->second.osHandle);
#endif

            m_loadedPlugins.erase(it);
        }
    }

    IPlugin* PluginLoader::getPlugin(const std::string& name) const {
        std::lock_guard<std::mutex> lock(m_loaderMutex);
        auto it = m_loadedPlugins.find(name);
        if (it != m_loadedPlugins.end()) {
            return it->second.instance;
        }
        return nullptr;
    }

} // namespace vrutti::core::plugins
