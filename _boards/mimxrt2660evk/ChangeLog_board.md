# Board Support Files

## board
### [26.12.00]
- Move the call to BOARD_ConfigTRDC earlier than BOARD_InitBootClocks because the latter need to execute code in TCM region
  and need TRDC permission

### [26.06.00]
- Initial version

## clock\_config

### [26.06.00]
- Initial version

## pin\_mux

### [26.06.00]
- Initial version
