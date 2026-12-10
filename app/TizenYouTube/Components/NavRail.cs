using System;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Components
{
    public sealed class NavRail : View, IFocusZone
    {
        private readonly (string Icon, string Label)[] _entries =
        {
            ("⌕", "Search"),
            ("⌂", "Home"),
            ("⚡", "Shorts"),
            ("▤", "Subscriptions"),
            ("♪", "Music"),
            ("◫", "Library"),
            ("◉", "Sign In")
        };

        private readonly View[] _rows;
        private readonly TextLabel[] _icons;
        private readonly TextLabel[] _labels;
        private int _selectedIndex = 1;
        private bool _isFocused;
        private Animation? _widthAnim;

        public event Action<string>? OnSectionSelected;

        public NavRail()
        {
            Size = new Size(YouTubeTVTheme.RailCollapsedWidth, YouTubeTVTheme.ScreenHeight);
            Position = new Position(0, 0);
            BackgroundColor = YouTubeTVTheme.RailBackground;

            _rows = new View[_entries.Length];
            _icons = new TextLabel[_entries.Length];
            _labels = new TextLabel[_entries.Length];

            for (int i = 0; i < _entries.Length; i++)
            {
                var row = new View
                {
                    Position = new Position(16, 180 + (i * 84)),
                    Size = new Size(YouTubeTVTheme.RailExpandedWidth - 32, 64),
                    CornerRadius = 32.0f,
                    BackgroundColor = Color.Transparent
                };

                var icon = new TextLabel(_entries[i].Icon)
                {
                    Position = new Position(14, 0),
                    Size = new Size(52, 64),
                    PointSize = 28.0f,
                    HorizontalAlignment = HorizontalAlignment.Center,
                    VerticalAlignment = VerticalAlignment.Center,
                    TextColor = YouTubeTVTheme.TextSecondary
                };

                var label = new TextLabel(_entries[i].Label)
                {
                    Position = new Position(80, 0),
                    Size = new Size(176, 64),
                    PointSize = 24.0f,
                    VerticalAlignment = VerticalAlignment.Center,
                    TextColor = YouTubeTVTheme.TextSecondary,
                    Opacity = 0.0f
                };

                row.Add(icon);
                row.Add(label);
                Add(row);

                _rows[i] = row;
                _icons[i] = icon;
                _labels[i] = label;
            }

            UpdateVisuals();
        }

        public void OnFocusEntered() { _isFocused = true; AnimateRail(true); UpdateVisuals(); }
        public void OnFocusExited() { _isFocused = false; AnimateRail(false); UpdateVisuals(); }

        public bool HandleKey(TvFocusDirection dir)
        {
            switch (dir)
            {
                case TvFocusDirection.Up:
                    _selectedIndex = Math.Max(0, _selectedIndex - 1);
                    UpdateVisuals();
                    return true;
                case TvFocusDirection.Down:
                    _selectedIndex = Math.Min(_entries.Length - 1, _selectedIndex + 1);
                    UpdateVisuals();
                    return true;
                case TvFocusDirection.Enter:
                    OnSectionSelected?.Invoke(_entries[_selectedIndex].Label);
                    return true;
                default:
                    return false;
            }
        }

        private void AnimateRail(bool expanded)
        {
            _widthAnim?.Stop();
            _widthAnim = new Animation(180);
            _widthAnim.DefaultAlphaFunction = new AlphaFunction(AlphaFunction.BuiltinFunctions.EaseOutSine);

            float targetW = expanded ? YouTubeTVTheme.RailExpandedWidth : YouTubeTVTheme.RailCollapsedWidth;
            _widthAnim.AnimateTo(this, "SizeWidth", targetW);

            for (int i = 0; i < _labels.Length; i++)
                _widthAnim.AnimateTo(_labels[i], "Opacity", expanded ? 1.0f : 0.0f);
            _widthAnim.Play();
        }

        private void UpdateVisuals()
        {
            for (int i = 0; i < _rows.Length; i++)
            {
                bool active = (i == _selectedIndex);
                if (active && _isFocused)
                {
                    _rows[i].BackgroundColor = YouTubeTVTheme.FocusRing;
                    _icons[i].TextColor = Color.Black;
                    _labels[i].TextColor = Color.Black;
                }
                else if (active)
                {
                    _rows[i].BackgroundColor = Color.Transparent;
                    _icons[i].TextColor = YouTubeTVTheme.TextPrimary;
                    _labels[i].TextColor = YouTubeTVTheme.TextPrimary;
                }
                else
                {
                    _rows[i].BackgroundColor = Color.Transparent;
                    _icons[i].TextColor = YouTubeTVTheme.TextSecondary;
                    _labels[i].TextColor = YouTubeTVTheme.TextSecondary;
                }
            }
        }
    }
}
