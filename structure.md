# vrutti_ide (repository root)

## Purpose
Root of the Vrutti IDE workspace: build configuration, scripts and documentation.

## Files
- **.dockerignore**: The dockerignore file.
- **.gitignore**: The ignore rules of the repository.
- **architecture.md**: Documentation for architecture.
- **base64_logo.txt**: Text data for base64 logo.
- **build_installer.ps1**: PowerShell script: build installer.
- **CMakeLists.txt**: The CMake build definition.
- **docker-compose.frontend.yml**: YAML configuration for docker compose frontend.
- **docker-compose.yml**: YAML configuration for docker compose.
- **Dockerfile**: Container image definition for the renderer.
- **errcode.md**: Documentation for errcode.
- **fetch-icons.js**: JavaScript module: fetch icons.
- **gen_docs.ps1**: PowerShell script: gen docs.
- **LICENSE**: The license the project is published under.
- **logger.js**: JavaScript module: logger.
- **Makefile**: Convenience targets for the build.
- **out.json**: Package data for out.
- **package-lock.json**: Package data for package lock.
- **package.json**: Package data for package.
- **package_release.ps1**: PowerShell script: package release.
- **problem.md**: Documentation for problem.
- **product.json**: Package data for product.
- **README.md**: Documentation for README.
- **rebase_editor.ps1**: PowerShell script: rebase editor.
- **repor.md**: Documentation for repor.
- **ripgrep.zip**: The ripgrep file.
- **summary.md**: Documentation for summary.
- **SYSTEM_ARCHITECTURE.md**: Documentation for SYSTEM ARCHITECTURE.
- **task.md**: Documentation for task.
- **tasks.md**: Documentation for tasks.
- **test.vsix**: The test file.
- **test_install.ps1**: PowerShell script: test install.
- **test_scanner.cpp**: Implementation of the test scanner component.
- **test_scanner.exe**: Executable: test scanner.
- **THIRD_PARTY_NOTICES.md**: Documentation for THIRD PARTY NOTICES.
- **TODO.md**: Open questions and planned work for this folder.
- **tsconfig.exthost.json**: Package data for tsconfig exthost.
- **update_structures.js**: JavaScript module: update structures.
- **Vrutti_Alpha_0.0.4_SleepyRabbit_Setup.exe**: Executable: Vrutti Alpha 0 0 4 SleepyRabbit Setup.
- **vrutti_early_release.zip**: The vrutti early release file.

## Child Directories
- **.agents/**: Instructions for the coding agents that work on this repository.
- **bin/**: Executables that ship with the application and are used at runtime.
- **docker/**: The entry point of the editor in the container.
- **docs/**: Project documentation: architecture notes, compatibility notes and design records.
- **logos/**: Brand assets: the logos and the icons of the application.
- **scripts/**: Build, generation and test scripts used by the development workflow.
- **src/**: The application source: the native core, the extension host and the user interface.
