# VirtuaSaturn bootstrap

Prepared 2026-11-09 as pre-GSD setup for a new Sega Saturn emulator. The
target initially had only .planning/config.json; that file was merged in place,
preserving its existing runtime, model, Git and GSD defaults. The bootstrap
pack changes workflow.auto_advance to true and adds the agreed autonomous
workflow preferences. No source code, Git repository, firmware, disc image,
save, build, test, CI run, release, or hardware session was created or run.
Preserve any new user files added after this setup.

## Read before kickoff

1. Root AGENTS.md for project direction and evidence/privacy rules.
2. .planning/AUTONOMY.md for delegated work and explicit stops.
3. .planning/bootstrap/PROJECT-SEED.md for the GSD idea document.
4. .planning/bootstrap/EMULATOR-DNA.md for Saturn research, source limits,
   verification strategy, LibFuturo fit, and transferable emulator lessons.
5. Current .planning/config.json.

## Initialize the project

In a fresh LLM session with this repository as its working directory, run:

    $gsd-new-project --auto @.planning/bootstrap/PROJECT-SEED.md

Use the installed GSD syntax if it differs. This target has no formal GSD
project records yet, so use the new-project workflow, not the new-milestone
workflow. Let GSD create and validate .planning/PROJECT.md,
REQUIREMENTS.md, ROADMAP.md, and STATE.md. Keep its roadmap rolling and
keep accepted owner direction distinct from research recommendations and
open decisions.

After initialization has produced and validated those records, continue with:

    $gsd-autonomous

GSD owns the generated artifacts and subsequent project decisions. The
bootstrap seed is input, not an implementation plan. Recheck mutable external
sources and the current LibFuturo contract before a milestone depends on them.
The next actor is the owner in a fresh VirtuaSaturn session.
