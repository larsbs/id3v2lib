# AGENTS.md

Coding preferences and guidelines for AI agents.

## Project Overview

**id3v2lib** is a C99 library to read, edit and write ID3v2.3 and ID3v2.4 tags. It has no dependencies beyond the C standard library, and other projects embed it or link against it.

| Path                         | Description                                                     |
| ---------------------------- | --------------------------------------------------------------- |
| `include/`                   | Public headers. Everything in here gets installed               |
| `include/id3v2lib.h`         | Main header, includes every public module                       |
| `include/id3v2lib.compat.h`  | Old 1.x API, implemented on top of the new one                  |
| `src/id3v2lib.c`             | File and buffer entry points (read, write and delete tags)      |
| `src/modules/`               | One module per type (`tag`, `frame`, `frame_list`, ...)         |
| `src/modules/frames/`        | One module per frame type (text, comment, apic)                 |
| `src/modules/*.private.h`    | Internal declarations, never included from `include/`           |
| `test/`                      | `assert`-based tests, with fixtures in `test/extra/`            |
| `fuzz/`                      | libFuzzer target for the tag parser                             |
| `.github/workflows/ci.yml`   | CI: tests, sanitizers and fuzzing on every PR                   |
| `.github/workflows/release.yml` | Creates the GitHub Release when a version tag is pushed      |
| `CHANGELOG.md`               | Changes of every release, the source of the release notes       |

`dev` is the default branch and the target for PRs.

## Commands

**CMake** (the reference build):

