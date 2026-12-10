using System;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Components
{
    public sealed class VirtualKeyboard : View
    {
        private const int Cols = 7;
        private readonly string[] _keys =
        {
            "A","B","C","D","E","F","G",
            "H","I","J","K","L","M","N",
            "O","P","Q","R","S","T","U",
            "V","W","X","Y","Z","1","2",
            "3","4","5","6","7","8","9",
            "0","SPC","DEL","CLR","GO"
        };

        private readonly TextLabel[] _cells;
        private int _index = 0;
        private bool _focused = false;

        public event Action<string>? OnKeyPressed;

        public VirtualKeyboard()
        {
            Size = new Size(560, 480);
            _cells = new TextLabel[_keys.Length];

            const float cellW = 72f;
            const float cellH = 64f;
            const float gap = 8f;

            for (int i = 0; i < _keys.Length; i++)
            {
                int r = i / Cols;
                int c = i % Cols;
                var cell = new TextLabel(_keys[i])
                {
                    Position = new Position(c * (cellW + gap), r * (cellH + gap)),
                    Size = new Size(cellW, cellH),
                    CornerRadius = 8.0f,
                    BackgroundColor = YouTubeTVTheme.Surface,
                    TextColor = YouTubeTVTheme.TextPrimary,
                    PointSize = _keys[i].Length > 1 ? 18.0f : 24.0f,
                    HorizontalAlignment = HorizontalAlignment.Center,
                    VerticalAlignment = VerticalAlignment.Center
                };
                _cells[i] = cell;
                Add(cell);
            }
            UpdateVisuals();
        }

        public void SetFocused(bool focused) { _focused = focused; UpdateVisuals(); }

        public bool HandleKey(TvFocusDirection dir)
        {
            int row = _index / Cols;
            int col = _index % Cols;

            switch (dir)
            {
                case TvFocusDirection.Left:
                    if (col == 0) return false;
                    _index--; UpdateVisuals(); return true;
                case TvFocusDirection.Right:
                    if (col == Cols - 1 || _index == _keys.Length - 1) return false;
                    _index++; UpdateVisuals(); return true;
                case TvFocusDirection.Up:
                    if (row > 0) _index -= Cols;
                    UpdateVisuals(); return true;
                case TvFocusDirection.Down:
                    if (_index + Cols < _keys.Length) _index += Cols;
                    UpdateVisuals(); return true;
                case TvFocusDirection.Enter:
                    OnKeyPressed?.Invoke(_keys[_index]);
                    return true;
                default:
                    return false;
            }
        }

        private void UpdateVisuals()
        {
            for (int i = 0; i < _cells.Length; i++)
            {
                bool active = _focused && (i == _index);
                _cells[i].BackgroundColor = active ? YouTubeTVTheme.FocusRing : YouTubeTVTheme.Surface;
                _cells[i].TextColor = active ? Color.Black : YouTubeTVTheme.TextPrimary;
            }
        }
    }
}
