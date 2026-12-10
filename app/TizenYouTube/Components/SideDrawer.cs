using System;
using System.Collections.Generic;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Components
{
    public sealed class SideDrawer : View, IFocusZone
    {
        private const float DrawerWidth = 560f;
        private readonly TextLabel _titleLabel;
        private readonly View _listContainer;
        private readonly List<TextLabel> _rows = new();
        private readonly List<string> _options = new();
        private int _selectedIndex = 0;
        private Animation? _slideAnim;

        public bool IsOpen { get; private set; }
        public event Action<int, string>? OnOptionSelected;
        public event Action? OnClosed;

        public SideDrawer()
        {
            Position = new Position(YouTubeTVTheme.ScreenWidth, 0);
            Size = new Size(DrawerWidth, YouTubeTVTheme.ScreenHeight);
            BackgroundColor = new Color(0.08f, 0.08f, 0.08f, 0.96f);

            _titleLabel = new TextLabel("Settings")
            {
                Position = new Position(40, 64),
                Size = new Size(DrawerWidth - 80, 56),
                PointSize = 32.0f,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            _listContainer = new View
            {
                Position = new Position(32, 152),
                Size = new Size(DrawerWidth - 64, 860)
            };

            Add(_titleLabel);
            Add(_listContainer);
            Hide();
        }

        public void Open(string title, IReadOnlyList<string> options, int currentIndex = 0)
        {
            _titleLabel.Text = title;
            _options.Clear();
            foreach (var r in _rows) { _listContainer.Remove(r); r.Dispose(); }
            _rows.Clear();

            for (int i = 0; i < options.Count; i++)
            {
                _options.Add(options[i]);
                var row = new TextLabel(options[i])
                {
                    Position = new Position(0, i * 76),
                    Size = new Size(DrawerWidth - 64, 64),
                    CornerRadius = 12.0f,
                    PointSize = 24.0f,
                    VerticalAlignment = VerticalAlignment.Center,
                    Padding = new Extents(24, 24, 0, 0),
                    TextColor = YouTubeTVTheme.TextPrimary
                };
                _rows.Add(row);
                _listContainer.Add(row);
            }

            _selectedIndex = Math.Clamp(currentIndex, 0, Math.Max(0, _rows.Count - 1));
            UpdateFocusVisuals();

            IsOpen = true;
            Show();
            AnimateSlide(YouTubeTVTheme.ScreenWidth - DrawerWidth);
        }

        public void Close()
        {
            if (!IsOpen) return;
            IsOpen = false;
            AnimateSlide(YouTubeTVTheme.ScreenWidth, hideOnFinish: true);
            OnClosed?.Invoke();
        }

        public void OnFocusEntered() => UpdateFocusVisuals();
        public void OnFocusExited() { }

        public bool HandleKey(TvFocusDirection dir)
        {
            switch (dir)
            {
                case TvFocusDirection.Up:
                    _selectedIndex = Math.Max(0, _selectedIndex - 1);
                    UpdateFocusVisuals();
                    return true;
                case TvFocusDirection.Down:
                    _selectedIndex = Math.Min(_rows.Count - 1, _selectedIndex + 1);
                    UpdateFocusVisuals();
                    return true;
                case TvFocusDirection.Enter:
                    if (_selectedIndex < _options.Count)
                        OnOptionSelected?.Invoke(_selectedIndex, _options[_selectedIndex]);
                    Close();
                    return true;
                case TvFocusDirection.Left:
                case TvFocusDirection.Back:
                    Close();
                    return true;
                default:
                    return true;
            }
        }

        private void UpdateFocusVisuals()
        {
            for (int i = 0; i < _rows.Count; i++)
            {
                bool active = (i == _selectedIndex);
                _rows[i].BackgroundColor = active ? YouTubeTVTheme.FocusRing : Color.Transparent;
                _rows[i].TextColor = active ? Color.Black : YouTubeTVTheme.TextPrimary;
            }
        }

        private void AnimateSlide(float targetX, bool hideOnFinish = false)
        {
            _slideAnim?.Stop();
            _slideAnim = new Animation(180);
            _slideAnim.DefaultAlphaFunction = new AlphaFunction(AlphaFunction.BuiltinFunctions.EaseOutCubic);
            _slideAnim.AnimateTo(this, "PositionX", targetX);
            if (hideOnFinish) _slideAnim.Finished += (_, _) => Hide();
            _slideAnim.Play();
        }
    }
}
