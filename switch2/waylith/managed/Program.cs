// SPDX-License-Identifier: GPL-3.0-or-later
// Original managed smoke workload. Host-tested until a matching CoreCLR is embedded.
internal static class Program
{
    static int Answer() => 42;
    static int Main()
    {
        if (Answer() != 42) return 1;
        var bytes = new byte[65536];
        bytes[123] = 42;
        GC.Collect();
        if (bytes[123] != 42) return 2;
        GC.KeepAlive(bytes);
        try { throw new InvalidOperationException("probe"); }
        catch (InvalidOperationException e) when (e.Message == "probe") { }
        int result = 0;
        var worker = new Thread(() => result = Answer());
        worker.IsBackground = true;
        worker.Start();
        if (!worker.Join(5000) || result != 42) return 3;
        Console.WriteLine("Managed probe PASS: 42");
        return 0;
    }
}
