using System;
using System.Runtime.InteropServices;

namespace BambuGcodeTunerSetup
{
    /// <summary>少量 Win32 调用：仅用于读取 TextBox 的滚动位置，判断是否已读到底。</summary>
    internal static class Native
    {
        public const int EM_GETFIRSTVISIBLELINE = 0x00CE;
        public const int EM_GETLINECOUNT = 0x00BA;

        [DllImport("user32.dll", CharSet = CharSet.Auto)]
        public static extern IntPtr SendMessage(IntPtr hWnd, int msg, IntPtr wParam, IntPtr lParam);
    }
}
