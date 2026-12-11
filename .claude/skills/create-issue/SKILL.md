---
name: create-issue
description: Create well-structured GitHub issues for id3v2lib. Use when the user asks to create a GitHub issue or wants to document a bug, feature request or task.
---

# Create Issue

Write issues that someone who doesn't know the code can understand and someone who does can start working on. Keep them short and skip the corporate language.

## Before Writing

1. Search for duplicates, closed ones included:

```bash
gh issue list --repo larsbs/id3v2lib --state all --search "<keywords>"
```

2. For a bug, reproduce it first. If you can't, say so in the issue
3. Define the scope: what's in and what's out

## Title

A clear statement that starts with a verb: `Fix corrupted file when writing an untouched tag`, `Add support for binary frames`.

## Template for Bugs

````markdown
## Problem

<!-- What happens and what should happen instead, from the point of view of someone using the library -->

## How to Reproduce

<!-- The smallest program that shows it, and what the file needs to contain -->

```c

```

## Cause

<!-- Only if it's known: file, function and why it happens -->

## Environment

<!-- Version or commit, compiler, platform, and ID3v2 version of the tag, when they matter -->
````

## Template for Features

```markdown
## Overview

<!-- What can't be done today and who needs it -->

## Proposal

- [ ] <!-- Specific and verifiable requirement -->

## API

<!-- New public functions or types, following the naming in AGENTS.md. Mention it if anything existing changes -->
```

## Labels

Check the existing labels and use only those:

```bash
gh label list --repo larsbs/id3v2lib
```

## Create It

Show the title and the body to the user, and create the issue once they agree:

```bash
gh issue create --repo larsbs/id3v2lib --title "<title>" --label "<label>" --body-file <file>
```

## DON'T

- Attach audio files or tags from the user's own library without asking. They can contain personal data and copyrighted content
- Present a suspected cause as a confirmed one
- Mix several bugs in the same issue
- Use vague requirements like "improve parsing"
