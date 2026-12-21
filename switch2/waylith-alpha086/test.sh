set -eu
base="$PWD/switch2/waylith-alpha086"
dotnet publish switch2/waylith-alpha084/update -o /tmp/old
cd "$(mktemp -d)"
mkdir input
for name in Waylith.Windowing Assembly-CSharp; do
  dotnet new console -n "$name" --no-restore
  cp "$base/$name.cs" "$name/Program.cs"
  dotnet build "$name" -o "$name/out"
  cp "$name/out/$name.dll" input/
done
manifest(){
  echo "$(sha256sum "$1"|cut -d' ' -f1) $(stat -c%s "$1") 0 ${1##*/}"
}
mkdir raw
cp input/Waylith.Windowing.dll raw/
manifest raw/Waylith.Windowing.dll >raw/assemblies.sha256
dotnet /tmp/old/Update84.dll raw old --test
cp old/Waylith.Windowing.dll input/
for f in input/*.dll; do manifest "$f"; done >input/assemblies.sha256
dotnet /tmp/update/Update86.dll input patched --fixture
for name in Waylith.Windowing Assembly-CSharp; do
  cp patched/$name.dll "$name/out/"
  dotnet "$name/out/$name.dll"
done
if dotnet /tmp/update/Update86.dll patched double --fixture; then exit 1; fi
