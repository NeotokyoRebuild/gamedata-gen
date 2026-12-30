# Usage

## Preparation

### Build the tool

Requires CMake 3.25+, Ninja, a C++20 compiler, pkg-config and libelf.

```sh
git submodule update --init
cmake --preset linux-release
cmake --build --preset linux-release
```

The executable is `build/linux-release/gamedata-gen`.

To run the tests (optional):

```sh
ctest --preset linux-release
```

Configure with `-DGAMEDATA_GEN_BUILD_TESTS=OFF` to skip building them and downloading GoogleTest.

### Prepare the library

Build the game library (for example `server.so`) for Linux x86-64. It must be linked with GNU ld and not stripped.

## Manual

Look up the values in the dump output and write them into the gamedata file yourself. Repeat this after every change to the library.

### 1. Find the vtable indices

```sh
gamedata-gen -l server.so --dump_offsets | grep "^CBasePlayer::SetOwnerEntity"
```

```
CBasePlayer::SetOwnerEntity(CBaseEntity*)  19 18
```

The first number is the Linux index, the second one is the Windows index. If there is only one number, the method isn't in the main Windows vtable of the class.

### 2. Find the signatures

```sh
gamedata-gen -l server.so --dump_signatures | grep "^DispatchSpawn("
```

```
DispatchSpawn(CBaseEntity*, bool) _Z13DispatchSpawnP11CBaseEntityb
```

The last word is the Linux symbol name. Windows symbols aren't available.

### 3. Write the gamedata file

```
"Games"
{
	"neo"
	{
		"Offsets"
		{
			"SetOwnerEntity"
			{
				"windows64"	"18"
				"linux64"	"19"
			}
		}
		"Signatures"
		{
			"DispatchSpawn"
			{
				"linux64"	"@_Z13DispatchSpawnP11CBaseEntityb"
			}
		}
	}
}
```

Member offsets aren't in the dump output, use the automatic way for them.

## Automatic

Write a template once, the tool fills in the vtable indices and member offsets. It can run as a part of the library build.

### 1. Register the members (only for member offsets)

In the game code, add this after the class definition:

```cpp
BEGIN_OFFSET_REGISTER(CGlobalEntityList);
REGISTER_OFFSET(CGlobalEntityList, m_entityListeners);
END_OFFSET_REGISTER(CGlobalEntityList);
```

If the member isn't public, also add this inside the class:

```cpp
friend struct OffsetCalculator<CGlobalEntityList>;
```

Then rebuild the library.

### 2. Write a template

Create a gamedata file with the `.in` extension, for example `game.neo.txt.in`, and put placeholders in place of the offsets:

```
"Games"
{
	"neo"
	{
		"Offsets"
		{
			"SetOwnerEntity"
			{
				"windows64"	"#VTableMethod.CBasePlayer::CBaseEntity::SetOwnerEntity(CBaseEntity*).windows#"
				"linux64"	"#VTableMethod.CBasePlayer::CBaseEntity::SetOwnerEntity(CBaseEntity*).linux#"
			}
			"EntityListeners"
			{
				"windows64"	"#VTableField.CGlobalEntityList::m_entityListeners#"
				"linux64"	"#VTableField.CGlobalEntityList::m_entityListeners#"
			}
		}
	}
}
```

- `#VTableMethod.Class::ImplementingClass::Method(arguments).linux#` is a vtable index, use `.windows` for Windows. `ImplementingClass` is the class whose version of the method `Class` uses: `Class` itself or one of its bases.
- `#VTableField.Class::member#` is a member offset.

Only one placeholder per line is supported.

### 3. Generate the gamedata

```sh
gamedata-gen -l server.so -f game.neo.txt.in -o output
```

The result is `output/game.neo.txt`. The parent of the output directory must exist.

To process several templates, pass one output directory for each of them, in the same order:

```sh
gamedata-gen -l server.so -f sdkhooks/game.neo.txt.in sdktools/game.neo.txt.in -o output/sdkhooks output/sdktools
```

## Check the Windows offsets

They are calculated from the Linux library and can be wrong:

- Vtable indices, if a class overrides a method that exists in several of its bases
- Member offsets, if the class layout is different on Windows, because the Linux value is used
