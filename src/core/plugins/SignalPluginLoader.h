#pragma once

#include "PluginLoader.h"
#include "IPlugin.h"
#include <string>
#include <unordered_map>
#include <mutex>

namespace vrutti::core::plugins {

    /**
     * Signal-Based Plugin Loader
     *
     * Loads plugins ONLY when a signal is received, not at startup.
     * When idle (no signals), zero DLLs are loaded = zero CPU usage.
     *
     * Usage:
     *   auto& loader = SignalPluginLoader::instance();
     *   loader.registerSignal("search", "vrutti_search");
     *   loader.registerSignal("extensions", "VSCodeExtHostService");
     *
     *   // Later, when search is needed:
     *   loader.emit("search");  // Loads vrutti_search on-demand
     */
    class SignalPluginLoader {
    public:
        static SignalPluginLoader& instance();

        // Register a signal that will load a specific plugin
        void registerSignal(const std::string& signalName, const std::string& pluginName);

        // Emit a signal to load a plugin on-demand
        // Returns the plugin if loaded, nullptr if failed
        IPlugin* emit(const std::string& signalName);

        // Check if a plugin is already loaded
        bool isLoaded(const std::string& pluginName) const;

        // Get a loaded plugin (returns nullptr if not loaded)
        IPlugin* getPlugin(const std::string& pluginName) const;

        // Unload a plugin when no longer needed (frees memory)
        void unload(const std::string& pluginName);

        // Unload all plugins (cleanup)
        void unloadAll();

        // Get statistics
        struct Stats {
            size_t registeredSignals;
            size_t loadedPlugins;
            size_t totalLoads;
            size_t totalUnloads;
        };
        Stats getStats() const;

    private:
        SignalPluginLoader();
        ~SignalPluginLoader();

        // Prevent copying
        SignalPluginLoader(const SignalPluginLoader&) = delete;
        SignalPluginLoader& operator=(const SignalPluginLoader&) = delete;

        struct SignalRegistration {
            std::string pluginName;
            std::string pluginPath;
        };

        mutable std::mutex m_mutex;
        std::unordered_map<std::string, SignalRegistration> m_signals;

        // Loaded plugins, keyed by the name given to registerSignal / emit.
        // The instance pointers stay valid for as long as m_loader lives,
        // because m_loader (not a temporary) owns the library handles.
        std::unordered_map<std::string, IPlugin*> m_loadedPlugins;

        // Persistent plugin loader. This MUST outlive every emitted plugin
        // pointer. A local/temporary PluginLoader would unload the plugin the
        // moment loadPluginInternal returned, leaving a dangling pointer
        // (use-after-free) that crashes the editor on the next call.
        PluginLoader m_loader;

        size_t m_totalLoads = 0;
        size_t m_totalUnloads = 0;

        // Internal: actually load a plugin
        IPlugin* loadPluginInternal(const std::string& pluginName);
    };

} // namespace vrutti::core::plugins
