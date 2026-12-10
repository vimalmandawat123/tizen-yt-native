using System;
using System.Runtime.InteropServices;

namespace TizenYouTube.Native
{
    public static class CoreBridge
    {
        private const string LibName = "libtvcore.so";

        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        public delegate void LogCallback(int level, [MarshalAs(UnmanagedType.LPStr)] string message);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int tvcore_init([MarshalAs(UnmanagedType.LPStr)] string dataDir, LogCallback logCb);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void tvcore_shutdown();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_version();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern void tvcore_free_string(IntPtr ptr);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_get_home();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_search([MarshalAs(UnmanagedType.LPStr)] string query);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_browse(
            [MarshalAs(UnmanagedType.LPStr)] string browseId,
            [MarshalAs(UnmanagedType.LPStr)] string paramsStr);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_get_player([MarshalAs(UnmanagedType.LPStr)] string videoId);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int tvcore_player_start(
            [MarshalAs(UnmanagedType.LPStr)] string videoUrl, int videoCodec,
            [MarshalAs(UnmanagedType.LPStr)] string audioUrl, int audioCodec);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void tvcore_player_pause();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void tvcore_player_resume();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void tvcore_player_stop();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern long tvcore_player_position_ms();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_get_sponsorblock([MarshalAs(UnmanagedType.LPStr)] string videoId);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_get_lyrics(
            [MarshalAs(UnmanagedType.LPStr)] string title,
            [MarshalAs(UnmanagedType.LPStr)] string artist);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_auth_start();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr tvcore_auth_poll([MarshalAs(UnmanagedType.LPStr)] string deviceCode);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern int tvcore_auth_is_signed_in();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        public static extern void tvcore_auth_sign_out();

        public static string GetVersion() => Marshal.PtrToStringUTF8(tvcore_version()) ?? "unknown";
        public static string GetHomeRawJson() => ConsumeNativeString(tvcore_get_home());
        public static string SearchRawJson(string query) => ConsumeNativeString(tvcore_search(query));
        public static string BrowseRawJson(string browseId, string paramsStr = "") => ConsumeNativeString(tvcore_browse(browseId, paramsStr));
        public static string GetPlayerRawJson(string videoId) => ConsumeNativeString(tvcore_get_player(videoId));
        public static string GetSponsorBlockRawJson(string videoId) => ConsumeNativeString(tvcore_get_sponsorblock(videoId));
        public static string GetLyricsRawJson(string title, string artist) => ConsumeNativeString(tvcore_get_lyrics(title, artist));
        public static string AuthStartRawJson() => ConsumeNativeString(tvcore_auth_start());
        public static string AuthPollRawJson(string deviceCode) => ConsumeNativeString(tvcore_auth_poll(deviceCode));

        private static string ConsumeNativeString(IntPtr ptr)
        {
            if (ptr == IntPtr.Zero) return "{}";
            try { return Marshal.PtrToStringUTF8(ptr) ?? "{}"; }
            finally { tvcore_free_string(ptr); }
        }
    }
}
