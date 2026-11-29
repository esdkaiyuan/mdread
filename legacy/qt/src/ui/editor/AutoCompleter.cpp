#include "AutoCompleter.h"

namespace mdread {

AutoCompleter::AutoCompleter(QWidget *parent)
    : QCompleter(parent)
{
    m_model = new QStringListModel(this);
    setModel(m_model);
    setCaseSensitivity(Qt::CaseInsensitive);
    setCompletionMode(QCompleter::PopupCompletion);
    buildWordList();
}

void AutoCompleter::buildWordList()
{
    m_markdownKeywords = {
        "```", "```cpp", "```python", "```javascript", "```java",
        "```json", "```html", "```css", "```bash", "```sql",
        "```typescript", "```rust", "```go", "```yaml", "```xml",
        "- [ ] ", "- [x] ",
        "$$\n\n$$", "```mermaid\n\n```",
        "[TOC]", "---",
        ":smile:", ":thumbsup:", ":heart:", ":star:", ":warning:",
        ":info:", ":check:", ":x:", ":rocket:", ":fire:"
    };
    m_model->setStringList(m_markdownKeywords);
}

void AutoCompleter::updateCompletions(const QString &prefix)
{
    Q_UNUSED(prefix);
    // In future: dynamically add document headings, file references, etc.
}

} // namespace mdread
