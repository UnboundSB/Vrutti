#pragma once

#include "IPlugin.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <mutex>

namespace vrutti::core::plugins {

    class PluginLoader {
    public:
        PluginLoader();
        ~PluginLoader();

        IPlugin* loadPlugin(const std::string& path);
        void unloadPlugin(const std::string& name);
        IPlugin* getPlugin(const std::string& name) const;

    private:
        struct PluginHandle {
            void* osHandle;
            IPlugin* instance;
            DestroyPluginFunc destroyFunc;
        };

        mutable std::mutex m_loaderMutex;
        std::unordered_map<std::string, PluginHandle> m_loadedPlugins;
        
        // Cache of failed plugin loads to prevent repeated attempts
        // This prevents CPU spikes from retry loops when a plugin is broken
        static std::unordered_map<std::string, bool> s_failedPlugins;
        static std::mutex s_failedMutex;
    };

}
