using System;
using System.Text.Json;
using System.Threading.Tasks;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Native;
using TizenYouTube.Native.Models;
using TizenYouTube.Navigation;
using TizenYouTube.Theme;

namespace TizenYouTube.Screens
{
    public sealed class LoginScreen : View, IFocusZone
    {
        private static readonly JsonSerializerOptions JsonOpts = new() { PropertyNameCaseInsensitive = true };

        private readonly ImageView _qrImage;
        private readonly TextLabel _urlLabel;
        private readonly TextLabel _codeLabel;
        private readonly TextLabel _statusLabel;
        private Timer? _pollTimer;
        private string _deviceCode = string.Empty;
        private int _pollIntervalSec = 5;

        public event Action? OnSignInSucceeded;
        public event Action? OnSignInCancelled;

        public LoginScreen()
        {
            Position = new Position(YouTubeTVTheme.ContentStartX, 0);
            Size = new Size(YouTubeTVTheme.ScreenWidth - YouTubeTVTheme.ContentStartX, YouTubeTVTheme.ScreenHeight);
            BackgroundColor = YouTubeTVTheme.Background;

            var header = new TextLabel("Sign in with your Google Account")
            {
                Position = new Position(80, 110),
                Size = new Size(1200, 64),
                PointSize = 42.0f,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            var qrCard = new View
            {
                Position = new Position(80, 230),
                Size = new Size(420, 420),
                CornerRadius = 24.0f,
                BackgroundColor = Color.White
            };

            _qrImage = new ImageView { Position = new Position(30, 30), Size = new Size(360, 360) };
            qrCard.Add(_qrImage);

            var step1 = new TextLabel("1. Scan the QR code or visit on your phone:")
            {
                Position = new Position(560, 250),
                Size = new Size(1000, 44),
                PointSize = 26.0f,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            _urlLabel = new TextLabel("google.com/device")
            {
                Position = new Position(560, 308),
                Size = new Size(1000, 56),
                PointSize = 36.0f,
                TextColor = YouTubeTVTheme.TextPrimary
            };

            var step2 = new TextLabel("2. Enter this code:")
            {
                Position = new Position(560, 410),
                Size = new Size(1000, 44),
                PointSize = 26.0f,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            _codeLabel = new TextLabel("---- ----")
            {
                Position = new Position(560, 470),
                Size = new Size(640, 100),
                CornerRadius = 16.0f,
                BackgroundColor = YouTubeTVTheme.Surface,
                TextColor = Color.White,
                PointSize = 52.0f,
                HorizontalAlignment = HorizontalAlignment.Center,
                VerticalAlignment = VerticalAlignment.Center
            };

            _statusLabel = new TextLabel("Requesting sign-in code...")
            {
                Position = new Position(560, 610),
                Size = new Size(1000, 44),
                PointSize = 22.0f,
                TextColor = YouTubeTVTheme.TextSecondary
            };

            Add(header);
            Add(qrCard);
            Add(step1);
            Add(_urlLabel);
            Add(step2);
            Add(_codeLabel);
            Add(_statusLabel);
        }

        public async void StartSignInFlowAsync()
        {
            StopPolling();
            _statusLabel.Text = "Requesting sign-in code...";

            var resp = await Task.Run(() =>
                JsonSerializer.Deserialize<DeviceCodeResponse>(CoreBridge.AuthStartRawJson(), JsonOpts));

            if (resp == null || !string.IsNullOrEmpty(resp.Error) || string.IsNullOrEmpty(resp.DeviceCode))
            {
                _statusLabel.Text = resp?.Error ?? "Failed to start sign-in.";
                return;
            }

            _deviceCode = resp.DeviceCode;
            _pollIntervalSec = Math.Max(5, resp.Interval);
            _urlLabel.Text = resp.VerificationUrl;
            _codeLabel.Text = resp.UserCode;
            _statusLabel.Text = "Waiting for approval on your phone... (Press Back to cancel)";

            string qrPayload = Uri.EscapeDataString($"{resp.VerificationUrl}?user_code={resp.UserCode}");
            _qrImage.ResourceUrl = $"https://api.qrserver.com/v1/create-qr-code/?size=360x360&data={qrPayload}";
            StartPolling();
        }

        private void StartPolling()
        {
            StopPolling();
            _pollTimer = new Timer((uint)(_pollIntervalSec * 1000));
            _pollTimer.Tick += (_, _) => { _ = PollOnceAsync(); return true; };
            _pollTimer.Start();
        }

        private async Task PollOnceAsync()
        {
            if (string.IsNullOrEmpty(_deviceCode)) return;
            var poll = await Task.Run(() =>
                JsonSerializer.Deserialize<AuthPollResponse>(CoreBridge.AuthPollRawJson(_deviceCode), JsonOpts));
            if (poll == null) return;

            switch (poll.Status)
            {
                case "authorized":
                    StopPolling();
                    _statusLabel.Text = "Signed in!";
                    OnSignInSucceeded?.Invoke();
                    break;
                case "slow_down":
                    _pollIntervalSec += 5;
                    StartPolling();
                    break;
                case "expired":
                    StopPolling();
                    _statusLabel.Text = "Code expired. Press Enter to generate a new code.";
                    break;
                case "error":
                    StopPolling();
                    _statusLabel.Text = $"Sign-in error: {poll.Error}";
                    break;
            }
        }

        public void StopPolling()
        {
            if (_pollTimer != null) { _pollTimer.Stop(); _pollTimer.Dispose(); _pollTimer = null; }
        }

        public void OnFocusEntered() { }
        public void OnFocusExited() => StopPolling();

        public bool HandleKey(TvFocusDirection dir)
        {
            if (dir == TvFocusDirection.Enter) { StartSignInFlowAsync(); return true; }
            if (dir == TvFocusDirection.Left || dir == TvFocusDirection.Back)
            {
                StopPolling();
                OnSignInCancelled?.Invoke();
                return false;
            }
            return true;
        }
    }
}
