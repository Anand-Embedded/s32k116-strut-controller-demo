# S32K116 strut controller (logic + host tests)

Controller logic for a 12 V power strut / latch unit driven by an H-bridge,
with a small handheld fob (display + encoder) on a UART link. Written in
portable C99 behind a thin HAL so the logic can be tested on a PC before it
goes onto the S32K116.

Status: Logic is host-tested. Not yet run on S32K116 hardware; the port is next on an S32K116EVB.

## Modules

| File | What it does |
|------|--------------|
| `src/hbridge.c` | Motor state machine: IDLE, RAMP_UP, RUN, RAMP_DOWN, BRAKE, FAULT. Soft ramp, run timer, reverse only through stop + dead time, overcurrent (N samples in a row), stall (separate limit, after an inrush blanking window). Faults latch until cleared. |
| `src/params.c` | Settings block with version and CRC-16/CCITT. Every field has a min/max; values are clamped on write and on load. Bad CRC or version loads defaults. |
| `src/link.c` | Fob protocol. `SOF, LEN, CMD, DATA, CRC16`. Byte-wise parser that resyncs on noise. Commands: status, get/set param, read UID, write activation key. Param writes need activation. |
| `src/activation.c` | Unit activation: key = MAC(secret, 96-bit UID), constant-time compare. SipHash-2-4 on the host; AES-CMAC in CSEc on the target. |
| `src/hal.h` | What the target must provide: legs, duty, current, ms tick, NVM read/write. |
| `port/s32k116/` | Peripheral plan for the port (FTM, ADC/PDB, LPUART, FlexNVM EEE, flash config, bootloader). |

## Build and test

Needs gcc and make.

```
make test
```

```
hbridge: 26 checks OK
params: 24 checks OK
link: 46 checks OK
activation: 14 checks OK
```

Built with `-std=c99 -Wall -Wextra -Wconversion -Werror`.

## License

MIT
