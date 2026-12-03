using MDRead.Core.Documents;
using Xunit;

namespace MDRead.Core.Tests;

public class UntitledNamingTests
{
    [Fact]
    public void TheFirstBufferIsJustTheLabel()
    {
        Assert.Equal("Untitled", UntitledNaming.Next("Untitled", []));
    }

    [Fact]
    public void TheSecondBufferTakesTheSecondNumber()
    {
        Assert.Equal("Untitled 2", UntitledNaming.Next("Untitled", ["Untitled"]));
    }

    [Fact]
    public void ANameThatWasSavedToDiskIsGivenBack()
    {
        // "Untitled 2" was saved to a file, so it is no longer an untitled
        // buffer and its number is free again.
        Assert.Equal("Untitled 2", UntitledNaming.Next("Untitled", ["Untitled"]));
    }

    [Fact]
    public void TheLowestFreeNumberIsUsed()
    {
        Assert.Equal("Untitled 3", UntitledNaming.Next("Untitled", ["Untitled", "Untitled 2"]));
    }

    [Fact]
    public void AHoleInTheSequenceIsFilled()
    {
        // "Untitled 2" is gone; the next buffer takes its number rather than
        // moving on to 3 and leaving a hole.
        Assert.Equal("Untitled 2", UntitledNaming.Next("Untitled", ["Untitled", "Untitled 3"]));
    }

    [Fact]
    public void TheLabelIsUsedInTheUsersLanguage()
    {
        Assert.Equal("未命名", UntitledNaming.Next("未命名", []));
        Assert.Equal("未命名 2", UntitledNaming.Next("未命名", ["未命名"]));
    }

    [Fact]
    public void TheSequenceNeverRunsOut()
    {
        var taken = new List<string> { "Untitled", "Untitled 2", "Untitled 3" };

        var name = UntitledNaming.Next("Untitled", taken);

        Assert.Equal("Untitled 4", name);
    }

    [Fact]
    public void SavingABufferGivesItsNumberBack()
    {
        var directory = Directory.CreateTempSubdirectory("mdread-untitled");
        try
        {
            var path = Path.Combine(directory.FullName, "notes.md");

            var first = new MarkdownDocument(displayName: UntitledNaming.Next("Untitled", []));
            var second = new MarkdownDocument(
                displayName: UntitledNaming.Next("Untitled", [first.DisplayName]));

            Assert.Equal("Untitled", first.DisplayName);
            Assert.Equal("Untitled 2", second.DisplayName);

            // Saving it turns the buffer into a file, and the number it was
            // holding goes back to the pool.
            Assert.True(second.Save(path));
            Assert.False(second.IsUntitled);
            Assert.Equal("notes.md", second.DisplayName);

            var third = new MarkdownDocument(
                displayName: UntitledNaming.Next("Untitled", [first.DisplayName]));

            Assert.Equal("Untitled 2", third.DisplayName);
        }
        finally
        {
            directory.Delete(recursive: true);
        }
    }
}
