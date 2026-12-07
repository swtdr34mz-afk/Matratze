# Notes for working on MATRATZE

## Working rules (several chats work on these repos at the same time)

- Before you start: list the open PRs (`gh api repos/swtdr34mz-afk/Matratze/pulls?state=open --jq '.[]|[.number,.title]'`).
  If one already covers the same topic, build on its branch instead of opening a second PR.
- Notes go only under `## Unreleased` in CHANGES.md, one point per line (`[minor]` / `[major]` on a line for a bigger
  step, `<!-- no-announce -->` for no Discord post). Never touch VERSION: the release sets it after the merge.
- Shared code (`src/SwtdHelp.h`) belongs in swtdr34mz-afk/swtd-common; don't change one plugin's copy on its own.
- Open the PR when the work is done (a draft while you are still pushing). Once Windows, Linux and the tests are green,
  set the label `mac` (`gh api repos/swtdr34mz-afk/Matratze/issues/<PR>/labels -f "labels[]=mac"`); that run builds the
  Mac and `automerge` merges it when it is green, the release follows by itself. Don't poll; react only to a red build.
  The label `hold` keeps a PR from merging.
- Save tokens: short outputs (`--jq`, `tail`), no long logs, nothing checked twice.

## Where things are

- `dsp/`: the engine in plain C (`matratze.c`), the parameters (`params.h`, one X-macro table), the jacks and the patch
  (`jacks.h`, `patch.c`: cables, mults and splitters become nets), the factory sounds (`presets.c`).
- `tests/demo.c`: the engine's tests (long envelopes, presets silent by themselves, deep and wide, the cables, the voices).
- `src/`: the plugin. `Layout.h` and `assets/plate.jpg` are made by `tools/make_panel.py` from the approved preview
  (`design/render.py`, variant C) - change the layout there, not by hand. `Art.cpp` draws the parts for the screen's pixels.
- `tools/render/`: the panel as pictures (`mz_render <dir> [preset] [scale] [studio]`, every zoomed section too) and the
  window's checks (`mz_ui_test`). Headless: `xvfb-run -a -s "-screen 0 2560x1600x24"`, `SWTD_NO_FIT=1` for the size test.
- The manual's entry is in `docs/manual/content_matratze.py` (it belongs in the homepage's `tools/manuals/content.py`);
  `src/TipsText.h` is made from it with `tips.py matratze src/TipsText.h`.