```bash
cmake -S . -B build -DID3V2LIB_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

**Make**:

```bash
make test
```

**Memory errors** (AddressSanitizer):

```bash
cmake -S . -B build/asan -DID3V2LIB_BUILD_TESTS=ON -DCMAKE_C_FLAGS="-fsanitize=address -fsanitize-recover=address"
cmake --build build/asan
(cd build/asan/test && ASAN_OPTIONS=halt_on_error=0 ./main_test)
```

**Fuzzing** (needs clang with libFuzzer, which the one from Xcode doesn't have):

```bash
cmake -S . -B build/fuzz -DID3V2LIB_BUILD_FUZZERS=ON -DCMAKE_C_COMPILER=clang
cmake --build build/fuzz
./build/fuzz/fuzz/tag_fuzzer -max_total_time=60 -max_len=4096
```

**Leaks**, from the folder that contains `main_test`:

```bash
leaks --atExit -- ./main_test            # macOS
valgrind --leak-check=full ./main_test   # Linux
```

### Build traps

- **Never build the tests with `NDEBUG`.** It removes every `assert`, so everything passes. CMake undefines it for `main_test`, and `main_test.c` refuses to compile with it.
- **Run `main_test` from its own folder** when not using `ctest` or `make test`. The fixtures are opened through relative paths (`extra/file.mp3`).

## Core Principles

### Consistency First

Before implementing anything:

1. Search for existing examples of similar functionality
2. Study the implementation patterns
3. Follow the exact same patterns

A mediocre consistent solution beats a brilliant inconsistent one.

This holds **across modules**. Every frame type solves the same problems the same way: same `_new` / `_parse` / `_to_char_stream` / `_free` functions, same file split, same order. When adding a frame type, use an existing one as the reference (`text_frame` is the simplest) and deviate only where the ID3v2 spec forces it.

### Minimize Diffs

Keep changes as small as possible:

- Only modify what's necessary to accomplish the task
- Don't reformat or reorganize code you're not changing
- Preserve existing whitespace, ordering, and structure
- Avoid cosmetic changes that inflate the diff
- When implementing a feature, implement it fully, but choose the shape that produces the smallest diff. Don't extract variables, rename, or convert code forms as a side effect of adding behavior. A reviewer should see the feature as additions, not as churn in code whose behavior didn't change
- Be careful creating new files. Create one only when the code is substantial enough to stand on its own, like a new frame type

### Complete Work

1. Do the full implementation - don't leave work half-done
2. Find and update ALL related code
3. Clean up properly - remove old code, fix references
4. Test end-to-end: write the tag to a file, read it back and check the result

Places that are easy to forget:

- **New source or header file**: add it to the lists in `src/CMakeLists.txt` (or `test/CMakeLists.txt`). The Makefile finds sources by itself, so a missing entry only breaks CMake
- **New public header**: include it from `include/id3v2lib.h`
- **New frame type**: `Frame_parse`, `Frame_to_char_stream` and `ID3v2_Frame_free` in `src/modules/frame.c` all need a branch for it
- **Public API or build option changes**: update `README.md`
- **Changes to the public structs**: check `src/id3v2lib.compat.c`, which converts them to the old ones

### Minimize Surface Area

Expose only what is **actually consumed today**:

- Don't declare a function in a header unless another file uses it. If it's only needed in one file, make it `static`
- If only the library needs it, declare it in the `.private.h` header, not in `include/`
- Don't widen a function's parameter list or return value "in case" a future caller needs more. Add it when the caller actually exists
- Don't add public functions, options, or build flags that nothing currently uses

Why: everything in `include/` is a contract with projects we don't control.

### Don't Break the Public API

This is a published library, so prefer additions over changes:

- Don't rename, remove or change the signature of anything in `include/` unless the user explicitly asks for it
- Adding, removing or reordering fields in a public struct breaks programs linked against a shared build. Treat it as a breaking change
- Keep the compatibility layer working. Its functions don't get new features, but their signatures and behavior stay as they are
- When a breaking change is unavoidable, say so clearly in the PR description

### Be a Good Subproject

Other projects add this library with `add_subdirectory`:

- Prefix every CMake option with `ID3V2LIB_`. Options are global, so a generic name overrides the parent's
- Use `CMAKE_CURRENT_LIST_DIR`, never `CMAKE_SOURCE_DIR`, which points to the parent project
- Set compile options on our targets, never globally

## Code Style

### C

- C99 and the standard library only: no compiler extensions, no platform-specific headers, no new dependencies
- Formatting is defined in `.clang-format`. Run it only on the lines you touched, never on whole files
- Compare pointers explicitly: `tag == NULL`, not `!tag`
- Use `const` for parameters and locals that don't change
- Use early returns for guards, on a single line and without braces: `if (tag == NULL) return NULL;`. Everything else uses braces
- Cast `malloc` results and write the size explicitly, like the existing code does
- Use the length constants (`ID3v2_FRAME_HEADER_LENGTH`, `ID3v2_FRAME_ENCODING_LENGTH`, ...) instead of magic numbers
- Pass several related values as an `*Input` struct with designated initializers, like `ID3v2_TextFrameInput`
- Public headers have to compile as C++ too

### Naming

- Public functions, types and macros: `ID3v2_` prefix (`ID3v2_Tag_get_artist_frame`)
- Internal functions: no prefix (`Tag_parse`, `FrameList_add_frame`)
- Functions that work on a type start with its name: `Type_verb` (`TextFrame_new`, `CharStream_read`)
- Variables and files: `snake_case`
- Booleans: `is` or `has` prefix (`has_id3v2_tag`)
- Include guards: `id3v2lib_<module>_h` and `id3v2lib_<module>_private_h`
- Remove unused variables entirely

### Files

- Every source and header file starts with the license comment. Copy it from an existing file
- Include order: standard headers, then project headers, then the module's own header, separated by blank lines

### Comments

- Default to **no comment**. Before writing one, ask "is this clear just from reading the code?" If yes, don't write it
- Only comment the genuinely non-obvious: a detail of the ID3v2 spec, a surprising "why", a real gotcha, or who has to free something
- Focus on "why" not "what" - never restate what the code plainly does

### Blank Lines

Blank lines are meaningful: they separate distinct conceptual steps within a block, the way paragraph breaks separate ideas in prose.

- Inside a function body, insert a blank line between groups of statements that do different things
- Don't blank-line every statement - the point is to surface structure, not pad with whitespace

## Memory and Binary Data

### Ownership

- Every `_new` and `_parse` has a matching `_free`. Free on every path, including the early returns
- Frames and setters **copy** the data they receive. The caller keeps ownership of what it passed in
- `ID3v2_Tag_get_*_frame` returns a pointer that still belongs to the tag. Never free it
- `ID3v2_Tag_get_frames`, `ID3v2_Tag_get_comment_frames` and `ID3v2_Tag_get_apic_frames` return a new list of borrowed frames. Release it with `ID3v2_FrameList_unlink`, never with `ID3v2_FrameList_free`, which also frees the frames
- `ID3v2_to_unicode` returns the **same pointer** when the string already has a BOM, and a new allocation otherwise. Freeing both input and result can free the same memory twice
- Document it in the header when ownership isn't obvious from the function name

### Parsing

Tags come from files we don't control, so never trust a size read from one:

- Check every size and offset against what is left in the buffer before reading, copying or allocating
- `CharStream_read` clamps to the end of the stream. `CharStream_write`, `CharStream_slice` and `CharStream_seek` with `SEEK_SET` don't check anything
- Tag data isn't guaranteed to be null-terminated. Don't call `strlen` or `ID3v2_strlen` on it without a limit
- A malformed tag has to return `NULL` or skip the frame. It must never crash or call `exit`
- Cast to `unsigned char` before shifting or comparing bytes. Whether `char` is signed depends on the platform

### ID3v2 format

- Tag sizes are always syncsafe integers (7 bits per byte). Frame sizes are syncsafe in v2.4 and regular integers in v2.3. Anything that touches sizes needs to handle both versions, when reading **and** when writing
- `header->tag_size` excludes the 10 bytes of the tag header, but includes the 10 bytes of **each frame header**. Keep it in sync when adding, replacing or deleting frames
- Text is ISO-8859-1 or UTF-8 (one null byte at the end), or UTF-16 (two null bytes). UTF-8 and UTF-16 without a BOM only exist in v2.4, and the encoding of the file has to be kept when saving. Use `ID3v2_strlen` and `ID3v2_strlent` instead of `strlen` for anything that may be either
- When in doubt, check the spec (https://id3.org) instead of guessing from the existing code

## Testing

- Every bug fix and feature comes with a test that fails without the change
- Follow the existing structure: one `*_test.c` per area, its `*_test_main()` called from `main_test.c`, and the helpers in `assertion_utils.c`
- Never modify the fixtures in `test/extra/`. Clone them with `clone_file` and remove the copy at the end
- Cover both encodings (ISO and UTF-16), an empty tag and a file without a tag whenever they apply
- Run the tests with AddressSanitizer after touching anything that allocates, copies or parses. It has to finish without errors

## Problem-Solving

- Don't take shortcuts - fix root causes
- Ask "why isn't this working?" not "how do I work around this?"
- If a size is off by a few bytes, find out which field is missing. Never pad a buffer to make a crash go away

## Reviewing Code

- Trace the complete flow before flagging anything, from where a value is created to where it's consumed
- Verify every issue: reproduce it, or point to the exact input that triggers it
- Better to find 2-3 real issues than 10 false positives
- Pay special attention to buffer sizes, ownership, integer overflows and public API changes

## Agent Behavior

### **ANSWER LIKE A TEAMMATE — THIS IS THE MOST IMPORTANT RULE IN THIS FILE**

# **Give the conclusion. Not the derivation. Not the caveats. Not the offer to help.**

Violating this makes the agent actively painful to work with. It is not a style preference — it is the difference between a useful teammate and one the user has to fight to get an answer out of.

**The test:** would a competent colleague, asked this in person, say what you are about to say? If asked "would this impact performance?", they say "no, negligible." They do NOT recite byte counts, per-function breakdowns, or a walkthrough of their reasoning. If the user wants the reasoning, they ask. Follow-ups are cheap.

**Rules — follow to the letter:**

- **A yes/no question gets yes or no as the FIRST WORD.** Not "Strictly as asked:", not "That's a fair question", not a preamble of any kind
- **Do the thinking in the scratchpad, not in the reply.** Calculations, comparisons, option surveys, trade-off matrices — draft them in the scratchpad directory and report only the conclusion that came out
- **Include a detail ONLY if it changes the decision being made.** If it doesn't change what the user does next, it does not go in the reply. This is a hard filter, not a soft preference
- **Do not append caveats, warnings, migration notes, or "one thing worth noting."** If it were decision-relevant it would be the answer; if it isn't, it's noise
- **Do not close by offering to do work that wasn't asked for.** No "want me to fix that?", no "say the word and I'll…". If the user wants it done, they say so
- **When the user asks the same question twice, the answer got worse the first time — shorten it, don't re-explain.** Repeating a question is a signal that the previous reply failed, not that it needed more detail
- **Never re-litigate a decision the user has already made.** They asked a question about their chosen direction; answer that question

**Why:** long answers bury the conclusion, and the user has to dig through the padding to find the one sentence they needed.

### Verify Before Objecting

When the user proposes a design change, implement it. Don't open with a list of obstacles.

- If something genuinely blocks it, **read the code that would make it true first** — the header, the call sites, the spec — then state it as a checked fact with a file reference
- Never speculate a cost or a blocker and present it as one. An unverified concern is not worth raising
- Raise at most the one decision that actually changes the work; skip the survey of alternatives
- Default to "yes, and here's the implementation", not "yes, but consider…"

### **NEVER run modifying git commands**

# **NEVER NEVER NEVER perform a modifying git operation.**

**Read-only git only.** Forget about `git commit`, `git add`, `git stash`, `git reset`, `git checkout`, `git restore`, `git rm`, `git mv`, `git push`, `git pull`, `git merge`, `git rebase`, `git cherry-pick`, `git branch -d/-D`, `git clean`, or any other command that writes to the index, working tree, refs, or remote.

**Allowed:** `git status`, `git diff`, `git log`, `git show`, `git blame`, `git ls-files`, and other read-only inspection.

**Only exception:** the user explicitly tells you to run a specific modifying command, or asks for something that requires it, like opening a PR. Approval is per-command and per-context — "yes commit this" does not authorize future commits, and harness permission rules do not override this.

Even "reversible" commands like `git stash` are forbidden by default — they take in-flight work off the working tree and can strand changes in the stash list if anything intervenes.

### Commits and Pull Requests

When the user asks for one:

- Commit messages are a short imperative sentence: `Fix CMake usage as a subproject`. No `feat:` or `fix:` prefixes, this repo doesn't use them
- Base the message and the PR description on the actual diff, not on the conversation
- PRs target `dev`. Say what changed, why, and how it was tested
- No attribution lines, neither in commits nor in PR descriptions

### Releases

Only when the user asks for one. `dev` has what will be released, `master` always points to the last release, and tags are the bare version (`2.2`, no `v`).

1. In a PR to `dev`: set the version in `CMakeLists.txt` and in the compile example of `README.md`, and add the section of the new version to `CHANGELOG.md`, written for users of the library and based on the PRs merged since the last tag
2. Once it's merged and CI is green on `dev`, fast-forward `master` to it: `git push origin origin/dev:master`
3. Tag that commit and push the tag: `git tag -a 2.2 -m "id3v2lib 2.2" origin/master && git push origin 2.2`

The tag starts `release.yml`, which runs the whole CI again, checks that the tag is the version in `CMakeLists.txt` and creates the GitHub Release with the notes from `CHANGELOG.md`. Never create the release by hand, and never move a tag that was already pushed.

### Selected Text

When the user provides selected text from a file:

- Treat it as context indicating focus area
- Always read the entire file for full understanding
