namespace MDRead.Core.Documents;

/// <summary>
/// Names for the empty buffers that have never been saved to disk.
/// </summary>
public static class UntitledNaming
{
    /// <summary>
    /// The name for the next empty buffer.
    /// </summary>
    /// <remarks>
    /// The numbers go to the buffers that are actually open, rather than to a
    /// counter that only ever goes up. Saving "Untitled 2" to a file gives that
    /// number back, so the sequence has no holes in it.
    /// </remarks>
    /// <param name="label">The word the name is built from, in the user's language.</param>
    /// <param name="takenNames">The names already in use by open buffers.</param>
    public static string Next(string label, IEnumerable<string> takenNames)
    {
        ArgumentException.ThrowIfNullOrEmpty(label);
        ArgumentNullException.ThrowIfNull(takenNames);

        var taken = new HashSet<string>(takenNames, StringComparer.Ordinal);

        // One more candidate than there are names in use is always enough: at
        // most one name per open buffer can be taken.
        for (var i = 1; i <= taken.Count + 1; i++)
        {
            var candidate = i == 1 ? label : $"{label} {i}";
            if (!taken.Contains(candidate))
                return candidate;
        }

        return label;
    }
}
