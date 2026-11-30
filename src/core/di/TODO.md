# Vrutti IDE — src/core/di/ TODO

**Scope:** `vrutti_ide/src/core/di/` only. Parent `vrutti/` never touched.

## Purpose
The container that gives a service its dependencies, so that a service says
what it needs instead of reaching for it.

## Files
The folder has no source yet. It holds this TODO and the structure of it.

## Why the folder is empty
The core does not have a container. `PluginLoader` keeps its own table of
name to plugin, `SettingsManager` is a singleton with `getInstance()`, and
the services that need each other are given what they need by hand.

## Before this is written
The container has to be worth its keep. The upstream workbench has one because
it has hundreds of services with a web of dependencies; Vrutti has a dozen
that are given what they need by hand and that works.

The work below is therefore worth doing **after** the services that need it
exist, not before. The services that need it are the ones in the empty
folders of `src/core/`: the configuration, the notifications, the storage, the
secrets, the telemetry and the updates.

## Tasks (Priority Order)

- [ ] **DI1.** Decide whether the container is worth it. Write down what it
      buys, in words, and what it costs. A container that is only a second way
      to reach a singleton is a cost with no gain.
- [ ] **DI2.** Write `createDecorator<T>(name)`: the name a service is known
      by. This is the only part of the upstream shape that is worth copying
      as it is.
- [ ] **DI3.** Write `ServiceCollection` with `registerSingleton` and
      `registerTransient`, and a container that resolves them lazily.
- [ ] **DI4.** Register the plugins in the container, so that `PluginLoader`
      is the one place that knows what a plugin is, and the container is the
      one that knows what a service is.
- [ ] **DI5.** Move `SettingsManager` off `getInstance()`.
- [ ] **DI6.** Support the injection of a constructor.

## Related
- `src/core/TODO.md` — the services that would use the container
- `src/core/plugins/PluginLoader.cpp` — the table of the plugins
- `src/core/config/SettingsManager.h` — the singleton to move
