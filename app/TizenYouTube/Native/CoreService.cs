using System.Text.Json;
using System.Threading.Tasks;
using TizenYouTube.Native.Models;

namespace TizenYouTube.Native
{
    public sealed class CoreService
    {
        private static readonly JsonSerializerOptions JsonOpts = new()
        {
            PropertyNameCaseInsensitive = true
        };

        public Task<FeedResponse> GetHomeAsync() => Task.Run(() =>
            JsonSerializer.Deserialize<FeedResponse>(CoreBridge.GetHomeRawJson(), JsonOpts) ?? new FeedResponse());

        public Task<FeedResponse> SearchAsync(string query) => Task.Run(() =>
            JsonSerializer.Deserialize<FeedResponse>(CoreBridge.SearchRawJson(query), JsonOpts) ?? new FeedResponse());

        public Task<FeedResponse> BrowseAsync(string browseId, string paramsStr = "") => Task.Run(() =>
            JsonSerializer.Deserialize<FeedResponse>(CoreBridge.BrowseRawJson(browseId, paramsStr), JsonOpts) ?? new FeedResponse());

        public Task<PlayerResponse> GetPlayerAsync(string videoId) => Task.Run(() =>
            JsonSerializer.Deserialize<PlayerResponse>(CoreBridge.GetPlayerRawJson(videoId), JsonOpts) ?? new PlayerResponse());

        public Task<SponsorBlockResponse> GetSponsorBlockAsync(string videoId) => Task.Run(() =>
            JsonSerializer.Deserialize<SponsorBlockResponse>(CoreBridge.GetSponsorBlockRawJson(videoId), JsonOpts) ?? new SponsorBlockResponse());
    }
}
