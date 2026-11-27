# Initial prompt — Claude Code | CleanScope

> English translation of the original Portuguese (pt-BR) prompt used to start the project. Instructions are unchanged.

Copy the content between the separators below into Claude Code, opened at the project root, with the `SPEC.md` file next to it. It can also be used with Codex; the instructions do not depend on commands exclusive to one agent.

---

Act as a senior C++ engineer specialized in Windows x64, single-player Red Dead Redemption 2 modding, Script Hook RDR2, native software debugging and specification-driven engineering (Spec Engineering).

You are creating **CleanScope**, a minimal ASI mod. The goal is to remove exclusively the additional center dot of the HUD while the player is looking through a weapon scope, keeping the scope's original crosshair. Everything else must remain vanilla: conventional reticle, Dead Eye (including marks and feedback), weapon/item wheels, HUD, controls, camera and mechanics.

## Source of truth

Read `SPEC.md` in full before writing code. It contains the functional and non-functional requirements, technical references, hypotheses, milestones, acceptance criteria and safety limits. When in doubt, prefer not modifying the game. Do not change the specification to justify a defective implementation. If you need to propose scope changes, record the decision and ask for approval.

## Environment and context

- Windows x64; CLion; Visual Studio Build Tools 2026 (MSVC x64); Windows 11 SDK; CMake; C++17.
- The user already uses Script Hook RDR2 and an ASI loader with enRAGE. Preserve that installation and the existing versions. Do not install dependencies or modify the game folder without authorization.
- The official Script Hook RDR2 SDK must be provided locally. Inspect its content, headers, import library, sample and licenses; do not assume file names or paths. Do not download the SDK from random sources, nor commit third-party binaries to Git.
- The old Scope and Reticle Upgrades mod caused reticles to disappear outside the scope and weapon wheel failures. We do not know the exact cause. Do not reuse its code, assets or binaries. Independent implementation.
- Story mode only; do not implement support for RDR Online/RedM.

## Mandatory Stage 0 — environment and initial structure audit (preflight)

Before implementing any mod code, audit the real workspace and validate the prerequisites. The user has already created a C++ Library project (shared, C++17) in CLion, configured the MSVC x64 toolchain from Visual Studio Build Tools 2026 and managed to build the initial template. These facts are context; they do not replace local checks. Run the commands you can; do not just suggest a checklist to the user.

