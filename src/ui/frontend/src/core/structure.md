# core (src/ui/frontend/src/core/)

## Purpose
The heart of the page: the registry of what is there, the contributions of

## Files
- **bridge.ts**: bridge.ts
- **core-contributions.ts**: TypeScript module: core contributions.
- **dialogs.ts**: The questions and the news of the editor.
- **Registry.ts**: TypeScript module: Registry.
- **safe-css.ts**: safe-css -- the cleaning of a style that comes from outside.
- **safe-svg.ts**: safe-svg -- the cleaning of a picture that comes from outside.
- **TODO.md**: Open questions and planned work for this folder.

## Public Methods
- **readAnswer()**
- **readFolderPath()**
- **registerCoreContributions()**
- **confirmInPage()**
- **notifyInPage()**
- **ContributionType** (exported type)
- **CommandContribution** (exported type)
- **KeybindingContribution** (exported type)
- **PanelTabContribution** (exported type)
- **ActivityBarContribution** (exported type)
- **ViewContribution** (exported type)
- **PanelContribution** (exported type)
- **StatusBarContribution** (exported type)
- **MenuContribution** (exported type)
- **MenuItemContribution** (exported type)
- **SettingsCategoryContribution** (exported type)
- **ConfigurationSchema** (exported type)
- **ConfigurationProperty** (exported type)
- **QuickPickItem** (exported type)
- **QuickPickProvider** (exported type)
- **EditorProvider** (exported type)
- **registry()**
- **sanitizeCss()**
- **isSafeSvgValue()**
- **sanitizeSvg()**
