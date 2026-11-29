using System.Runtime.InteropServices;

namespace BlastGFX;

// Create, update and dispose on the main thread. Only one window at a time.
public sealed class Engine : IDisposable
{
    private bool disposed;

    public Engine(string title, int width, int height)
    {
        ArgumentNullException.ThrowIfNull(title);
        if (Native.Open(title, width, height) == 0)
            throw new InvalidOperationException(Marshal.PtrToStringUTF8(Native.Error()) ?? "Could not open BlastGFX window.");
    }

    // Call once per frame; false means the user closed the window.
    public bool Update()
    {
        ObjectDisposedException.ThrowIf(disposed, this);
        return Native.Poll() != 0;
    }

    public void Dispose()
    {
        if (disposed) return;
        Native.Close();
        disposed = true;
    }

    private static class Native
    {
        private const string Library = "blastgfx_core";
        [DllImport(Library, EntryPoint = "blastgfx_open", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Open([MarshalAs(UnmanagedType.LPUTF8Str)] string title, int width, int height);
        [DllImport(Library, EntryPoint = "blastgfx_poll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poll();
        [DllImport(Library, EntryPoint = "blastgfx_close", CallingConvention = CallingConvention.Cdecl)]
        internal static extern void Close();
        [DllImport(Library, EntryPoint = "blastgfx_error", CallingConvention = CallingConvention.Cdecl)]
        internal static extern IntPtr Error();
    }
}