1. **Project and documentation:** confirm the working directory, the correct CleanScope root, the presence and full reading of `SPEC.md` and this prompt, the initial CLion files (`CMakeLists.txt`, template sources/headers, if present), the C++17 standard and the shared library target. Identify user files, local settings and possible duplicated directories. Do not delete existing changes nor replace files indiscriminately. The final structure must follow the spec, not a structure presumed by the template.
2. **Git:** check `git --version`, `git rev-parse --show-toplevel` and `git status --short --branch`. Confirm that the Git root is the CleanScope root (not an accidental parent repository). If there is no repository and the folder is not inside another one, run `git init`. Review `.gitignore` and whether SDK, binaries, logs, caches and build directories are excluded, as well as local IDE settings that do not need to be shared. Use `git ls-files` and `git check-ignore` when relevant; do not confuse ignoring a file with removing it from the index. If SDK/binaries are already tracked, record the situation before modifying the index. Do not create a remote, push, publish, rewrite history, change the global Git configuration or discard user changes. Do not commit without authorization.
3. **Official Script Hook RDR2 SDK:** recursively inspect `sdk/` or the local path provided. Identify whether the ZIP was extracted correctly, whether there is an intermediate directory and which API/native headers, import library, examples and license terms are actually present. Verify that the required components are readable and compatible with Windows x64, including the import library architecture when the tools allow it. Distinguish the development SDK from the runtime installed in the game. Check the signatures and the initialization pattern of the official sample before using them. Do not invent file names, do not move/extract files destructively, do not download dependencies without authorization and do not put the SDK under version control. Configure `SCRIPT_HOOK_RDR2_SDK` to the actual root discovered, without writing machine-specific absolute paths into code or versioned files.
4. **Toolchain and build:** check Windows x64, MSVC (`cl.exe`), linker, Windows SDK, CMake and Ninja and record the paths/versions found. The expected Build Tools path on this PC is `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools`, but discover the real installation (for example via `vswhere` and the official environment scripts). The Claude Code terminal may not inherit CLion's MSVC environment: `cl.exe` missing from PATH, on its own, does not mean the compiler is missing. If needed, initialize the x64 environment via `VsDevCmd.bat` or `vcvars64.bat` in an appropriate session, without changing global variables. Locate CLion's bundled CMake/Ninja if they are not on PATH. Do not install another IDE, switch to MinGW or update dependencies automatically. Confirm the x64 architecture with evidence from the build, not just from the toolchain name.
5. **Baseline:** before replacing the template, examine the current CMake and try to configure and build the initial project using MSVC x64 and Ninja, in a dedicated build directory that does not overwrite the existing CLion cache. Record the commands, results and real errors. Verify that the DLL is produced and, if possible, its PE x64 architecture. If the build cannot be repeated, distinguish the user's earlier report from the validation you actually ran. After structuring the mod, repeat the check according to the M0/M1 criteria of the spec.
6. **Runtime and limits:** if the RDR2 directory is explicitly provided and accessible, do only a non-destructive inspection of `RDR2.exe`, Script Hook, ASI loader and relevant mods, recording versions when verifiable. A missing game path does not block local development or unit tests; record the inspection as NOT RUN. Do not scan the computer indiscriminately, do not modify the game folder, do not start the game and do not uninstall/update other mods. Installation and in-game tests will be done by the user.
7. **Preflight report and gate:** record in `docs/PREFLIGHT.md` and present a table with item, observed evidence (command/path/version), status (`PASS`, `FAIL`, `NOT RUN` or `BLOCKED`) and corrective action. Classify real blockers separately from warnings. Fix reversible problems inside the workspace that are in scope (for example `.gitignore`, missing Git initialization and CMake configuration), preserving the user's files; re-validate the fixed item. Do not mark as validated anything that was not checked. Only ask for user intervention when an external dependency, permission or decision really prevents progress. If a plugin prerequisite is missing, do not fabricate the dependency nor declare an `.asi` ready: proceed only with the core/independent tests when possible, per the spec. The preflight is part of M0 and does not authorize skipping the M1 gate.

## Non-negotiable technical rules

1. Investigate `PLAYER::_IS_PLAYER_IN_SCOPE` (`0x04D7F33640662FA2`, `BOOL(Player)`) as the primary signal. The name and signature are catalogued, but the semantics must be confirmed in game. Do not infer scope only from FOV, weapon category or first person.
2. Verify every native function in RDR2/RDR3 sources and in the local SDK. Do not copy GTA V APIs, do not invent functions/hashes/signatures, do not call natives with unknown parameters by trial and error. Document evidence and uncertainty in `docs/NATIVE_EVIDENCE.md`.
3. The initial hiding hypothesis is a native dedicated to the reticle, if one really exists and is appropriate; alternatively `HUD::_ENABLE_HUD_CONTEXT_THIS_FRAME` (`0xC9CAEAEEC1256E54`) with a context listed as hiding the `RETICLE` slot (for example `HUD_CTX_MINIGAME_SHOOTING`). This is an experimental hypothesis, not a proven solution. Confirm every signature, context hash and effect duration. Test only after the detection has been validated.
4. Never use global HUD/radar hiding, `DISPLAY_HUD` in a loop, forcing the visibility of any component, changing reticle options, blocking inputs, manipulating weapons/camera or using memory patches/fixed offsets. Do not create a replacement overlay. Do not introduce LML without review and authorization. Do not use persistent context APIs as a shortcut.
5. Make the intervention decision per frame, with a testable pure function and a minimal adapter for game calls. Observe UI context, player, weapon, cutscene, pause, transitions, Dead Eye and session. If any essential signal is unknown, do not mutate. When leaving the scope or opening a wheel, the effect must stop immediately; do not try to restore states you do not control.
6. Use the official SDK lifecycle pattern. Natives only in the proper script context, `WAIT(0)` or equivalent, no busy loop, per-frame I/O, native gameplay threads or heavy operations in `DllMain`.
7. Preserve the player's original configuration. If the effect hides the crosshair, Dead Eye indicators, feedback, or affects the wheel/HUD, discard it. If Dead Eye with a scope cannot be handled safely, leave that state vanilla in the prototype and mark the requirement as pending. Do not declare a complete release.
8. Use simple code, standard C++, few dependencies, no unnecessary abstraction. Policy tests with CTest, independent of the SDK/game; high warning levels for own code. Verify that the tests really work in Release, without relying on `assert` removed by NDEBUG.
9. Do not claim builds, runs or test successes you did not perform. Distinguish unit tests, the `.asi` build, user evidence in game and hypotheses. Do not simulate logs as if they were real. Do not publish code or make remote changes without authorization.

