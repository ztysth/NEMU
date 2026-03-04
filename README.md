# NEMU

NEMU(NJU Emulator) is a simple but complete full-system emulator designed for teaching purpose.This is an educational project for teaching purposes, where the framework was provided by NJU (Nanjing University), and I wrote the relevant code to enable the simulator with basic functionalities.
I have only implemented incomplete support for RISC‑V32 (not all privileged architecture instructions have been implemented).

To build programs run above NEMU, refer to the [AM project](https://github.com/NJU-ProjectN/abstract-machine).

## What I have implemented.

* CPU core with support of instructions
  * RV32I base integer instruction set
  * Exception and partial privilege-level handling

* Peripheral device emulation
  * VGA display
  * Audio device
  * System timer
  * Serial device

* Debugging infrastructure
  * Differential Testing (difftest): Implemented a framework to cross-check execution state against a reference model (e.g., QEMU)
  * Tracing tools:
    * Function call tracing
    * Device access/MMIO tracing
    * Memory access tracing
    * Exception routing tracing
    * Instruction ring buffer for crash post-mortem analysis
  * SDB:A simple GDB-like debugger that supports help information display, continuous program execution, exit operation, single-step execution, program state printing, memory scanning, expression evaluation, watchpoint setting, watchpoint deletion, and breakpoint setting.
