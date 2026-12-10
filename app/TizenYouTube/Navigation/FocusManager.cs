using System;

namespace TizenYouTube.Navigation
{
    public enum FocusDirection { Up, Down, Left, Right, Enter, Back }

    public interface IFocusZone
    {
        void OnFocusEntered();
        void OnFocusExited();
        bool HandleKey(FocusDirection dir);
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
            FocusDirection? dir = keyName switch
            {
                "Up" => FocusDirection.Up,
                "Down" => FocusDirection.Down,
                "Left" => FocusDirection.Left,
                "Right" => FocusDirection.Right,
                "Return" or "Select" or "Enter" => FocusDirection.Enter,
                "XF86Back" or "Escape" or "BackSpace" => FocusDirection.Back,
                _ => null
            };

            if (dir == null || _activeZone == null) return;
            if (_activeZone.HandleKey(dir.Value)) return;

            if (_activeZone == _contentZone && (dir == FocusDirection.Left || dir == FocusDirection.Back))
            {
                if (_railZone != null) SetActiveZone(_railZone);
            }
            else if (_activeZone == _railZone && dir == FocusDirection.Right)
            {
                if (_contentZone != null) SetActiveZone(_contentZone);
            }
            else if (_activeZone == _railZone && dir == FocusDirection.Back)
            {
                OnExitRequested?.Invoke();
            }
        }
    }
}
