# lwip_mqtt_enet_qos_freertos

## Overview

The lwip_mqtt demo application demonstrates MQTT client connecting to MQTT
broker via unsecured socket. The application obtains IP and DNS addresses from
DHCP and resolves broker's hostname if needed. Then it connects to the broker
and subscribes to the "lwip_topic/#" and "lwip_other/#" topics. Further it
publishes five messages to the "lwip_topic/100" which are also received back as
the board is subscribed to the "lwip_topic/#". It then disconnects from the broker.

## Supported Boards
- [MIMXRT1170-EVKB](../../../_boards/evkbmimxrt1170/lwip_examples/lwip_mqtt_enet_qos/freertos/example_board_readme.md)
- [FRDM-IMXRT1152](../../../_boards/frdmimxrt1152/lwip_examples/lwip_mqtt_enet_qos/freertos/example_board_readme.md)
- [FRDM-MCXE31B](../../../_boards/frdmmcxe31b/lwip_examples/lwip_mqtt_enet_qos/freertos/example_board_readme.md)
- [MIMXRT2660-EVK](../../../_boards/mimxrt2660evk/lwip_examples/lwip_mqtt_enet_qos/freertos/example_board_readme.md)
- [FRDM-MCXE32B](../../../_boards/frdmmcxe32b/lwip_examples/lwip_mqtt_enet_qos/freertos/example_board_readme.md)

This code is provided by NXP for demonstration and illustrative purposes only, to support evaluation and development using NXP products. It is not a finished product and is not intended for production use, commercial deployment, or incorporation into end products without further validation and testing by the user.
