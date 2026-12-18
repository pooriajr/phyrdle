# Resistor diagnostic

## Enter diagnostics from the game

Install the current normal game firmware once with
`./upload_usbasp.sh eco-10k-mean8-calibrated` (or your selected profile).
Power off, place **D E B U G** from left to right, then power on. The five
lights turn blue together for half a second when the game recognizes the key.
Remove the tiles and wait for steady white. To resume play, power on without
the key. During play, DEBUG remains a normal guess. The startup test uses
the game's own profile and does not require serial or a second upload.

If the board cannot recognize one of the key tiles, the dedicated diagnostic
build below still works without the key.

## Check the board using only the lights

Check all five empty slots, then insert one tile at a time. Hold each still
for at least a second. Remove it and wait for steady white before the next.
Also try four tiles with one empty slot, especially next to A.

- **Dim white** means the game sees an empty slot. If a tile is present,
  it has not been recognized.
- **Blue** means the slot is settling after startup or an accepted change.
- **Green** means a stable accepted letter with all 16 recent averages
  inside the central half of its range.
- **Yellow** means less margin or a fluctuation that the game filtered out.
  A short yellow flash during insertion or removal is normal. Persistent
  yellow on an empty slot means noise or a tile the game has not accepted.
- **Red** means an unrecognized value survived debounce, one accepted letter
  replaced another directly, or the accepted state changed twice in fewer
  than 16 scans. The warning lasts one second to make brief errors visible.
  Swapping tiles without waiting for white can trigger it intentionally.

## Confirm a letter in any slot

Green alone means stable. To verify the actual letter, leave just one tile
in place. After two seconds of settled input the entire strip shows its code
once for 1.5 seconds, then resumes the stability display. Remove and reinsert
to repeat. A red alert interrupts the readout.

Read from slot 1 to slot 5. Each **●** is blue and each **·** is off.
The blue positions add up to the alphabet number using weights 1, 2, 4, 8, 16.

```text
A  ●····    J  ·●·●·    S  ●●··●
B  ·●···    K  ●●·●·    T  ··●·●
C  ●●···    L  ··●●·    U  ●·●·●
D  ··●··    M  ●·●●·    V  ·●●·●
E  ●·●··    N  ·●●●·    W  ●●●·●
F  ·●●··    O  ●●●●·    X  ···●●
G  ●●●··    P  ····●    Y  ●··●●
H  ···●·    Q  ●···●    Z  ·●·●●
I  ●··●·    R  ·●··●
```

A single pass tests the specific tile
and slot together. To check slot variation, repeat marginal tiles across all
five positions. Check the final board with several tiles installed as well.

## What matches the game

Both modes share the strip configuration (WS2812B on pin 2 by default),
slot pins A0, A1, A2, A3 and A6, Vcc reference, and the same slot reader.
The reader discards the first conversion, averages up to eight samples and
requires five consecutive matching classifications before changing the
accepted letter. Crossing the empty threshold resets the average immediately
but still requires five scans to change acceptance.

Each loop waits 5 ms after processing. Total scan time also includes ADC,
LED and other work. Diagnostic colors and the game's animations draw different
currents, and timing can vary with logging or gameplay. Identical input
samples and timing give identical letter decisions during normal scanning.
The diagnostic does not simulate scoring or the win animation.

## Dedicated diagnostic firmware (optional)

Run `./upload_diagnostic_usbasp.sh` in this directory to choose a profile and
upload via USBasp. Enter accepts the last successful diagnostic profile
(initially `yageo-10k`). Profiles are discovered from `profiles/*.h`. Use `--list` to list them,
pass a name such as `yageo-linear-10k` (or `yageo_linear_10k.h`),
or use `--last`. The diagnostic remembers its choice separately from the game.

The uploader targets the ATmega328PB at 8 MHz and verifies the uploaded flash.
It replaces the game firmware. Use the same explicit profile for both builds
because each uploader remembers its selection separately. Recompile after
firmware or profile edits. The `--no-compile` option reuses an older binary.

Restore the game with `./upload_usbasp.sh eco-10k-mean8-calibrated` or your selected profile.

## Optional serial readings for calibration

Open Serial Monitor at **9600 baud**. Once per second, the diagnostic logs
all five slots using this format:

```text
slot1=410(A,G,406,414) | slot2=512(H,Y,490,515) | ...
```

