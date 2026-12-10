using System;
using System.Collections.Generic;
using System.Linq;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Components;
using TizenYouTube.Native;
using TizenYouTube.Native.Models;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Screens
{
    public sealed class PlayerScreen : View, IFocusZone
    {
        private const float BarWidth = 1720f;
        private readonly CoreService _core;
        private readonly View _osdLayer;
        private readonly TextLabel _titleLabel;
        private readonly TextLabel _channelLabel;
        private readonly TextLabel _timeLabel;
        private readonly TextLabel _toastLabel;
        private readonly View _seekTrack;
        private readonly View _seekFill;
        private readonly View _sbSegmentLayer;
        private readonly SubtitleOverlay _subtitles;
        private readonly SideDrawer _sideDrawer;
        private readonly Timer _pollTimer;

        private PlayerResponse? _currentPlayer;
        private List<StreamFormat> _videoStreams = new();
        private StreamFormat? _audioStream;
        private List<SponsorSegment> _sbSegments = new();
        private int _selectedVideoIdx = 0;
        private long _durationMs = 1;
        private bool _isPaused = false;
        private bool _osdVisible = true;
        private int _osdIdleTicks = 0;
        public bool PreferSurround51 { get; set; } = true;

        public event Action? OnPlayerClosed;

        public PlayerScreen(CoreService core)
        {
            _core = core;
            Position = new Position(0, 0);
            Size = new Size(YouTubeTVTheme.ScreenWidth, YouTubeTVTheme.ScreenHeight);
            BackgroundColor = Color.Transparent;

            _osdLayer = new View
            {
                Size = new Size(YouTubeTVTheme.ScreenWidth, YouTubeTVTheme.ScreenHeight),
                BackgroundColor = new Color(0.0f, 0.0f, 0.0f, 0.35f)
            };

            _titleLabel = new TextLabel
            {
                Position = new Position(100, 64),
                Size = new Size(1600, 56),
                PointSize = 36.0f,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            _channelLabel = new TextLabel
            {
                Position = new Position(100, 124),
                Size = new Size(1200, 38),
                PointSize = 24.0f,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            _timeLabel = new TextLabel("0:00 / 0:00")
            {
                Position = new Position(100, 916),
                Size = new Size(400, 36),
                PointSize = 22.0f,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            _seekTrack = new View
            {
                Position = new Position(100, 964),
                Size = new Size(BarWidth, 10),
                CornerRadius = 5.0f,
                BackgroundColor = new Color(1.0f, 1.0f, 1.0f, 0.28f)
            };

            _seekFill = new View
            {
                Position = new Position(0, 0),
                Size = new Size(0, 10),
                CornerRadius = 5.0f,
                BackgroundColor = YouTubeTVTheme.YouTubeRed
            };

            _sbSegmentLayer = new View
            {
                Position = new Position(0, 0),
                Size = new Size(BarWidth, 10)
            };

            _seekTrack.Add(_seekFill);
            _seekTrack.Add(_sbSegmentLayer);

            _toastLabel = new TextLabel
            {
                Position = new Position(1360, 820),
                Size = new Size(460, 56),
                CornerRadius = 28.0f,
                BackgroundColor = new Color(0.0f, 0.65f, 0.32f, 0.92f),
                TextColor = Color.White,
                PointSize = 22.0f,
                HorizontalAlignment = HorizontalAlignment.Center,
                VerticalAlignment = VerticalAlignment.Center
            };
            _toastLabel.Hide();

            _osdLayer.Add(_titleLabel);
            _osdLayer.Add(_channelLabel);
            _osdLayer.Add(_timeLabel);
            _osdLayer.Add(_seekTrack);

            _subtitles = new SubtitleOverlay();
            _sideDrawer = new SideDrawer();
            _sideDrawer.OnOptionSelected += (idx, _) => SwitchVideoQuality(idx);

            Add(_subtitles);
            Add(_osdLayer);
            Add(_toastLabel);
            Add(_sideDrawer);

            _pollTimer = new Timer(250);
            _pollTimer.Tick += OnPollTick;
        }

        public async void PlayVideoAsync(VideoItem item)
        {
            _titleLabel.Text = item.Title;
            _channelLabel.Text = item.Channel;
            ShowOsd();

            var playerTask = _core.GetPlayerAsync(item.VideoId);
            var sbTask = _core.GetSponsorBlockAsync(item.VideoId);

            _currentPlayer = await playerTask;
            var sbResp = await sbTask;
            _sbSegments = sbResp.Segments;

            if (long.TryParse(_currentPlayer.LengthSeconds, out long secs) && secs > 0)
                _durationMs = secs * 1000L;

            _videoStreams = _currentPlayer.Streams
                .Where(s => s.MimeType.StartsWith("video/"))
                .OrderByDescending(s => s.Height)
                .ThenByDescending(s => s.Bitrate)
                .ToList();

            _audioStream = _currentPlayer.Streams
                .Where(s => s.MimeType.StartsWith("audio/"))
                .OrderByDescending(s => PreferSurround51 && (s.MimeType.Contains("ec-3") || s.MimeType.Contains("ac-3")))
                .ThenByDescending(s => s.Bitrate)
                .FirstOrDefault();

            RenderSponsorBlockSegments();

            if (_videoStreams.Count > 0 && _audioStream != null)
            {
                _selectedVideoIdx = 0;
                StartNativePlayback(_videoStreams[0], _audioStream);
            }

            _pollTimer.Start();
        }

        private void StartNativePlayback(StreamFormat video, StreamFormat audio)
        {
            int vCodec = video.MimeType.Contains("vp9") ? 2 : (video.MimeType.Contains("av01") ? 3 : 1);
            int aCodec = audio.MimeType.Contains("ec-3") ? 7
                       : audio.MimeType.Contains("ac-3") ? 6
                       : audio.MimeType.Contains("opus") ? 5 : 4;
            _isPaused = false;
            CoreBridge.tvcore_player_start(video.Url, vCodec, audio.Url, aCodec);
        }

        private void SwitchVideoQuality(int index)
        {
            if (index < 0 || index >= _videoStreams.Count || _audioStream == null) return;
            _selectedVideoIdx = index;
            StartNativePlayback(_videoStreams[index], _audioStream);
        }

        private bool OnPollTick(object source, Timer.TickEventArgs e)
        {
            long posMs = CoreBridge.tvcore_player_position_ms();
            float ratio = Math.Clamp((float)posMs / Math.Max(1, _durationMs), 0f, 1f);
            _seekFill.SizeWidth = BarWidth * ratio;
            _timeLabel.Text = $"{FormatTime(posMs)} / {FormatTime(_durationMs)}";

            var hit = _sbSegments.FirstOrDefault(s => posMs >= s.StartMs && posMs < s.EndMs);
            if (hit != null)
            {
                _toastLabel.Text = $"Skipping {hit.Category}";
                _toastLabel.Show();
            }
            else
            {
                _toastLabel.Hide();
            }

            if (_osdVisible && !_isPaused && !_sideDrawer.IsOpen)
            {
                if (++_osdIdleTicks >= 16) { _osdLayer.Hide(); _osdVisible = false; }
            }
            return true;
        }

        private void RenderSponsorBlockSegments()
        {
            while (_sbSegmentLayer.ChildCount > 0)
            {
                var c = _sbSegmentLayer.GetChildAt(0);
                _sbSegmentLayer.Remove(c);
                c.Dispose();
            }

            foreach (var seg in _sbSegments)
            {
                float startX = BarWidth * Math.Clamp((float)seg.StartMs / _durationMs, 0f, 1f);
                float width = BarWidth * Math.Clamp((float)(seg.EndMs - seg.StartMs) / _durationMs, 0.005f, 1f);
                _sbSegmentLayer.Add(new View
                {
                    Position = new Position(startX, 0),
                    Size = new Size(width, 10),
                    BackgroundColor = new Color(0.0f, 0.83f, 0.0f, 0.9f)
                });
            }
        }

        private void ShowOsd() { _osdIdleTicks = 0; _osdVisible = true; _osdLayer.Show(); }
        public void OnFocusEntered() => ShowOsd();
        public void OnFocusExited() { }

        public bool HandleKey(TvFocusDirection dir)
        {
            if (_sideDrawer.IsOpen) return _sideDrawer.HandleKey(dir);

            ShowOsd();
            switch (dir)
            {
                case TvFocusDirection.Enter:
                    if (_isPaused) { CoreBridge.tvcore_player_resume(); _isPaused = false; }
                    else { CoreBridge.tvcore_player_pause(); _isPaused = true; }
                    return true;
                case TvFocusDirection.Up:
                    if (_videoStreams.Count > 0)
                        _sideDrawer.Open("Quality", _videoStreams.Select(v => v.Label).ToList(), _selectedVideoIdx);
                    return true;
                case TvFocusDirection.Back:
                    ClosePlayer();
                    return true;
                default:
                    return true;
            }
        }

        public void ClosePlayer()
        {
            _pollTimer.Stop();
            CoreBridge.tvcore_player_stop();
            OnPlayerClosed?.Invoke();
        }

        private static string FormatTime(long ms)
        {
            var ts = TimeSpan.FromMilliseconds(Math.Max(0, ms));
            return ts.Hours > 0 ? $"{ts.Hours}:{ts.Minutes:D2}:{ts.Seconds:D2}" : $"{ts.Minutes}:{ts.Seconds:D2}";
        }
    }
}
