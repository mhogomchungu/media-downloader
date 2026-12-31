# Workflows

`actions.lock` lists the commit of every action these workflows use, and each action has to be in it for the workflow to run.
After adding a workflow or changing a `uses:` line, regenerate it and commit it with the change:

```console
gh extension install github/gh-actions-lock
gh actions-lock
```
