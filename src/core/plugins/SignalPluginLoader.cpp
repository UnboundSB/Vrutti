#include "SignalPluginLoader.h"
#include "../utils/Paths.h"
#include <iostream>
#include <vector>

namespace vrutti::core::plugins {

    SignalPluginLoader& SignalPluginLoader::instance() {
        static SignalPluginLoader instance;
        return instance;
    }

    SignalPluginLoader::SignalPluginLoader() = default;

    SignalPluginLoader::~SignalPluginLoader() {
        // Unload everything we handed out. m_loader's own destructor runs
        // afterwards and finds an empty table, so nothing is double-freed.
        unloadAll();
    }

    void SignalPluginLoader::registerSignal(const std::string& signalName, const std::string& pluginName) {
        std::lock_guard<std::mutex> lock(m_mutex);

        SignalRegistration reg;
        reg.pluginName = pluginName;
        reg.pluginPath = vrutti::core::utils::pluginPath(
            vrutti::core::utils::pluginFileName(pluginName)).string();

        m_signals[signalName] = reg;

        std::cout << "[SignalPluginLoader] Registered signal '" << signalName
                  << "' -> " << pluginName << std::endl;
    }

    IPlugin* SignalPluginLoader::emit(const std::string& signalName) {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_signals.find(signalName);
        if (it == m_signals.end()) {
            std::cerr << "[SignalPluginLoader] Unknown signal: " << signalName << std::endl;
            return nullptr;
        }

        const std::string& pluginName = it->second.pluginName;

        // Already loaded? Hand back the cached instance (no reload).
        auto loaded = m_loadedPlugins.find(pluginName);
        if (loaded != m_loadedPlugins.end()) {
            return loaded->second;
        }

        std::cout << "[SignalPluginLoader] Signal '" << signalName
                  << "' triggered, loading " << pluginName << " on-demand..." << std::endl;

        return loadPluginInternal(pluginName);
    }

    bool SignalPluginLoader::isLoaded(const std::string& pluginName) const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_loadedPlugins.find(pluginName) != m_loadedPlugins.end();
    }

    IPlugin* SignalPluginLoader::getPlugin(const std::string& pluginName) const {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_loadedPlugins.find(pluginName);
        return it == m_loadedPlugins.end() ? nullptr : it->second;
    }

    void SignalPluginLoader::unload(const std::string& pluginName) {
        std::lock_guard<std::mutex> lock(m_mutex);

        auto it = m_loadedPlugins.find(pluginName);
        if (it == m_loadedPlugins.end()) {
            return;  // Not loaded, nothing to do.
        }

        IPlugin* instance = it->second;

        // PluginLoader keys its table by the name the plugin reports, so ask
        // the instance for that name BEFORE it is shut down.
        std::string internalName = instance ? instance->getName() : pluginName;
        m_loader.unloadPlugin(internalName);

        m_loadedPlugins.erase(it);
        m_totalUnloads++;

        std::cout << "[SignalPluginLoader] Unloaded plugin: " << pluginName << std::endl;
    }

    void SignalPluginLoader::unloadAll() {
        std::lock_guard<std::mutex> lock(m_mutex);

        // Collect the keys first: erasing while iterating would invalidate them.
        std::vector<std::string> names;
        for (const auto& pair : m_loadedPlugins) {
            names.push_back(pair.first);
        }

        for (const auto& name : names) {
            auto it = m_loadedPlugins.find(name);
            if (it == m_loadedPlugins.end()) continue;

            IPlugin* instance = it->second;
            std::string internalName = instance ? instance->getName() : name;
            m_loader.unloadPlugin(internalName);

            m_loadedPlugins.erase(it);
            m_totalUnloads++;
        }

        std::cout << "[SignalPluginLoader] Unloaded all plugins" << std::endl;
    }

    SignalPluginLoader::Stats SignalPluginLoader::getStats() const {
        std::lock_guard<std::mutex> lock(m_mutex);

        Stats stats;
        stats.registeredSignals = m_signals.size();
        stats.loadedPlugins = m_loadedPlugins.size();
        stats.totalLoads = m_totalLoads;
        stats.totalUnloads = m_totalUnloads;

        return stats;
    }

    IPlugin* SignalPluginLoader::loadPluginInternal(const std::string& pluginName) {
        // Resolve the plugin path: by signal name first, then by plugin name,
        // and finally constructed from the plugin name as a fallback.
        std::string pluginPath;

        auto signalIt = m_signals.find(pluginName);
        if (signalIt != m_signals.end()) {
            pluginPath = signalIt->second.pluginPath;
        } else {
            for (const auto& pair : m_signals) {
                if (pair.second.pluginName == pluginName) {
                    pluginPath = pair.second.pluginPath;
                    break;
                }
            }
        }

        if (pluginPath.empty()) {
            pluginPath = vrutti::core::utils::pluginPath(
                vrutti::core::utils::pluginFileName(pluginName)).string();
        }

        // Use the PERSISTENT loader (m_loader), not a temporary. The plugin
        // handle is owned by m_loader and stays valid until it is unloaded.
        IPlugin* plugin = m_loader.loadPlugin(pluginPath);

        if (!plugin) {
            std::cerr << "[SignalPluginLoader] Failed to load: " << pluginName << std::endl;
            return nullptr;
        }

        m_loadedPlugins[pluginName] = plugin;
        m_totalLoads++;

        std::cout << "[SignalPluginLoader] Successfully loaded: " << pluginName << std::endl;

        return plugin;
    }

} // namespace vrutti::core::plugins
