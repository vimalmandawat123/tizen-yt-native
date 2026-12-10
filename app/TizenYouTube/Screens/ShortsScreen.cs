using System;
using System.Collections.Generic;
using System.Linq;
using System.Threading.Tasks;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Native;
using TizenYouTube.Native.Models;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Screens
{
    public sealed class ShortsScreen : View, IFocusZone
    {
        private readonly CoreService _core;
        private readonly TextLabel _titleLabel;
        private readonly TextLabel _channelLabel;
        private readonly TextLabel _counterLabel;
        private readonly List<VideoItem> _reels = new();
        private int _currentIndex = 0;
        private bool _isPaused = false;

        public ShortsScreen(CoreService core)
        {
            _core = core;
            Position = new Position(0, 0, 0);
            Size = new Size(YouTubeTVTheme.ScreenWidth, YouTubeTVTheme.ScreenHeight, 0);
            BackgroundColor = Color.Transparent;

            var leftPillar = new View { Position = new Position(0, 0, 0), Size = new Size(656, 1080, 0), BackgroundColor = YouTubeTVTheme.Background };
            var rightPillar = new View { Position = new Position(1264, 0, 0), Size = new Size(656, 1080, 0), BackgroundColor = YouTubeTVTheme.Background };

            _titleLabel = new TextLabel("Loading Shorts...")
            {
                Position = new Position(1304, 680, 0),
                Size = new Size(560, 120, 0),
                PointSize = 28.0f,
                MultiLine = true,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            _channelLabel = new TextLabel
            {
                Position = new Position(1304, 820, 0),
                Size = new Size(560, 44, 0),
                PointSize = 22.0f,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            _counterLabel = new TextLabel("Use ▲ / ▼ for next Short")
            {
                Position = new Position(1304, 920, 0),
                Size = new Size(560, 36, 0),
                PointSize = 18.0f,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            Add(leftPillar);
            Add(rightPillar);
            Add(_titleLabel);
            Add(_channelLabel);
            Add(_counterLabel);
        }

        public async void LoadShortsAsync()
        {
            FeedResponse resp = await _core.BrowseAsync("FEshorts");
            _reels.Clear();
            foreach (var shelf in resp.Shelves) _reels.AddRange(shelf.Items);

            if (_reels.Count > 0)
            {
                _currentIndex = 0;
                await PlayCurrentReelAsync();
            }
            else
            {
                _titleLabel.Text = "No Shorts available.";
            }
        }

        private async Task PlayCurrentReelAsync()
        {
            var item = _reels[_currentIndex];
            _titleLabel.Text = item.Title;
            _channelLabel.Text = item.Channel;
            _counterLabel.Text = $"Short {_currentIndex + 1} / {_reels.Count}  •  ▲ / ▼ to switch";

            var player = await _core.GetPlayerAsync(item.VideoId);
            var video = player.Streams.Where(s => s.MimeType.StartsWith("video/")).OrderByDescending(s => s.Height).FirstOrDefault();
            var audio = player.Streams.Where(s => s.MimeType.StartsWith("audio/")).OrderByDescending(s => s.Bitrate).FirstOrDefault();

            if (video != null && audio != null)
            {
                int vCodec = video.MimeType.Contains("vp9") ? 2 : 1;
                int aCodec = audio.MimeType.Contains("opus") ? 5 : 4;
                _isPaused = false;
                CoreBridge.tvcore_player_start(video.Url, vCodec, audio.Url, aCodec);
            }
        }

        public void StopPlayback() => CoreBridge.tvcore_player_stop();
        public void OnFocusEntered() { }
        public void OnFocusExited() => StopPlayback();

        public bool HandleKey(TvFocusDirection dir)
        {
            switch (dir)
            {
                case TvFocusDirection.Down:
                    if (_currentIndex < _reels.Count - 1) { _currentIndex++; _ = PlayCurrentReelAsync(); }
                    return true;
                case TvFocusDirection.Up:
                    if (_currentIndex > 0) { _currentIndex--; _ = PlayCurrentReelAsync(); }
                    return true;
                case TvFocusDirection.Enter:
                    if (_isPaused) { CoreBridge.tvcore_player_resume(); _isPaused = false; }
                    else { CoreBridge.tvcore_player_pause(); _isPaused = true; }
                    return true;
                case TvFocusDirection.Left:
                case TvFocusDirection.Back:
                    StopPlayback();
                    return false;
                default:
                    return true;
            }
        }
    }
}
