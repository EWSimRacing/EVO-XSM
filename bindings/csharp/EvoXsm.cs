// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
using System;
using System.Runtime.InteropServices;
using System.Text.Json;
using Microsoft.Win32.SafeHandles;

namespace Ewsr.EvoXsm;

// One reader per consumer. Use "using" for Reader and for each JsonDocument.
public sealed class Reader : SafeHandleZeroOrMinusOneIsInvalid
{
    private const string Dll = "EVO-XSM.dll";
    [DllImport(Dll)] private static extern uint xsm_abi_version();
    [DllImport(Dll)] private static extern IntPtr xsm_create(int mode, [MarshalAs(UnmanagedType.LPUTF8Str)] string? path);
    [DllImport(Dll)] private static extern void xsm_destroy(IntPtr h);
    [DllImport(Dll)] private static extern IntPtr xsm_last_error(Reader h);
    [DllImport(Dll)] private static extern int xsm_reset(Reader h);
    [DllImport(Dll)] private static extern int xsm_poll(Reader h);
    [DllImport(Dll)] private static extern int xsm_feed_log(Reader h, byte[] bytes, nuint length);
    [DllImport(Dll)] private static extern int xsm_feed_season(Reader h, byte[] bytes, nuint length);
    [DllImport(Dll)] private static extern int xsm_feed_results(Reader h, byte[] bytes, nuint length);
    [DllImport(Dll)] private static extern int xsm_feed_memory(Reader h, ulong timeMs,
        byte[] graphics, nuint gn, byte[]? physics, nuint pn, byte[]? metadata, nuint sn);
    [DllImport(Dll)] private static extern int xsm_snapshot_json(Reader h, [Out] byte[]? dst,
        nuint capacity, out nuint required);

    public Reader(bool live = true, string? logPath = null) : base(true)
    {
        if (xsm_abi_version() != 1) throw new NotSupportedException("EVO-XSM ABI mismatch");
        SetHandle(xsm_create(live ? 1 : 0, logPath));
        if (IsInvalid) throw new ArgumentException("Unable to open reader");
    }
    protected override bool ReleaseHandle() { xsm_destroy(handle); return true; }
    private int Check(int code)
    {
        if (code < 0) throw new InvalidOperationException(Marshal.PtrToStringUTF8(xsm_last_error(this)));
        return code;
    }
    public void Reset() => Check(xsm_reset(this));
    public bool Poll() => Check(xsm_poll(this)) == 0;
    public void FeedLog(byte[] bytes) => Check(xsm_feed_log(this, bytes, (nuint)bytes.Length));
    public void FeedSeason(byte[] data) => Check(xsm_feed_season(this, data, (nuint)data.Length));
    public void FeedResults(byte[] data) => Check(xsm_feed_results(this, data, (nuint)data.Length));
    public void FeedMemory(ulong timeMs, byte[] graphics, byte[]? physics = null, byte[]? metadata = null)
        => Check(xsm_feed_memory(this, timeMs, graphics, (nuint)graphics.Length, physics,
            (nuint)(physics?.Length ?? 0), metadata, (nuint)(metadata?.Length ?? 0)));
    public JsonDocument Snapshot()
    {
        if (Check(xsm_snapshot_json(this, null, 0, out var n)) != 2)
            throw new InvalidOperationException("Unexpected buffer query result");
        byte[] buf = new byte[checked((int)n)];
        if (Check(xsm_snapshot_json(this, buf, n, out var written)) != 0)
            throw new InvalidOperationException("Snapshot changed during copy");
        return JsonDocument.Parse(buf.AsMemory(0, checked((int)written - 1)));
    }
}
