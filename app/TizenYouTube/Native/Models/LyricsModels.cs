using System.Collections.Generic;
using System.Text.Json.Serialization;

namespace TizenYouTube.Native.Models
{
    public sealed class LyricsResponse
    {
        [JsonPropertyName("synced")] public bool Synced { get; set; }
        [JsonPropertyName("lines")] public List<LyricLine> Lines { get; set; } = new();
    }

    public sealed class LyricLine
    {
        [JsonPropertyName("timeMs")] public long TimeMs { get; set; }
        [JsonPropertyName("text")] public string Text { get; set; } = string.Empty;
    }
}
