using System;
using System.Collections.Generic;
using System.Linq;
using System.Text.Json;
using System.Threading.Tasks;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Native;
using TizenYouTube.Native.Models;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Screens
{
    public sealed class MusicPlayerScreen : View, IFocusZone
    {
        private readonly CoreService _core;
        private readonly ImageView _coverArt;
        private readonly TextLabel _songTitle;
        private readonly TextLabel _artistLabel;
        private readonly TextLabel _prevLyric;
        private readonly TextLabel _currLyric;
        private readonly TextLabel _nextLyric;
        private readonly Timer _syncTimer;

        private List<LyricLine> _lyrics = new();
        private bool _isPaused = false;

        public MusicPlayerScreen(CoreService core)
        {
            _core = core;
            Position = new Position(YouTubeTVTheme.ContentStartX, 0);
            Size = new Size(YouTubeTVTheme.ScreenWidth - YouTubeTVTheme.ContentStartX, YouTubeTVTheme.ScreenHeight);
            BackgroundColor = new Color(0.04f, 0.04f, 0.06f, 1.0f);

            _coverArt = new ImageView
            {
                Position = new Position(80, 180),
                Size = new Size(480, 480),
                CornerRadius = 20.0f,
                BackgroundColor = YouTubeTVTheme.Surface
            };

            _songTitle = new TextLabel("Select a track")
            {
                Position = new Position(80, 696),
                Size = new Size(480, 56),
                PointSize = 32.0f,
                Ellipsis = true,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            _artistLabel = new TextLabel("")
            {
                Position = new Position(80, 756),
                Size = new Size(480, 38),
                PointSize = 22.0f,
                Ellipsis = true,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            _prevLyric = MakeLyricLabel(280, 28.0f, new Color(1f, 1f, 1f, 0.35f));
            _currLyric = MakeLyricLabel(400, 42.0f, Color.White);
            _nextLyric = MakeLyricLabel(540, 28.0f, new Color(1f, 1f, 1f, 0.45f));

            Add(_coverArt);
            Add(_songTitle);
            Add(_artistLabel);
            Add(_prevLyric);
            Add(_currLyric);
            Add(_nextLyric);

            _syncTimer = new Timer(200);
            _syncTimer.Tick += OnLyricTick;
        }

        private static TextLabel MakeLyricLabel(float y, float pt, Color color) => new()
        {
            Position = new Position(640, y),
            Size = new Size(1040, 110),
            PointSize = pt,
            MultiLine = true,
            TextColor = color
        };

        public async void PlayTrackAsync(VideoItem track)
        {
            _songTitle.Text = track.Title;
            _artistLabel.Text = track.Channel;
            if (!string.IsNullOrEmpty(track.Thumbnail)) _coverArt.ResourceUrl = track.Thumbnail;

            _prevLyric.Text = "";
            _currLyric.Text = "Loading lyrics...";
            _nextLyric.Text = "";

            var playerTask = _core.GetPlayerAsync(track.VideoId);
            var lyricsTask = Task.Run(() =>
                JsonSerializer.Deserialize<LyricsResponse>(
                    CoreBridge.GetLyricsRawJson(track.Title, track.Channel),
                    new JsonSerializerOptions { PropertyNameCaseInsensitive = true }) ?? new LyricsResponse());

            var player = await playerTask;
            var lyricsResp = await lyricsTask;
            _lyrics = lyricsResp.Lines;

            if (_lyrics.Count == 0) _currLyric.Text = "No synced lyrics found.";

            var audio = player.Streams
                .Where(s => s.MimeType.StartsWith("audio/"))
                .OrderByDescending(s => s.Bitrate)
                .FirstOrDefault();

            if (audio != null)
            {
                int aCodec = audio.MimeType.Contains("opus") ? 5 : 4;
                _isPaused = false;
                CoreBridge.tvcore_player_start("", 0, audio.Url, aCodec);
                _syncTimer.Start();
            }
        }

        private bool OnLyricTick(object source, Timer.TickEventArgs e)
        {
            if (_lyrics.Count == 0) return true;
            long posMs = CoreBridge.tvcore_player_position_ms();

            int active = -1;
            for (int i = 0; i < _lyrics.Count; i++)
            {
                if (_lyrics[i].TimeMs <= posMs) active = i;
                else break;
            }

            if (active >= 0)
            {
                _prevLyric.Text = active > 0 ? _lyrics[active - 1].Text : "";
                _currLyric.Text = _lyrics[active].Text;
                _nextLyric.Text = (active + 1 < _lyrics.Count) ? _lyrics[active + 1].Text : "";
            }
            return true;
        }

        public void StopPlayback() { _syncTimer.Stop(); CoreBridge.tvcore_player_stop(); }
        public void OnFocusEntered() { }
        public void OnFocusExited() => StopPlayback();

        public bool HandleKey(TvFocusDirection dir)
        {
            if (dir == TvFocusDirection.Enter)
            {
                if (_isPaused) { CoreBridge.tvcore_player_resume(); _isPaused = false; }
                else { CoreBridge.tvcore_player_pause(); _isPaused = true; }
                return true;
            }
            if (dir == TvFocusDirection.Left || dir == TvFocusDirection.Back)
            {
                StopPlayback();
                return false;
            }
            return true;
        }
    }
}
