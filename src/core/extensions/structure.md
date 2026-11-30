# extensions (src/core/extensions/)

## Purpose
The extensions of the user: the ones that are installed, the ones that are

## Files
- **ExtensionNls.cpp**: Implementation of the ExtensionNls component.
- **ExtensionNls.h**: Header for the ExtensionNls component.
- **ExtensionService.cpp**: Implementation of the ExtensionService component.
- **ExtensionService.h**: Header for the ExtensionService component.
- **TODO.md**: Open questions and planned work for this folder.

## Public Methods
- **ExtensionNls ExtensionNls::forFolder(const std::filesystem::path&)**
- **ExtensionNls ExtensionNls::fromText(const std::string&)**
- **std::string ExtensionNls::currentLocale()**
- **bool ExtensionNls::empty()**
- **const std::map<std::string, std::string>& ExtensionNls::words()**
- **std::string ExtensionNls::resolve(std::string_view)**
- **ExtensionNls::resolveTree(const std::shared_ptr<vrutti::core::utils::JsonNode>&)**
- **std::filesystem::path ExtensionService::userExtensionsDirectory()**
- **std::filesystem::path ExtensionService::builtinExtensionsDirectory()**
- **std::filesystem::path ExtensionService::metadataFile()**
- **bool ExtensionService::installVsix(const std::string&, ExtensionDescription&, std::string&, std::string&, std::string*)**
- **bool ExtensionService::uninstall(const std::string&, std::string&, std::string&)**
- **bool ExtensionService::setEnabled(const std::string&, bool, std::string&, std::string&)**
- **std::vector<ExtensionDescription> ExtensionService::listAll()**
- **std::vector<ExtensionDescription> ExtensionService::listEnabled()**
- **std::shared_ptr<vrutti::core::utils::JsonNode> ExtensionService::descriptionsJson(const std::vector<ExtensionDescription>&)**
- **std::shared_ptr<vrutti::core::utils::JsonNode> ExtensionService::userInterfaceJson(const std::vector<ExtensionDescription>&)**
- **bool ExtensionService::readManifest(const std::filesystem::path&, ExtensionDescription&, std::string&)**
- **bool ExtensionService::isCompatible(const std::string&, std::string&)**
- **std::string ExtensionService::versionWarning(const std::string&)**
- **const char* ExtensionService::hostVersion()**
- **std::string ExtensionService::stableUuid(const std::string&)**
