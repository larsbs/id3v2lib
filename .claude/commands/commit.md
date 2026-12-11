# Commit changes

- Analyze staged changes and create a commit message.
- DO NOT output ANYTHING, focus on just the task.
- DO NOT stage anything else. If nothing is staged, say so and stop.
- DO NOT run `git status` after the commit.

## Steps

1. Run `git diff --cached` to review ONLY staged changes
2. Create a descriptive commit message based ONLY on staged changes
   2.1. Use a short imperative sentence that starts with a capital letter: `Fix mem leak when deleting frames`
   2.2. Do NOT use `feat:`, `fix:` or any other prefix
   2.3. Use a SINGLE LINE commit message unless EXTREMELY NECESSARY
   2.4. Try to keep it under 80 characters long
   2.5. Focus only on what happened, no reasoning behind why
   2.6. Do NOT analyze or mention any unstaged changes or other files
3. Commit
