using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Native.Models;
using TizenYouTube.Theme;

namespace TizenYouTube.Components
{
    public sealed class VideoCard : View
    {
        private readonly View _focusFrame;
        private readonly ImageView _thumbnail;
        private readonly TextLabel _durationBadge;
        private readonly TextLabel _titleLabel;
        private readonly TextLabel _channelLabel;
        private Animation? _scaleAnim;

        public VideoItem? BoundItem { get; private set; }

        public VideoCard()
        {
            Size = new Size(YouTubeTVTheme.CardWidth, YouTubeTVTheme.CardTotalHeight);
            PivotPoint = PivotPoint.Center;
            PositionUsesPivotPoint = false;

            _focusFrame = new View
            {
                Position = new Position(-4, -4),
                Size = new Size(YouTubeTVTheme.CardWidth + 8, YouTubeTVTheme.CardThumbHeight + 8),
                CornerRadius = 16.0f,
                BackgroundColor = YouTubeTVTheme.FocusRing,
                Opacity = 0.0f
            };

            _thumbnail = new ImageView
            {
                Position = new Position(0, 0),
                Size = new Size(YouTubeTVTheme.CardWidth, YouTubeTVTheme.CardThumbHeight),
                CornerRadius = 12.0f,
                BackgroundColor = YouTubeTVTheme.Surface
            };

            _durationBadge = new TextLabel
            {
                Position = new Position(YouTubeTVTheme.CardWidth - 88, YouTubeTVTheme.CardThumbHeight - 38),
                Size = new Size(76, 28),
                CornerRadius = 6.0f,
                BackgroundColor = YouTubeTVTheme.BadgeBg,
                TextColor = YouTubeTVTheme.TextPrimary,
                PointSize = 16.0f,
                HorizontalAlignment = HorizontalAlignment.Center,
                VerticalAlignment = VerticalAlignment.Center
            };

            _titleLabel = new TextLabel
            {
                Position = new Position(2, YouTubeTVTheme.CardThumbHeight + 12),
                Size = new Size(YouTubeTVTheme.CardWidth - 4, 52),
                PointSize = 21.0f,
                MultiLine = true,
                Ellipsis = true,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            _channelLabel = new TextLabel
            {
                Position = new Position(2, YouTubeTVTheme.CardThumbHeight + 68),
                Size = new Size(YouTubeTVTheme.CardWidth - 4, 28),
                PointSize = 18.0f,
                Ellipsis = true,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            Add(_focusFrame);
            Add(_thumbnail);
            Add(_durationBadge);
            Add(_titleLabel);
            Add(_channelLabel);
        }

        public void Bind(VideoItem item)
        {
            BoundItem = item;
            _titleLabel.Text = item.Title;
            _channelLabel.Text = item.Channel;

            bool hasDur = !string.IsNullOrEmpty(item.Duration);
            _durationBadge.Text = item.Duration;
            _durationBadge.Opacity = hasDur ? 1.0f : 0.0f;

            if (!string.IsNullOrEmpty(item.Thumbnail))
                _thumbnail.ResourceUrl = item.Thumbnail;
        }

        public void SetFocused(bool focused)
        {
            _scaleAnim?.Stop();
            _scaleAnim = new Animation(140);
            _scaleAnim.DefaultAlphaFunction = new AlphaFunction(AlphaFunction.BuiltinFunctions.EaseOutSine);
            _scaleAnim.AnimateTo(this, "Scale", focused ? new Vector3(1.06f, 1.06f, 1.0f) : new Vector3(1.0f, 1.0f, 1.0f));
            _scaleAnim.AnimateTo(_focusFrame, "Opacity", focused ? 1.0f : 0.0f);
            _scaleAnim.Play();
        }
    }
}
