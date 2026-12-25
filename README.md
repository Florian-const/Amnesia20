# Amnesia 20
Source code for Amnesia: The Dark Descent - Remastered 2.0.

## Key changes:
- Extensively modified engine, game, and tools that accommodate the technical requirements of Remastered 2.0.
- For a list of changes, refer to [CHANGELOG.md](./CHANGELOG.md).

# Amnesia 64
Amnesia 20 is based on a 64-bit Windows port of Amnesia: The Dark Descent by BUzer.

## Key changes:
- Compiles in 64-bit mode using VS2019 with latest compatible build tools.
- Single solution file for all projects (main game, HPL2, dependencies and editors). No need to compile the engine separately.
- Produces self-contained .exe files without dependency on 3rd party dlls (this prevents cluttering user's game folder with 64-bit dlls).
- Some libraries were changed, most notably:
	- SDL2 was upgraded from 2.0.4 to 2.0.12
	- alut was replaced with freealut