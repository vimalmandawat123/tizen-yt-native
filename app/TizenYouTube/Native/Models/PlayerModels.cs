using System.Collections.Generic;
using System.Text.Json.Serialization;

namespace TizenYouTube.Native.Models
{
    public sealed class PlayerResponse
    {
        [JsonPropertyName("videoId")] public string VideoId { get; set; } = string.Empty;
        [JsonPropertyName("title")] public string Title { get; set; } = string.Empty;
        [JsonPropertyName("author")] public string Author { get; set; } = string.Empty;
        [JsonPropertyName("lengthSeconds")] public string LengthSeconds { get; set; } = "0";
        [JsonPropertyName("isLive")] public bool IsLive { get; set; }
        [JsonPropertyName("streams")] public List<StreamFormat> Streams { get; set; } = new();
    }

    public sealed class StreamFormat
    {
        [JsonPropertyName("itag")] public int Itag { get; set; }
        [JsonPropertyName("mimeType")] public string MimeType { get; set; } = string.Empty;
        [JsonPropertyName("bitrate")] public int Bitrate { get; set; }
        [JsonPropertyName("width")] public int Width { get; set; }
        [JsonPropertyName("height")] public int Height { get; set; }
        [JsonPropertyName("fps")] public int Fps { get; set; }
        [JsonPropertyName("url")] public string Url { get; set; } = string.Empty;

        public string Label => Height > 0 ? $"{Height}p{(Fps > 30 ? Fps.ToString() : "")}" : "Audio";
    }

    public sealed class SponsorBlockResponse
    {
        [JsonPropertyName("segments")] public List<SponsorSegment> Segments { get; set; } = new();
    }

    public sealed class SponsorSegment
    {
        [JsonPropertyName("category")] public string Category { get; set; } = "sponsor";
        [JsonPropertyName("startMs")] public long StartMs { get; set; }
        [JsonPropertyName("endMs")] public long EndMs { get; set; }
    }
}
