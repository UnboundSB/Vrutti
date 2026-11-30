# terminal (src/core/terminal/)

## Purpose
The shell of the user: the process it runs in, the words it writes, and the

## Files
- **ReplProcess.cpp**: Implementation of the ReplProcess component.
- **ReplProcess.h**: Header for the ReplProcess component.
- **TerminalProcess.cpp**: Implementation of the TerminalProcess component.
- **TerminalProcess.h**: Header for the TerminalProcess component.
- **TODO.md**: Open questions and planned work for this folder.

## Public Methods
- **ReplProcess::ReplProcess()**
- **ReplProcess::~ReplProcess()**
- **bool ReplProcess::start(OutputCallback)**
- **ReplProcess::stop()**
- **ReplProcess::evaluate(const std::string&)**
- **TerminalProcess::TerminalProcess()**
- **TerminalProcess::~TerminalProcess()**
- **bool TerminalProcess::start(const std::string&, OutputCallback, std::string&)**
- **TerminalProcess::stop()**
- **TerminalProcess::writeInput(const std::string&)**
- **TerminalProcess::resize(int, int)**
