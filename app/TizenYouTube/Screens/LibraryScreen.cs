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
    public sealed class LibraryScreen : View, IFocusZone
    {
        private readonly CoreService _core;
        private readonly (string Label, string BrowseId)[] _sections =
        {
            ("History", "FEhistory"),
            ("Library", "FElibrary"),
            ("Subscriptions", "FEsubscriptions")
        };

        private readonly TextLabel[] _chips;
        private readonly View _shelfHost;
        private HorizontalShelf? _shelf;
        private int _chipIndex = 0;
        private bool _focusOnChips = true;
        private bool _isFocused = false;

        public event Action<VideoItem>? OnVideoSelected;

        public LibraryScreen(CoreService core)
        {
            _core = core;
            Position = new Position(YouTubeTVTheme.ContentStartX, 0);
            Size = new Size(YouTubeTVTheme.ScreenWidth - YouTubeTVTheme.ContentStartX, YouTubeTVTheme.ScreenHeight);

            _chips = new TextLabel[_sections.Length];
            for (int i = 0; i < _sections.Length; i++)
            {
                _chips[i] = new TextLabel(_sections[i].Label)
                {
                    Position = new Position(i * 230, 72),
                    Size = new Size(210, 54),
                    CornerRadius = 27.0f,
                    PointSize = 22.0f,
                    HorizontalAlignment = HorizontalAlignment.Center,
                    VerticalAlignment = VerticalAlignment.Center
                };
                Add(_chips[i]);
            }

            _shelfHost = new View { Position = new Position(0, 176), Size = new Size(1720, 820) };
            Add(_shelfHost);
        }

        public async void LoadCurrentSectionAsync()
        {
            FeedResponse resp = await _core.BrowseAsync(_sections[_chipIndex].BrowseId);
            if (_shelf != null) { _shelfHost.Remove(_shelf); _shelf.Dispose(); _shelf = null; }
            if (resp.Shelves.Count > 0)
            {
                _shelf = new HorizontalShelf(resp.Shelves[0]);
                _shelfHost.Add(_shelf);
            }
            UpdateVisuals();
        }

        public void OnFocusEntered() { _isFocused = true; UpdateVisuals(); }
        public void OnFocusExited() { _isFocused = false; UpdateVisuals(); }

        public bool HandleKey(TvFocusDirection dir)
        {
            if (_focusOnChips)
            {
                switch (dir)
                {
                    case TvFocusDirection.Left:
                        if (_chipIndex == 0) return false;
                        _chipIndex--; UpdateVisuals(); return true;
                    case TvFocusDirection.Right:
                        if (_chipIndex < _sections.Length - 1) _chipIndex++;
                        UpdateVisuals(); return true;
                    case TvFocusDirection.Down:
                        if (_shelf != null) { _focusOnChips = false; UpdateVisuals(); }
                        return true;
                    case TvFocusDirection.Enter:
                        LoadCurrentSectionAsync(); return true;
                    default: return false;
                }
            }

            if (_shelf == null) return false;
            switch (dir)
            {
                case TvFocusDirection.Up: _focusOnChips = true; UpdateVisuals(); return true;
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
            for (int i = 0; i < _chips.Length; i++)
            {
                bool active = _isFocused && _focusOnChips && i == _chipIndex;
                _chips[i].BackgroundColor = active ? YouTubeTVTheme.FocusRing : YouTubeTVTheme.Surface;
                _chips[i].TextColor = active ? Color.Black : YouTubeTVTheme.TextPrimary;
            }
            _shelf?.SetShelfFocused(_isFocused && !_focusOnChips);
        }
    }
}
