using System.Runtime.InteropServices;

namespace BlastGFX;

// Positions and sizes are in meters; advance at a consistent fixed time step.
// Bodies belong to their world and cannot be used after it is disposed.
public sealed class PhysicsWorld2D : IDisposable
{
    private IntPtr handle;

    public PhysicsWorld2D(float gravityX = 0, float gravityY = -9.81f)
    {
        handle = Native.Create(gravityX, gravityY);
        if (handle == IntPtr.Zero) throw new InvalidOperationException("Could not create physics world.");
    }

    public Body2D AddBox(float x, float y, float width, float height, bool dynamic = true)
    {
        ThrowIfDisposed();
        int id = Native.AddBox(handle, x, y, width, height, dynamic ? 1 : 0);
        if (id < 0) throw new ArgumentException("Box position and dimensions must be finite, and dimensions positive.");
        return new Body2D(this, id);
    }

    public void Step(float seconds)
    {
        ThrowIfDisposed();
        if (Native.Step(handle, seconds) == 0) throw new ArgumentOutOfRangeException(nameof(seconds));
    }

    internal (float X, float Y) Position(int id)
    {
        ThrowIfDisposed();
        if (Native.Position(handle, id, out float x, out float y) == 0)
            throw new InvalidOperationException("Invalid physics body.");
        return (x, y);
    }

    private void ThrowIfDisposed() => ObjectDisposedException.ThrowIf(handle == IntPtr.Zero, this);
    public void Dispose()
    {
        if (handle == IntPtr.Zero) return;
        Native.Destroy(handle);
        handle = IntPtr.Zero;
    }

    private static class Native
    {
        const string Library = "blastgfx_core";
        [DllImport(Library, EntryPoint = "blastgfx_world2d_create", CallingConvention = CallingConvention.Cdecl)]
        internal static extern IntPtr Create(float gx, float gy);
        [DllImport(Library, EntryPoint = "blastgfx_world2d_destroy", CallingConvention = CallingConvention.Cdecl)]
        internal static extern void Destroy(IntPtr world);
        [DllImport(Library, EntryPoint = "blastgfx_world2d_add_box", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int AddBox(IntPtr world, float x, float y, float width, float height, int dynamic);
        [DllImport(Library, EntryPoint = "blastgfx_world2d_step", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Step(IntPtr world, float seconds);
        [DllImport(Library, EntryPoint = "blastgfx_world2d_position", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Position(IntPtr world, int body, out float x, out float y);
    }
}

public sealed class Body2D
{
    private readonly PhysicsWorld2D world;
    private readonly int id;
    internal Body2D(PhysicsWorld2D world, int id) { this.world = world; this.id = id; }
    public (float X, float Y) Position => world.Position(id);
}
