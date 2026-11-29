# MDRead

A Markdown editor that stays out of the way. This file exists to check that every
surface of the interface renders: headings, lists, code, quotes and tables.

## Why another editor

Because the ones I tried either hid the source or the formatting. **Here both are
visible at once**, and the preview is drawn with the same widgets as the rest of
the app, so it looks right on every platform.

### What it handles

- Headings, of course
- **Bold**, *italic* and ~~strikethrough~~
- `inline code` and fenced blocks
- Tables, quotes, task lists

### Task list

- [x] Editor with line numbers
- [x] Live preview
- [ ] Export to PDF

## A code block

```csharp
public static string Greet(string name)
{
    return $"Hello, {name}.";
}
```

## A table

| Command | Shortcut | What it does |
| --- | --- | --- |
| Save | Ctrl+S | Writes the file back |
| Export | Ctrl+E | Produces a standalone page |
| Search | Ctrl+F | Finds text in the folder |

## A quote

> Simplicity is a prerequisite for reliability.
> — Edsger Dijkstra

---

That is the whole surface. Everything above is rendered from Markdown source
without a browser engine in sight.
