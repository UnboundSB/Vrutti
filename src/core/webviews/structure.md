# webviews (src/core/webviews/)

## Purpose
The views of the extensions: the slots of the editor that an extension fills

## Files
- **TODO.md**: Open questions and planned work for this folder.
- **WebviewService.cpp**: Implementation of the WebviewService component.
- **WebviewService.h**: Header for the WebviewService component.

## Public Methods
- **WebviewService::WebviewService(SendToHost, EmitToPage, OwnerOfView, ActivateExtension)**
- **WebviewService::registerViewProvider(const std::string&, const std::string&)**
- **WebviewService::unregisterViewProvider(const std::string&)**
- **bool WebviewService::hasViewProvider(const std::string&)**
- **std::string WebviewService::ownerOfView(const std::string&)**
- **WebviewService::setViewTitle(const std::string&, const std::string&)**
- **WebviewService::setViewDescription(const std::string&, const std::string&)**
- **WebviewService::setViewBadge(const std::string&, const std::shared_ptr<vrutti::core::utils::JsonNode>&)**
- **WebviewService::showView(const std::string&, bool)**
- **WebviewService::setHtml(const std::string&, const std::string&)**
- **WebviewService::setOptions(const std::string&, const std::shared_ptr<vrutti::core::utils::JsonNode>&)**
- **WebviewService::postMessage(const std::string&, const std::string&)**
- **WebviewService::resolveView(const std::string&, const std::string&)**
- **WebviewService::receiveMessage(const std::string&, const std::shared_ptr<vrutti::core::utils::JsonNode>&)**
- **std::string WebviewService::handleOfPage(const std::string&)**
- **bool WebviewService::knowsPage(const std::string&)**
- **std::string WebviewService::emptyViewHtml(const std::string&)**
- **std::string WebviewService::failedViewHtml(const std::string&)**
