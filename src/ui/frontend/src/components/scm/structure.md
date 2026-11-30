# scm (src/ui/frontend/src/components/scm/)

## Purpose
The source control: the state of the files, the branches, the history, and

## Files
- **scmModel.ts**: The `SCMModel` module.
- **TODO.md**: Open questions and planned work for this folder.
- **vrutti-git-graph.ts**: The `VruttiGitGraph` module.
- **vrutti-scm.ts**: The `VruttiScm` module.

## Public Methods
- **SCMFile** (exported type)
- **SCMModel.parseGitStatus(statusOutput: string)**
- **VruttiGitGraph.updated(_changed: Map<string, any>)**
- **VruttiGitGraph.render()**
- **VruttiScm.connectedCallback()**
- **VruttiScm.disconnectedCallback()**
- **VruttiScm.render()**
