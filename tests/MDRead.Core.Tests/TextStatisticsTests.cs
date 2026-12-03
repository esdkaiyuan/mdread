using MDRead.Core.Documents;
using Xunit;

namespace MDRead.Core.Tests;

public class TextStatisticsTests
{
    [Fact]
    public void AWordIsARunOfLettersAndNumbers()
    {
        var (words, characters) = TextStatistics.Count("one two three");

        Assert.Equal(3, words);
        Assert.Equal(13, characters);
    }

    [Fact]
    public void PunctuationSeparatesWordsRatherThanEndingThem()
    {
        Assert.Equal(2, TextStatistics.Count("a-b").Words);
        Assert.Equal(3, TextStatistics.Count("one.two,three").Words);
    }

    [Fact]
    public void AnApostropheCountsAsASeparator()
    {
        // "don't" is two words here, because the apostrophe is not a letter or
        // a number. It was two words before this rule was written out by hand
        // as well, so the count has not moved.
        Assert.Equal(2, TextStatistics.Count("don't").Words);
    }

    [Fact]
    public void EmptyTextHasNoWords()
    {
        var (words, characters) = TextStatistics.Count(string.Empty);

        Assert.Equal(0, words);
        Assert.Equal(0, characters);
    }

    [Fact]
    public void LineEndingsCountAsCharactersButNotAsWords()
    {
        var (words, characters) = TextStatistics.Count("a\nb");

        Assert.Equal(2, words);
        Assert.Equal(3, characters);
    }

    [Fact]
    public void NumbersInsideLettersArePartOfTheSameWord()
    {
        Assert.Equal(1, TextStatistics.Count("md2read").Words);
        Assert.Equal(2, TextStatistics.Count("2026 plan").Words);
    }

    [Fact]
    public void NonLatinTextIsCountedTheSameWay()
    {
        var (words, characters) = TextStatistics.Count("你好 世界");

        Assert.Equal(2, words);
        Assert.Equal(5, characters);
    }
}
