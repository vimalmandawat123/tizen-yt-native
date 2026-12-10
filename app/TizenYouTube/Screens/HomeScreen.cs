using System;
using System.Collections.Generic;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Components;
using TizenYouTube.Native;
using TizenYouTube.Native.Models;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Screens
{
    public sealed class HomeScreen : View, IFocusZone
    {
        private readonly CoreService _core;
        private readonly View _shelfContainer;
        private readonly TextLabel _statusLabel;
        private readonly List<HorizontalShelf> _shelves = new();
        private int _focusedShelfIndex = 0;
        private bool _isFocused = false;
        private Animation? _verticalAnim;

        public event Action<VideoItem>? OnVideoSelected;

        public HomeScreen(CoreService core)
        {
            _core = core;
            Position = new Position(YouTubeTVTheme.ContentStartX, 0, 0);
            Size = new Size(YouTubeTVTheme.ScreenWidth - YouTubeTVTheme.ContentStartX, YouTubeTVTheme.ScreenHeight, 0);

            _statusLabel = new TextLabel("Loading YouTube Home...")
            {
                Position = new Position(0, 480, 0),
                Size = new Size(1600, 64, 0),
                PointSize = 28.0f,
                HorizontalAlignment = HorizontalAlignment.Center,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            _shelfContainer = new View
            {
                Position = new Position(0, 72, 0),
                Size = new Size(YouTubeTVTheme.ScreenWidth - YouTubeTVTheme.ContentStartX, 4000, 0)
            };

            Add(_shelfContainer);
            Add(_statusLabel);
        }

        public async void LoadFeedAsync()
        {
            _statusLabel.Text = "Loading YouTube Home...";
            _statusLabel.Show();

            FeedResponse feed = await _core.GetHomeAsync();

            if (!string.IsNullOrEmpty(feed.Error) || feed.Shelves.Count == 0)
            {
                _statusLabel.Text = feed.Error ?? "No videos returned.";
                return;
            }

            _statusLabel.Hide();
            ClearShelves();

            for (int i = 0; i < feed.Shelves.Count; i++)
            {
                var shelfView = new HorizontalShelf(feed.Shelves[i])
                {
                    Position = new Position(0, i * YouTubeTVTheme.ShelfHeight, 0)
                };
                _shelves.Add(shelfView);
                _shelfContainer.Add(shelfView);
            }

            _focusedShelfIndex = 0;
            UpdateShelfFocus();
        }

        public void OnFocusEntered() { _isFocused = true; UpdateShelfFocus(); }
        public void OnFocusExited() { _isFocused = false; UpdateShelfFocus(); }

        public bool HandleKey(TvFocusDirection dir)
        {
            if (_shelves.Count == 0) return false;

            switch (dir)
            {
                case TvFocusDirection.Left: return _shelves[_focusedShelfIndex].MoveLeft();
                case TvFocusDirection.Right: return _shelves[_focusedShelfIndex].MoveRight();
                case TvFocusDirection.Up:
                    if (_focusedShelfIndex > 0) { _focusedShelfIndex--; ScrollToFocusedShelf(); UpdateShelfFocus(); }
                    return true;
                case TvFocusDirection.Down:
                    if (_focusedShelfIndex < _shelves.Count - 1) { _focusedShelfIndex++; ScrollToFocusedShelf(); UpdateShelfFocus(); }
                    return true;
                case TvFocusDirection.Enter:
                    var item = _shelves[_focusedShelfIndex].FocusedItem;
                    if (item != null) OnVideoSelected?.Invoke(item);
                    return true;
                default:
                    return false;
            }
        }

        private void ScrollToFocusedShelf()
        {
            float targetY = 72f - (_focusedShelfIndex * YouTubeTVTheme.ShelfHeight);
            _verticalAnim?.Stop();
            _verticalAnim = new Animation(200);
            _verticalAnim.DefaultAlphaFunction = new AlphaFunction(AlphaFunction.BuiltinFunctions.EaseOutSine);
            _verticalAnim.AnimateTo(_shelfContainer, "PositionY", targetY);
            _verticalAnim.Play();
        }

        private void UpdateShelfFocus()
        {
            for (int i = 0; i < _shelves.Count; i++)
                _shelves[i].SetShelfFocused(_isFocused && i == _focusedShelfIndex);
        }

        private void ClearShelves()
        {
            foreach (var s in _shelves) { _shelfContainer.Remove(s); s.Dispose(); }
            _shelves.Clear();
        }
    }
}
