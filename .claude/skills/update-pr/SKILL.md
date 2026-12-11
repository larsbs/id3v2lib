---
name: update-pr
description: Update the title and description of an id3v2lib PR based on its actual changes. Use when given a GitHub PR URL or number to generate a comprehensive description.
---

# Update PR Description

## Step 1: Get the PR

```bash
gh pr view <number> --repo larsbs/id3v2lib --json title,body,commits,baseRefName,headRefName,author
gh pr diff <number> --repo larsbs/id3v2lib
```

If the PR belongs to another contributor, show the new title and description to the user before changing anything.

## Step 2: Analyze the Changes

Read the whole diff and look for:

- Changes to the public API in `include/`, or to the compatibility layer
- Changes to what gets read from or written to files
- Changes to the build (CMake options, Makefile, new files)
- Bug fixes, and what triggered each bug
- New or missing tests

## Step 3: Update the Description

Fill this template with what the diff does and keep the headings as they are. Drop `Notes` if there is nothing to say there.

```markdown
# Summary

<!-- 1-2 sentences -->

## What Changed

-

## Notes

<!-- Breaking changes, decisions a reviewer should know about, anything left out on purpose -->

-

## What to Test

<!-- Commands or steps to verify the PR, and what was already tested and on which platform -->

-
```

Keep the references to issues (`Fixes #12`) and the images from the current description.

```bash
gh pr edit <number> --repo larsbs/id3v2lib --body-file <file>
```

## Step 4: Update the Title

A short imperative sentence that says what the diff does, without prefixes: `Fix CMake usage as a subproject`.

```bash
gh pr edit <number> --repo larsbs/id3v2lib --title "<title>"
```

## Step 5: Check the README

If the PR changes the public API or the build options and `README.md` doesn't reflect it, tell the user.

## DON'T

- Copy the commit messages as the description
- Describe changes you haven't seen in the diff
- Claim something was tested if it wasn't
- Write vague testing steps like "test the feature"
- Forget to mention breaking changes
