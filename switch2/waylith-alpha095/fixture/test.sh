set -eu
base="$PWD/switch2/waylith-alpha095/fixture"
dotnet publish switch2/waylith-alpha086/update -o /tmp/update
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
dotnet /tmp/update/Update86.dll input v86 --fixture
dotnet /tmp/update95/Update95.dll v86 patched
cp v86/Assembly-CSharp.dll patched/
for name in Waylith.Windowing Assembly-CSharp; do
  cp patched/$name.dll "$name/out/"
  dotnet "$name/out/$name.dll"
done
if dotnet /tmp/update95/Update95.dll patched double; then exit 1; fi
