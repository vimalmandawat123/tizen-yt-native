using System;
using System.Threading.Tasks;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Components;
using TizenYouTube.Native;
using TizenYouTube.Native.Models;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Screens
{
    public sealed class SearchScreen : View, IFocusZone
    {
        private readonly CoreService _core;
        private readonly TextLabel _queryLabel;
        private readonly VirtualKeyboard _keyboard;
        private readonly View _resultsHost;
        private HorizontalShelf? _resultsShelf;

        private string _query = string.Empty;
        private bool _focusOnResults = false;
        private bool _isFocused = false;

        public event Action<VideoItem>? OnVideoSelected;

        public SearchScreen(CoreService core)
        {
            _core = core;
            Position = new Position(YouTubeTVTheme.ContentStartX, 0, 0);
            Size = new Size(YouTubeTVTheme.ScreenWidth - YouTubeTVTheme.ContentStartX, YouTubeTVTheme.ScreenHeight, 0);

            _queryLabel = new TextLabel("Search YouTube...")
            {
                Position = new Position(0, 72, 0),
                Size = new Size(560, 64, 0),
                BackgroundColor = YouTubeTVTheme.Surface,
                TextColor = YouTubeTVTheme.TextSecondary,
                PointSize = 26.0f,
                Padding = new Extents(20, 20, 0, 0),
                VerticalAlignment = VerticalAlignment.Center
            };

            _keyboard = new VirtualKeyboard { Position = new Position(0, 168, 0) };
            _keyboard.OnKeyPressed += HandleVirtualKey;

            _resultsHost = new View
            {
                Position = new Position(610, 72, 0),
                Size = new Size(1140, 920, 0)
            };

            Add(_queryLabel);
            Add(_keyboard);
            Add(_resultsHost);
        }

        private async void HandleVirtualKey(string key)
        {
            switch (key)
            {
                case "SPC": _query += " "; break;
                case "DEL": if (_query.Length > 0) _query = _query.Substring(0, _query.Length - 1); break;
                case "CLR": _query = string.Empty; break;
                case "GO": await ExecuteSearchAsync(); return;
                default: _query += key.ToLowerInvariant(); break;
            }

            _queryLabel.Text = string.IsNullOrEmpty(_query) ? "Search YouTube..." : _query;
            _queryLabel.TextColor = string.IsNullOrEmpty(_query) ? YouTubeTVTheme.TextSecondary : YouTubeTVTheme.TextPrimary;
        }

        private async Task ExecuteSearchAsync()
        {
            if (string.IsNullOrWhiteSpace(_query)) return;
            FeedResponse resp = await _core.SearchAsync(_query.Trim());

            if (_resultsShelf != null) { _resultsHost.Remove(_resultsShelf); _resultsShelf.Dispose(); _resultsShelf = null; }
            if (resp.Shelves.Count > 0)
            {
                _resultsShelf = new HorizontalShelf(resp.Shelves[0]);
                _resultsHost.Add(_resultsShelf);
                _focusOnResults = true;
                UpdateSubFocus();
            }
        }

        public void OnFocusEntered() { _isFocused = true; UpdateSubFocus(); }
        public void OnFocusExited() { _isFocused = false; UpdateSubFocus(); }

        public bool HandleKey(TvFocusDirection dir)
        {
            if (_focusOnResults && _resultsShelf != null)
            {
                if (dir == TvFocusDirection.Left && !_resultsShelf.MoveLeft())
                {
                    _focusOnResults = false; UpdateSubFocus(); return true;
                }
                if (dir == TvFocusDirection.Right) return _resultsShelf.MoveRight();
                if (dir == TvFocusDirection.Enter)
                {
                    if (_resultsShelf.FocusedItem != null) OnVideoSelected?.Invoke(_resultsShelf.FocusedItem);
                    return true;
                }
                if (dir == TvFocusDirection.Back) { _focusOnResults = false; UpdateSubFocus(); return true; }
                return true;
            }

            if (!_keyboard.HandleKey(dir))
            {
                if (dir == TvFocusDirection.Right && _resultsShelf != null)
                {
                    _focusOnResults = true; UpdateSubFocus(); return true;
                }
                return false;
            }
            return true;
        }

        private void UpdateSubFocus()
        {
            _keyboard.SetFocused(_isFocused && !_focusOnResults);
            _resultsShelf?.SetShelfFocused(_isFocused && _focusOnResults);
        }
    }
}
