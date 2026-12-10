using System.Collections.Generic;
using System.Text.Json.Serialization;

namespace TizenYouTube.Native.Models
{
    public sealed class FeedResponse
    {
        [JsonPropertyName("shelves")] public List<ShelfItem> Shelves { get; set; } = new();
        [JsonPropertyName("error")] public string? Error { get; set; }
    }

    public sealed class ShelfItem
    {
        [JsonPropertyName("title")] public string Title { get; set; } = string.Empty;
        [JsonPropertyName("items")] public List<VideoItem> Items { get; set; } = new();
    }

    public sealed class VideoItem
    {
        [JsonPropertyName("videoId")] public string VideoId { get; set; } = string.Empty;
        [JsonPropertyName("title")] public string Title { get; set; } = string.Empty;
        [JsonPropertyName("channel")] public string Channel { get; set; } = string.Empty;
        [JsonPropertyName("duration")] public string Duration { get; set; } = string.Empty;
        [JsonPropertyName("thumbnail")] public string Thumbnail { get; set; } = string.Empty;
    }
}
