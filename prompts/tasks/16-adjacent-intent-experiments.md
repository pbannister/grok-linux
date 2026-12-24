# Task: Run adjacent-intent electronics and local-AI experiments

## TASK-DESCRIPTION
- Host: `experiment-packages`
- Host: `experiment-workspace`
- Host: `local-ai-service`
- Modify: `documents/05-adjacent-intents-and-additions.md`
- Modify: `prompts/tasks/00-tasks.md`
- Modify: `TODO.md`
Run one small experiment each for ADJACENT-01 electronics and ADJACENT-07 local AI evaluation, as selected by the owner on 2026-12-24.
Install the minimal Ubuntu packages `kicad`, `arduino-cli`, `kicad-symbols`, `kicad-footprints`, and `kicad-templates` without recommended extras.
Create and validate a minimal KiCad electronics project in an experiment workspace using `kicad-cli`, including ERC, DRC, and Gerber export.
Compile a blink sketch with `arduino-cli`; record that hardware flashing and debugging remain unverified if no microcontroller board is attached.
Benchmark the existing loopback `llama-server` presets `coder15` and `qwen4` with a fixed prompt, recording latency, tokens per second, and memory use without changing the service configuration.
Record the experiment scope, commands, results, limitations, and keep-or-defer recommendation in `documents/05-adjacent-intents-and-additions.md`, and mark the adjacent-intent item complete in `TODO.md`.

## TASK-OUTPUT
* Report the electronics result, Arduino result, local-AI benchmark results, limitations, recommendation, and modified files.
* End with the `VERIFICATION:` line.

## TASK-CONTEXT
<constraint>
Use loopback only for the local-AI benchmark and do not alter the llama service configuration.
Do not read secret values or store private host details in repository files.
Keep experiment artifacts in the local experiment workspace outside the repository and do not uninstall experiment packages without owner approval.
Use the writing guidance for human-facing prose, including one sentence per line and US spelling.
</constraint>
<note>
Experiment workspace is `~/adjacent-experiments` on the host.
The current host has no detected microcontroller board or serial device.
The llama.cpp router listens on 127.0.0.1:2001 with presets including `coder15` and `qwen4`.
</note>

## TASK-FILES

| Operation | Path |
|---|---|
| host | `experiment-packages` |
| host | `experiment-workspace` |
| host | `local-ai-service` |
| modify | `documents/05-adjacent-intents-and-additions.md` |
| modify | `prompts/tasks/00-tasks.md` |
| modify | `TODO.md` |

## TASK-VERIFY
- Run: `kicad-cli --version`, `kicad-cli pcb drc` and Gerber export on the experiment board, `arduino-cli compile --fqbn arduino:avr:uno` on the blink sketch, and the loopback benchmark requests to 127.0.0.1:2001.
- Expected: each command exits 0, the board has no DRC errors, the blink sketch compiles, both model presets return benchmark metrics, and the experiment results are recorded in `documents/05-adjacent-intents-and-additions.md`.

OUTPUT: the summary of the electronics result, Arduino result, local-AI benchmark results, limitations, recommendation, and modified files, ending with the `VERIFICATION:` line.
