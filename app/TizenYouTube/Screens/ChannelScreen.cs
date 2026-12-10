using System;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Components;
using TizenYouTube.Native;
using TizenYouTube.Native.Models;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Screens
{
    public sealed class ChannelScreen : View, IFocusZone
    {
        private readonly CoreService _core;
        private readonly TextLabel _channelTitle;
        private readonly TextLabel _subButton;
        private readonly TextLabel[] _tabLabels;
        private readonly View _contentHost;
        private HorizontalShelf? _shelf;

        private readonly string[] _tabs = { "Home", "Videos", "Shorts", "Playlists" };
        private string _channelId = string.Empty;
        private int _activeTab = 0;
        private bool _subscribed = false;
        private bool _focusOnHeader = true;
        private bool _isFocused = false;

        public event Action<VideoItem>? OnVideoSelected;

        public ChannelScreen(CoreService core)
        {
            _core = core;
            Position = new Position(YouTubeTVTheme.ContentStartX, 0);
            Size = new Size(YouTubeTVTheme.ScreenWidth - YouTubeTVTheme.ContentStartX, YouTubeTVTheme.ScreenHeight);

            _channelTitle = new TextLabel("Channel")
            {
                Position = new Position(0, 64),
                Size = new Size(1000, 56),
                PointSize = 38.0f,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            _subButton = new TextLabel("Subscribe")
            {
                Position = new Position(0, 140),
                Size = new Size(210, 52),
                CornerRadius = 26.0f,
                BackgroundColor = YouTubeTVTheme.Surface,
                TextColor = YouTubeTVTheme.TextPrimary,
                PointSize = 22.0f,
                HorizontalAlignment = HorizontalAlignment.Center,
                VerticalAlignment = VerticalAlignment.Center
            };

            _tabLabels = new TextLabel[_tabs.Length];
            for (int i = 0; i < _tabs.Length; i++)
            {
                _tabLabels[i] = new TextLabel(_tabs[i])
                {
                    Position = new Position(260 + (i * 170), 140),
                    Size = new Size(150, 52),
                    CornerRadius = 26.0f,
                    PointSize = 22.0f,
                    HorizontalAlignment = HorizontalAlignment.Center,
                    VerticalAlignment = VerticalAlignment.Center,
                    TextColor = YouTubeTVTheme.TextSecondary
                };
                Add(_tabLabels[i]);
            }

            _contentHost = new View { Position = new Position(0, 240), Size = new Size(1720, 760) };
            Add(_channelTitle);
            Add(_subButton);
            Add(_contentHost);
        }

        public async void LoadChannelAsync(string channelId, string channelName)
        {
            _channelId = channelId;
            _channelTitle.Text = channelName;
            FeedResponse resp = await _core.BrowseAsync(channelId);

            if (_shelf != null) { _contentHost.Remove(_shelf); _shelf.Dispose(); _shelf = null; }
            if (resp.Shelves.Count > 0)
            {
                _shelf = new HorizontalShelf(resp.Shelves[0]);
                _contentHost.Add(_shelf);
            }
            UpdateVisuals();
        }

        public void OnFocusEntered() { _isFocused = true; UpdateVisuals(); }
        public void OnFocusExited() { _isFocused = false; UpdateVisuals(); }

        public bool HandleKey(TvFocusDirection dir)
        {
            if (_focusOnHeader)
            {
                switch (dir)
                {
                    case TvFocusDirection.Left:
                        if (_activeTab == -1) return false;
                        _activeTab--; UpdateVisuals(); return true;
                    case TvFocusDirection.Right:
                        if (_activeTab < _tabs.Length - 1) _activeTab++;
                        UpdateVisuals(); return true;
                    case TvFocusDirection.Down:
                        if (_shelf != null) { _focusOnHeader = false; UpdateVisuals(); }
                        return true;
                    case TvFocusDirection.Enter:
                        if (_activeTab == -1)
                        {
                            _subscribed = !_subscribed;
                            _subButton.Text = _subscribed ? "Subscribed" : "Subscribe";
                        }
                        else if (!string.IsNullOrEmpty(_channelId))
                        {
                            LoadChannelAsync(_channelId, _channelTitle.Text);
                        }
                        UpdateVisuals(); return true;
                    default: return false;
                }
            }

            if (_shelf == null) return false;
            switch (dir)
            {
                case TvFocusDirection.Up: _focusOnHeader = true; UpdateVisuals(); return true;
                case TvFocusDirection.Left: return _shelf.MoveLeft();
                case TvFocusDirection.Right: return _shelf.MoveRight();
                case TvFocusDirection.Enter:
                    if (_shelf.FocusedItem != null) OnVideoSelected?.Invoke(_shelf.FocusedItem);
                    return true;
                default: return false;
            }
        }

        private void UpdateVisuals()
        {
            bool subFocused = _isFocused && _focusOnHeader && _activeTab == -1;
            _subButton.BackgroundColor = subFocused ? YouTubeTVTheme.FocusRing : YouTubeTVTheme.Surface;
            _subButton.TextColor = subFocused ? Color.Black : YouTubeTVTheme.TextPrimary;

            for (int i = 0; i < _tabLabels.Length; i++)
            {
                bool tabFocused = _isFocused && _focusOnHeader && _activeTab == i;
                _tabLabels[i].BackgroundColor = tabFocused ? YouTubeTVTheme.FocusRing : Color.Transparent;
                _tabLabels[i].TextColor = tabFocused ? Color.Black : YouTubeTVTheme.TextSecondary;
            }
            _shelf?.SetShelfFocused(_isFocused && !_focusOnHeader);
        }
    }
}
