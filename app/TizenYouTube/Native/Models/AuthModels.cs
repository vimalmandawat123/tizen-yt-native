using System.Text.Json.Serialization;

namespace TizenYouTube.Native.Models
{
    public sealed class DeviceCodeResponse
    {
        [JsonPropertyName("deviceCode")] public string DeviceCode { get; set; } = string.Empty;
        [JsonPropertyName("userCode")] public string UserCode { get; set; } = string.Empty;
        [JsonPropertyName("verificationUrl")] public string VerificationUrl { get; set; } = "https://www.google.com/device";
        [JsonPropertyName("interval")] public int Interval { get; set; } = 5;
        [JsonPropertyName("error")] public string? Error { get; set; }
    }

    public sealed class AuthPollResponse
    {
        [JsonPropertyName("status")] public string Status { get; set; } = "pending";
        [JsonPropertyName("error")] public string? Error { get; set; }
    }
}
