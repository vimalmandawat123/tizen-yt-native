using Tizen;
using Tizen.Applications;
using Tizen.NUI;
using Tizen.NUI.BaseComponents;
using TizenYouTube.Components;
using TizenYouTube.Native;
using TizenYouTube.Native.Models;
using TizenYouTube.Navigation;
using TizenYouTube.Screens;
using TizenYouTube.Theme;

namespace TizenYouTube
{
    internal sealed class App : NUIApplication
    {
        private CoreBridge.LogCallback? _logCallback;
        private readonly CoreService _coreService = new();
        private readonly TvFocusManager _focusManager = new();

        protected override void OnCreate()
        {
            base.OnCreate();

            _logCallback = (level, msg) => Log.Info("TizenYouTube", $"[CORE] {msg}");
            CoreBridge.tvcore_init(Application.Current.DirectoryInfo.Data, _logCallback);

            Window window = NUIApplication.GetDefaultWindow();
            window.BackgroundColor = YouTubeTVTheme.Background;
            window.KeyEvent += (_, e) =>
            {
                if (e.Key.State == Key.StateType.Down)
                    _focusManager.DispatchKey(e.Key.KeyPressedName);
            };

            var navRail = new NavRail();
            var homeScreen = new HomeScreen(_coreService);
            var searchScreen = new SearchScreen(_coreService);
            var libraryScreen = new LibraryScreen(_coreService);
            var shortsScreen = new ShortsScreen(_coreService);
            var channelScreen = new ChannelScreen(_coreService);
            var musicScreen = new MusicPlayerScreen(_coreService);
            var loginScreen = new LoginScreen();

            searchScreen.Hide();
            libraryScreen.Hide();
            shortsScreen.Hide();
            channelScreen.Hide();
            musicScreen.Hide();
            loginScreen.Hide();

            window.Add(homeScreen);
            window.Add(searchScreen);
            window.Add(libraryScreen);
            window.Add(shortsScreen);
            window.Add(channelScreen);
            window.Add(musicScreen);
            window.Add(loginScreen);
            window.Add(navRail);

            IFocusZone currentZone = homeScreen;

            void OpenPlayer(VideoItem video)
            {
                var playerScreen = new PlayerScreen(_coreService);
                window.BackgroundColor = Color.Transparent;
                if (currentZone is View v) v.Hide();
                navRail.Hide();
                window.Add(playerScreen);
                _focusManager.SetActiveZone(playerScreen);

                playerScreen.OnPlayerClosed += () =>
                {
                    window.Remove(playerScreen);
                    playerScreen.Dispose();
                    window.BackgroundColor = YouTubeTVTheme.Background;
                    if (currentZone is View prev) prev.Show();
                    navRail.Show();
                    _focusManager.RegisterZones(navRail, currentZone);
                };
                playerScreen.PlayVideoAsync(video);
            }

            homeScreen.OnVideoSelected += OpenPlayer;
            searchScreen.OnVideoSelected += OpenPlayer;
            libraryScreen.OnVideoSelected += OpenPlayer;
            channelScreen.OnVideoSelected += OpenPlayer;

            loginScreen.OnSignInSucceeded += () =>
            {
                loginScreen.Hide();
                homeScreen.Show();
                homeScreen.LoadFeedAsync();
                currentZone = homeScreen;
                _focusManager.RegisterZones(navRail, homeScreen);
            };

            navRail.OnSectionSelected += section =>
            {
                homeScreen.Hide();
                searchScreen.Hide();
                libraryScreen.Hide();
                shortsScreen.StopPlayback();
                shortsScreen.Hide();
                channelScreen.Hide();
                musicScreen.StopPlayback();
                musicScreen.Hide();
                loginScreen.StopPolling();
                loginScreen.Hide();

                window.BackgroundColor = (section == "Shorts") ? Color.Transparent : YouTubeTVTheme.Background;

                switch (section)
                {
                    case "Search":
                        searchScreen.Show();
                        currentZone = searchScreen;
                        break;
                    case "Shorts":
                        shortsScreen.Show();
                        shortsScreen.LoadShortsAsync();
                        currentZone = shortsScreen;
                        break;
                    case "Library":
                    case "Subscriptions":
                        libraryScreen.Show();
                        libraryScreen.LoadCurrentSectionAsync();
                        currentZone = libraryScreen;
                        break;
                    case "Music":
                        musicScreen.Show();
                        currentZone = musicScreen;
                        break;
                    case "Sign In":
                        loginScreen.Show();
                        loginScreen.StartSignInFlowAsync();
                        currentZone = loginScreen;
                        break;
                    default:
                        homeScreen.Show();
                        homeScreen.LoadFeedAsync();
                        currentZone = homeScreen;
                        break;
                }
                _focusManager.RegisterZones(navRail, currentZone);
            };

            _focusManager.OnExitRequested += Exit;
            _focusManager.RegisterZones(navRail, homeScreen);
            homeScreen.LoadFeedAsync();
        }

        protected override void OnTerminate()
        {
            CoreBridge.tvcore_shutdown();
            base.OnTerminate();
        }

        static void Main(string[] args)
        {
            var app = new App();
            app.Run(args);
        }
    }
}
