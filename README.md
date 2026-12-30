# Wombat - Stack Your Shit

A todo.txt app and Plasma widget for KDE.

Your todo.txt file stays the only source of truth.
Wombat shows it, filters it, sorts it and lets you reorder it.
It never hides data in a database.

## Status

Early development.
Nothing is usable yet.
The specs in `openspec/` describe what is planned.

## Planned features

- Kirigami desktop app and Plasma 6 widget sharing one core.
- Filter by lists, projects and contexts.
- Sort by creation date, due date, description, priority or the order in the file.
- Manual reordering that is written back to the file.
- External changes (edit, delete, trash, mv) show up immediately.
- Several todo.txt files, each with its paired done.txt.
- Lines you did not touch stay byte-for-byte identical.

## Requirements

- Linux (x86_64 or aarch64) with KDE Plasma 6.
- Nix with flakes for the development environment.

macOS and Windows are not supported.

## Development

```sh
nix develop
task check
```

See `CONTRIBUTING.md` for the workflow.

## License

Not decided yet.
