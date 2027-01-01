/**
 * Signal-Based Plugin Loading - Usage Example
 * 
 * This demonstrates how to use SignalPluginLoader for on-demand loading.
 * When idle, zero plugins are loaded = zero CPU usage.
 */

#include "SignalPluginLoader.h"
#include <iostream>

// Example: Setting up signal-based loading at application startup
void setupSignalBasedLoading() {
    auto& loader = vrutti::core::plugins::SignalPluginLoader::instance();
    
    // Register signals (NO DLLs loaded yet!)
    loader.registerSignal("search", "vrutti_search");
    loader.registerSignal("extensions", "VSCodeExtHostService");
    loader.registerSignal("themes", "ThemeService");
    loader.registerSignal("debugging", "DebugAdapterService");
    loader.registerSignal("terminal", "TerminalService");
    loader.registerSignal("files", "FileSystemService");
    
    std::cout << "Signal-based plugin loading initialized." << std::endl;
    std::cout << "No plugins loaded yet. CPU usage: ~0%" << std::endl;
}

// Example: Loading search plugin when user actually searches
void onUserSearch(const std::string& query) {
    auto& loader = vrutti::core::plugins::SignalPluginLoader::instance();
    
    // Emit signal to load search plugin ON-DEMAND
    auto* searchPlugin = loader.emit("search");
    
    if (!searchPlugin) {
        std::cerr << "Search plugin unavailable" << std::endl;
        return;
    }
    
    // Now use the plugin
    std::string result = searchPlugin->executeCommand("search", query);
    std::cout << "Search results: " << result << std::endl;
    
    // Plugin stays loaded for subsequent searches
    // (No need to reload every time)
}

// Example: Unload plugin when feature is no longer needed
void onSearchClosed() {
    auto& loader = vrutti::core::plugins::SignalPluginLoader::instance();
    
    // Unload search plugin to free memory
    loader.unload("vrutti_search");
    
    std::cout << "Search plugin unloaded. Memory freed." << std::endl;
}

// Example: Check plugin status
void checkPluginStatus() {
    auto& loader = vrutti::core::plugins::SignalPluginLoader::instance();
    
    if (loader.isLoaded("vrutti_search")) {
        std::cout << "Search plugin is loaded" << std::endl;
        
        auto* plugin = loader.getPlugin("vrutti_search");
        if (plugin) {
            // Use the already-loaded plugin
            std::string result = plugin->executeCommand("getStatus", "");
        }
    } else {
        std::cout << "Search plugin not loaded (will load on-demand)" << std::endl;
    }
}

// Example: Get statistics
void printStats() {
    auto& loader = vrutti::core::plugins::SignalPluginLoader::instance();
    
    auto stats = loader.getStats();
    std::cout << "Plugin Loading Statistics:" << std::endl;
    std::cout << "  Registered signals: " << stats.registeredSignals << std::endl;
    std::cout << "  Currently loaded: " << stats.loadedPlugins << std::endl;
    std::cout << "  Total loads: " << stats.totalLoads << std::endl;
    std::cout << "  Total unloads: " << stats.totalUnloads << std::endl;
}

// Example: Application shutdown - cleanup all plugins
void onApplicationShutdown() {
    auto& loader = vrutti::core::plugins::SignalPluginLoader::instance();
    
    // Unload all plugins
    loader.unloadAll();
    
    std::cout << "All plugins unloaded. Application shutdown complete." << std::endl;
}

/**
 * BENEFITS OF SIGNAL-BASED LOADING:
 * 
 * 1. ZERO CPU when idle - No plugins loaded until needed
 * 2. Fast startup - Don't load DLLs at startup
 * 3. Memory efficient - Plugins unloaded when not in use
 * 4. On-demand loading - Only load what's actually used
 * 5. Better error handling - Failures don't cascade at startup
 * 
 * USAGE PATTERN:
 * 
 *   // At startup: Register signals (no DLLs loaded)
 *   loader.registerSignal("search", "vrutti_search");
 *   
 *   // When feature needed: Emit signal (loads DLL on-demand)
 *   auto* plugin = loader.emit("search");
 *   
 *   // When feature done: Unload plugin (frees memory)
 *   loader.unload("vrutti_search");
 *   
 *   // At shutdown: Cleanup all
 *   loader.unloadAll();
 */
