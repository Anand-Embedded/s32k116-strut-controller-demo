# S32K116 port plan

Not written yet. The port is the next step, on an S32K116EVB with an external
H-bridge, a 12 V linear actuator and a low-side shunt. Register setup will be
written against the S32K1xx reference manual and checked on the board, not from
memory, so this folder holds the plan only.

The portable code needs `src/hal.h` implemented. Everything below maps to it.

## Motor drive (`hal_hb_legs`, `hal_hb_duty`)

- FTM0 in combine + complementary mode, one channel pair per half bridge.
- Hardware deadtime in the FTM deadtime register, sized from the gate driver
  and FET turn-off times. Software never relies on it alone: `hbridge.c` also
  ramps to zero and waits `dead_ms` with the legs off before reversing.
- `HB_LEGS_OFF` uses output masking (all outputs to their safe level), not
  duty 0, so a stuck counter cannot leave a FET on.
- FTM fault input wired to an external comparator on the shunt for a
  cycle-by-cycle hard trip, independent of firmware.

## Current sense (`hal_hb_current_ma`)

- ADC0 hardware-triggered from the PWM through TRGMUX and PDB, so the sample
  lands mid-on-time, away from switching edges.
- Conversion-complete interrupt stores the latest value; `hb_tick()` runs from
  a 1 ms timer (LPIT) and reads it.

## Fob link (`link.c`)

- LPUART to the fob, RX interrupt feeding `link_rx_byte()` one byte at a time.
- Inter-byte timeout from the 1 ms tick calls `link_rx_reset()`.

## Parameters (`hal_nvm_read`, `hal_nvm_write`)

- FlexNVM partitioned once for emulated EEPROM (Program Partition command),
  accessed through FlexRAM. `params_t` is small enough to fit with room for a
  layout change.
- Partition is done at end-of-line, not on every boot.

## Flash configuration field, 0x400-0x40F

- 0x400-0x407 backdoor comparison key
- 0x408-0x40B FPROT, P-flash region protection
- 0x40C FSEC: security state, backdoor key enable, mass erase enable
- 0x40D FOPT, 0x40E FEPROT, 0x40F FDPROT

Development boards stay unsecured. The production value for FSEC is chosen
with the customer, because a secured part with mass erase disabled and no
backdoor key cannot be reprogrammed or recovered.

## Activation (`activation.c`)

- On target the MAC is AES-CMAC computed by CSEc. The secret is loaded into a
  CSEc key slot with no read-out path; firmware only asks for a verify.
- `act_verify()` keeps the same interface; the SipHash code is the host
  reference so the protocol and tests run without hardware.
- UID comes from the SIM unique ID registers.

## Field update

- Small bootloader in the first sectors, entered when a recovery pin is held
  at reset or the application CRC fails.
- Image is received over the same LPUART framing, written, CRC-checked, then
  the application is started.
