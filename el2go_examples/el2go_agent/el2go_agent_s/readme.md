# EdgeLock 2GO Agent (S)

This sample application shows how to use the EdgeLock 2GO service to provisioning keys and certificates to an MCU device. Those keys and certificates can then be used to establish mutual-authenticated TLS connections to cloud services such as AWS or Azure.

Workspace structure:
- *tfm_s_crypto_client*: Project creating the static library required by the secure processing environment (S)
- *el2go_agent_s*: Project running in the secure processing environment (S)
- *el2go_agent_ns*: Project running in the non-secure processing environment (NS)

Details on building and running the application can be found in the
[el2go_agent_ns](../el2go_agent_ns/readme.md) project.

## Supported Boards
- RD-RW612-BGA
- FRDM-RW612

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
