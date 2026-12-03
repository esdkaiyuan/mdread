namespace MDRead.Core.Documents;

/// <summary>
/// Counts the words and the characters in a document.
/// </summary>
/// <remarks>
/// It lives here rather than in the window because it is a rule about text, not
/// about the interface, and because a rule that can be tested is a rule that
/// stays true.
/// </remarks>
public static class TextStatistics
{
    /// <summary>
    /// Counts the words and the characters.
    /// </summary>
    /// <remarks>
    /// A word is a run of letters and numbers, which is the same rule the old
    /// regular expression used: a letter or a number inside a run is part of
    /// the word, anything else ends it. Punctuation, spaces and line endings
    /// separate words rather than forming them.
    /// </remarks>
    /// <param name="text">The text to count.</param>
    /// <returns>The number of words and the number of characters.</returns>
    public static (int Words, int Characters) Count(string text)
    {
        var words = 0;
        var inWord = false;

        foreach (var c in text)
        {
            if (IsWordCharacter(c))
            {
                if (!inWord)
                {
                    words++;
                    inWord = true;
                }
            }
            else
            {
                inWord = false;
            }
        }

        return (words, text.Length);
    }

    /// <summary>
    /// Whether a character can be part of a word. Letters and numbers of every
    /// kind count, which is what the regular expression it replaced matched.
    /// </summary>
    private static bool IsWordCharacter(char c) => char.IsLetter(c) || char.IsNumber(c);
}