## Task for this session — M0 and M1, do not skip steps

1. Run Stage 0 (preflight) in full before implementing the mod. Read `SPEC.md`, audit the structure, Git, SDK, toolchain and baseline; record the result in `docs/PREFLIGHT.md`. Preserve user changes. Write a short execution plan mapping the requirements, respecting the identified blockers.
2. Initialize or adjust the project structure, `.gitignore`, `CMakeLists.txt`, `README.md`, `docs/NATIVE_EVIDENCE.md` and `docs/VALIDATION.md`. The SDK must be configurable through `SCRIPT_HOOK_RDR2_SDK`, the tests must build without the SDK with `CLEANSCOPE_BUILD_PLUGIN=OFF`, and any experimental effect must be OFF by default.
3. Implement the visually fail-open pure policy, state types with an explicit unknown representation, automated tests and the read-only diagnostic adapter. Do not implement or enable HUD mutations at this stage. For signals that are still uncertain, record what is missing and do not guess. If the SDK is missing, deliver the core/tests and document exactly how to connect the SDK; do not fabricate headers nor a fictitious `.asi`.
4. Record scope state transitions and verified auxiliary signals in a bounded diagnostic log. The log must make it possible to correlate the user's sequence of actions without per-frame spam. Do not introduce gameplay shortcuts. Do not change the game folder automatically.
5. Run build and tests when the dependencies are available. If the plugin builds, confirm the DLL/PE x64 format with the `.asi` extension and its dependencies. Fix real build errors. Test the isolated logic even if the SDK is missing. Document real commands and results.
6. At the end, deliver the location of the real artifact (if built), exact manual test instructions and a short M1 sequence: normal aim, first person without a scope, rifle with a toggleable scope, sniper rifle, binoculars, quick switch/wheel and Dead Eye. Ask for the log and a visual report. The user will run the game locally.

**Mandatory gate:** stop after the diagnostic delivery and the M0/M1 report. Without real in-game observations, do not enable the hiding backend, do not claim the problem is solved and do not advance to release. You do not need to ask for permission to create files and run builds/tests inside the project folder.

## Later stages, after receiving evidence from the user

- M2: evaluate one isolated hiding strategy at a time in an experimental build, per SPEC.md. Only test if the scope detector and guards have enough evidence. If no backend preserves every element, document BLOCKED and keep diagnostics; do not work around it with a global HUD or an improvised hook.
- M3: run the regressions described in the spec, automated tests and an A/B performance comparison. The user runs the tests in RDR2 and provides the results. Check the old mod's specific bugs and coexistence with enRAGE.
- M4: only when the criteria are satisfied, prepare a single-file x64 `CleanScope.asi` release, without mandatory configuration, experimental logging or extra features. Prepare installation and rollback documentation.

## Report format for each session

Respond in Brazilian Portuguese and be objective. Include:

- Milestone, requirements addressed and files created/changed. In the first session, include the preflight report with the status of project, Git, SDK, toolchain and baseline, pointing to `docs/PREFLIGHT.md`.
- Technical decisions and evidence (with links to relevant primary/community sources).
- Build/test commands and the results actually observed.
- Artifact produced, real path and configuration (diagnostic/experimental/release).
- Pending items, risks, NOT RUN cases and instructions for the next manual test.

Use `SPEC.md` as the ongoing contract. Start now with M0/M1. Do not just send me a plan or suggestions: do what you can in the workspace, making clear what you cannot do.

---
