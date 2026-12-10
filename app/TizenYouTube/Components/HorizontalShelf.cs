using System;
using System.Collections.Generic;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Native.Models;
using TizenYouTube.Theme;

namespace TizenYouTube.Components
{
    public sealed class HorizontalShelf : View
    {
        private const int PoolSize = 6;
        private readonly TextLabel _headerLabel;
        private readonly View _track;
        private readonly VideoCard[] _pool = new VideoCard[PoolSize];
        private readonly List<VideoItem> _items;

        private int _focusedIndex = 0;
        private int _windowStart = 0;
        private bool _shelfFocused = false;
        private Animation? _scrollAnim;

        public VideoItem? FocusedItem => (_items.Count > 0) ? _items[_focusedIndex] : null;

        public HorizontalShelf(ShelfItem shelf)
        {
            _items = shelf.Items;
            Size = new Size(YouTubeTVTheme.ScreenWidth - YouTubeTVTheme.ContentStartX, YouTubeTVTheme.ShelfHeight, 0);

            _headerLabel = new TextLabel(shelf.Title)
            {
                Position = new Position(0, 0, 0),
                Size = new Size(1200, 44, 0),
                PointSize = 28.0f,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            _track = new View
            {
                Position = new Position(0, 56, 0),
                Size = new Size(4000, YouTubeTVTheme.CardTotalHeight, 0)
            };

            Add(_headerLabel);
            Add(_track);

            for (int i = 0; i < PoolSize; i++)
            {
                _pool[i] = new VideoCard();
                _track.Add(_pool[i]);
            }

            BindWindow(animate: false);
        }

        public void SetShelfFocused(bool focused)
        {
            _shelfFocused = focused;
            UpdateCardFocusStates();
        }

        public bool MoveLeft()
        {
            if (_focusedIndex <= 0) return false;
            _focusedIndex--;
            EnsureVisible();
            return true;
        }

        public bool MoveRight()
        {
            if (_focusedIndex >= _items.Count - 1) return true;
            _focusedIndex++;
            EnsureVisible();
            return true;
        }

        private void EnsureVisible()
        {
            int targetWindow = Math.Max(0, _focusedIndex - 1);
            if (targetWindow != _windowStart)
            {
                _windowStart = targetWindow;
                BindWindow(animate: true);
            }
            else
            {
                UpdateCardFocusStates();
            }
        }

        private void BindWindow(bool animate)
        {
            float step = YouTubeTVTheme.CardWidth + YouTubeTVTheme.CardGap;
            for (int i = 0; i < PoolSize; i++)
            {
                int dataIdx = _windowStart + i;
                if (dataIdx < _items.Count)
                {
                    _pool[i].Show();
                    _pool[i].Position = new Position(dataIdx * step, 0, 0);
                    _pool[i].Bind(_items[dataIdx]);
                    _pool[i].SetFocused(_shelfFocused && dataIdx == _focusedIndex);
                }
                else
                {
                    _pool[i].Hide();
                }
            }

            float targetX = -(_windowStart * step);
            if (animate)
            {
                _scrollAnim?.Stop();
                _scrollAnim = new Animation(180);
                _scrollAnim.DefaultAlphaFunction = new AlphaFunction(AlphaFunction.BuiltinFunctions.EaseOutSine);
                _scrollAnim.AnimateTo(_track, "PositionX", targetX);
                _scrollAnim.Play();
            }
            else
            {
                _track.PositionX = targetX;
            }
        }

        private void UpdateCardFocusStates()
        {
            for (int i = 0; i < PoolSize; i++)
            {
                int dataIdx = _windowStart + i;
                if (dataIdx < _items.Count)
                    _pool[i].SetFocused(_shelfFocused && dataIdx == _focusedIndex);
            }
        }
    }
}