The fields are latest averaged ADC, detected letter, status, minimum averaged ADC, maximum averaged ADC.
Each log line ends with `filter=mean8`. Raw and averaged measurements must not be mixed.
Status codes are G=green, Y=yellow, R=red, E=empty, B=warming up.
`-` means empty; `?` means unrecognized. The logged extrema and status cover
all samples since the previous log (about one second), so fluctuations between
log messages are retained. These codes describe the pre-debounce
calibration envelope and may differ from the LEDs. For instance, a rejected
dropout can give R in the log and yellow on the board. The additional fields
`game=A---- changes=1,0,0,0,0` show accepted letters and the count of accepted
transitions per slot since the previous report.
Output is buffered so serial logging does not block ADC sampling.

USBasp does not provide serial monitoring. For optional calibration, connect
a separate USB-to-serial adapter to the board UART. Use `./monitor.sh SERIAL_PORT`
to inspect logs and close the monitor before starting calibration.

## Automatic profile calibration

First upload this updated diagnostic with the profile you want to calibrate:

```sh
./upload_diagnostic_usbasp.sh yageo-10k
./calibrate_profile.py yageo-10k --port /dev/cu.usbserial-10
```

Replace the port with your serial device. With no profile argument, the CLI
lists profiles; with no port, it shows discovered USB serial ports in a numbered menu.
Press Enter for the first port, R to rescan after connecting a cable, or Q to quit. The CLI uses Python 3.9+ and the standard library
on macOS/Linux; no pip packages are needed.

Insert tiles into any of the five slots. After three consecutive windows,
green/yellow letters are identified automatically. Yellow/red (or green/red) flicker keeps the last green/yellow identity, and
red windows are included in that letter’s measured envelope. Only persistent
red slots without a green/yellow identity prompt for a physical letter. Enter skips that slot until it becomes empty.
A confirmed red label stays associated with its slot until any sample reaches
the empty threshold. Mixed tile/empty windows are reported as removal/contact
events and excluded from calibration, even if their logged color is red. If
this happens without removing the tile, inspect its contacts. Old sessions
containing empty-level minima automatically archive those measurements and
request only the affected letters again.
**Remove a tile and wait for an empty window before putting another tile in.**
The tool cannot recognize a consistently wrong letter that appears green or
yellow, so verify you physically tested A–Z. It does not infer identities from
ADC ordering.

The default is five accepted one-second windows per letter. Measurements from
multiple slots are combined. Test the same tile across all slots for broader
coverage; the CLI can only promise separation for the measurements collected.
It automatically finishes when all 26 letters reach the requested window count.

- GOOD: measurements lie in the central half of the current range with at least
  the requested extra clearance (`--padding`, default 3 ADC counts).
- RISKY: inside the current range, but close to an edge.
- NEEDS CHANGE: observed measurements extend outside the assigned range.

Ctrl-C saves progress to `<profile>_mean8.calibration.json`. Rerun to resume; the tool
checks the source profile hash. To discard a letter's old measurements before
resuming, add `--reset-letter A`. Use `--session new.json` for a fresh run.

After coverage is complete, the tool writes `<profile>_mean8_calibrated.h`. It keeps
the original empty threshold, divides each gap between measured envelopes at
its midpoint, and extends the outer letters to the empty threshold and 1023.
This maximizes the smaller error clearance on each neighboring boundary.
Observed envelopes are never silently trimmed. Overlapping envelopes or a
letter reaching the empty threshold block export and identify the conflict.
A separable result with less than the requested reserve is exported with an
explicit warning. An updated boundary may fix a NEEDS CHANGE classification;
overlapping physical measurements require better hardware separation or noise
control instead.

These are measured calibration ranges, not worst-case resistor tolerance
bounds for unmeasured replacement tiles. Validate the resulting profile on the
assembled device. The original file is never overwritten; use `--output` to
choose a fresh destination. Profiles written to `profiles/` appear in both
USBasp upload menus. Nothing is uploaded automatically.

Averaging calibration starts a fresh session automatically. Previous raw-reading
sessions stay intact; upload the updated diagnostic and collect the letters again.
The game firmware must also be re-uploaded to use the same averaging.

The calibration CLI remembers the selected profile, last working serial port,
window count, and padding. Run `./calibrate_profile.py` and press Enter at the
menus to reuse them. Missing profiles/ports fall back to available choices.
Explicit command-line options override and update these defaults.
