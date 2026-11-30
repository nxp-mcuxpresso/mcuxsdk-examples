# v2x_fce_hmac

The v2x_fce_hmac example demonstrates the EdgeLock V2X/FCE (Fast Crypto Engine)
HMAC service. It opens the FCE service, loads a plain HMAC key, computes an
HMAC-SHA-256 over a message, checks it against the RFC 4231 Test Case 2 known
answer, then verifies the same MAC through the FCE HMAC-verify request.

The message and digest buffers are explicitly 8-byte aligned for FCE DMA.
This example requires firmware API 2.0; legacy API 1.0 key management is not
supported and no API-major-based protocol selection is performed.
Slot 0 is a logical slot: the driver tracks the firmware-allocated
slot and token, includes them in HMAC requests, and unloads the key on close.
The example starts the V2X RNG and waits for readiness before loading API 2.0 keys; firmware
authentication alone is not sufficient for token-based key management.

## Supported Boards
- imx943evk

## Running the demo
When the example runs successfully, the following is printed to the terminal:

```
*************** EdgeLock V2X/FCE HMAC demo ***************

****************** Open V2X/FCE service ******************
Open V2X/FCE service successfully.

****************** Get V2X/FCE info **********************
V2X/FCE info:
...

****************** Load HMAC plain key *******************
Loaded HMAC key into slot 0.

****************** HMAC-SHA-256 generate *****************
HMAC:
5bdcc146bf60754e6a0424260895 75c7
5a003f089d2739839dec58b964ec3843
HMAC matches the RFC 4231 KAT vector.

****************** HMAC-SHA-256 verify *******************
HMAC verify successful.

****************** Close V2X/FCE service *****************
Close V2X/FCE service successfully.

*************** EdgeLock V2X/FCE demo END ****************
```

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
