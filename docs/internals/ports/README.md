# Processor Ports

The port layer contains code that depends on the processor architecture or target platform. It keeps hardware-specific operations outside the platform-independent kernel modules.

A processor port provides:

- initial thread stack preparation,
- context-switch implementation,
- system tick integration,
- critical-section handling,
- interrupt-context detection,
- processor-specific utility operations.

Each supported architecture has its own directory containing the required C sources, assembly code, documentation and platform-specific dependencies.

## Port Interface

Kernel modules access architecture-specific operations through the interface declared in `port.h`.

Supporting another architecture requires a new implementation of this interface and a compatible context-switch handler. The platform-independent kernel does not need to be modified.