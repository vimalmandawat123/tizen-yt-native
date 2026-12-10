using Tizen.NUI;
using Tizen.NUI.BaseComponents;

namespace TizenYouTube.Components
{
    public sealed class SubtitleOverlay : View
    {
        private readonly TextLabel _captionLabel;

        public SubtitleOverlay()
        {
            Position = new Position(240, 860, 0);
            Size = new Size(1440, 120, 0);
            BackgroundColor = Color.Transparent;

            _captionLabel = new TextLabel
            {
                Size = new Size(1440, 120, 0),
                PointSize = 32.0f,
                MultiLine = true,
                HorizontalAlignment = HorizontalAlignment.Center,
                VerticalAlignment = VerticalAlignment.Bottom,
                TextColor = Color.White,
                BackgroundColor = new Color(0.0f, 0.0f, 0.0f, 0.72f)
            };

            Add(_captionLabel);
            Hide();
        }

        public void SetCaption(string? text)
        {
            if (string.IsNullOrWhiteSpace(text)) { Hide(); return; }
            _captionLabel.Text = text;
            Show();
        }
    }
}
