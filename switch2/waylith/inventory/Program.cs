// SPDX-License-Identifier: GPL-3.0-or-later
// Read-only metadata inspection. No Assembly.Load, P/Invoke or game execution.
using System.Reflection;
using System.Reflection.Metadata;
using System.Reflection.PortableExecutable;
using System.Runtime.InteropServices;
using System.Text.Json;

internal static class Program
{
    // Regression fixture only. Deliberately never invoked.
    [DllImport("rd_inventory_fixture", EntryPoint = "fixture_native")]
    private static extern int FixtureNative();

    static object Inspect(string path, string relative)
    {
        try
        {
            using var stream = File.Open(path, FileMode.Open, FileAccess.Read, FileShare.Read);
            using var pe = new PEReader(stream);
            var headers = pe.PEHeaders;
            if (!pe.HasMetadata || headers.CorHeader is null)
                return new { path = relative, kind = "native-or-non-CLI-PE", machine = headers.CoffHeader.Machine.ToString() };
            var md = pe.GetMetadataReader();
            var cor = headers.CorHeader;
            var references = md.AssemblyReferences.Select(h => {
                var a = md.GetAssemblyReference(h);
                return new { name = md.GetString(a.Name), version = a.Version.ToString() };
            }).ToArray();
            var imports = md.MethodDefinitions.Select(h => md.GetMethodDefinition(h))
                .Where(m => (m.Attributes & MethodAttributes.PinvokeImpl) != 0)
                .Select(m => {
                    var x = m.GetImport();
                    return new { method = md.GetString(m.Name), entry = md.GetString(x.Name),
                        module = md.GetString(md.GetModuleReference(x.Module).Name) };
                }).ToArray();
            return new { path = relative, kind = "managed-CLI", machine = headers.CoffHeader.Machine.ToString(),
                flags = cor.Flags.ToString(), ilOnly = (cor.Flags & CorFlags.ILOnly) != 0,
                requires32Bit = (cor.Flags & CorFlags.Requires32Bit) != 0,
                managedNativeHeader = cor.ManagedNativeHeaderDirectory.Size != 0,
                assembly = md.IsAssembly ? md.GetString(md.GetAssemblyDefinition().Name) : null,
                references, imports };
        }
        catch (Exception ex) when (ex is BadImageFormatException or IOException or UnauthorizedAccessException or ArgumentException)
        { return new { path = relative, kind = "unreadable-or-not-PE", error = ex.GetType().Name }; }
    }

    static int Main(string[] args)
    {
        if (args.Length != 1) { Console.Error.WriteLine("Usage: Inventory GAME_DIRECTORY or --self"); return 2; }
        var rows = new List<object>();
        if (args[0] == "--self") rows.Add(Inspect(typeof(Program).Assembly.Location, "self.dll"));
        else
        {
            var root = Path.GetFullPath(args[0]);
            if (!Directory.Exists(root)) { Console.Error.WriteLine("Directory missing"); return 2; }
            var opts = new EnumerationOptions { RecurseSubdirectories=true, MaxRecursionDepth=4,
                IgnoreInaccessible=false, AttributesToSkip=FileAttributes.ReparsePoint };
            try
            {
                foreach (var path in Directory.EnumerateFiles(root,"*",opts).Where(p =>
                    p.EndsWith(".dll",StringComparison.OrdinalIgnoreCase)).OrderBy(p=>p,StringComparer.Ordinal))
                {
                    if (rows.Count>=4096) { Console.Error.WriteLine("DLL count limit reached; no complete report"); return 3; }
                    rows.Add(Inspect(path,Path.GetRelativePath(root,path)));
                }
            }
            catch (Exception ex) when (ex is IOException or UnauthorizedAccessException)
            { Console.Error.WriteLine("Incomplete inventory: "+ex.GetType().Name); return 3; }
        }
        Console.WriteLine(JsonSerializer.Serialize(rows,new JsonSerializerOptions{WriteIndented=true}));
        return rows.Count>0 ? 0 : 4;
    }
}
