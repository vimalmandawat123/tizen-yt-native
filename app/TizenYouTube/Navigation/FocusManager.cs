using System;

namespace TizenYouTube.Navigation
{
    public enum TvFocusDirection { Up, Down, Left, Right, Enter, Back }

    public interface IFocusZone
    {
        void OnFocusEntered();
        void OnFocusExited();
        bool HandleKey(TvFocusDirection dir);
    }

    public sealed class TvFocusManager
    {
        private IFocusZone? _railZone;
        private IFocusZone? _contentZone;
        private IFocusZone? _activeZone;

        public event Action? OnExitRequested;

        public void RegisterZones(IFocusZone rail, IFocusZone content)
        {
            _railZone = rail;
            _contentZone = content;
            SetActiveZone(content);
        }

        public void SetActiveZone(IFocusZone zone)
        {
            if (_activeZone == zone) return;
            _activeZone?.OnFocusExited();
            _activeZone = zone;
            _activeZone.OnFocusEntered();
        }

        public void DispatchKey(string keyName)
        {
            TvFocusDirection? dir = keyName switch
            {
                "Up" => TvFocusDirection.Up,
                "Down" => TvFocusDirection.Down,
                "Left" => TvFocusDirection.Left,
                "Right" => TvFocusDirection.Right,
                "Return" or "Select" or "Enter" => TvFocusDirection.Enter,
                "XF86Back" or "Escape" or "BackSpace" => TvFocusDirection.Back,
                _ => null
            };

            if (dir == null || _activeZone == null) return;
            if (_activeZone.HandleKey(dir.Value)) return;

            if (_activeZone == _contentZone && (dir == TvFocusDirection.Left || dir == TvFocusDirection.Back))
            {
                if (_railZone != null) SetActiveZone(_railZone);
            }
            else if (_activeZone == _railZone && dir == TvFocusDirection.Right)
            {
                if (_contentZone != null) SetActiveZone(_contentZone);
            }
            else if (_activeZone == _railZone && dir == TvFocusDirection.Back)
            {
                OnExitRequested?.Invoke();
            }
        }
    }
}
