/* TLN_LoadTileset(<input>.tsx): LoadTileset.c XML handler (tile attributes, animations,
 * image-collection tilesets) and the referenced bitmap(s). */
#include "tln_fuzz.h"

int LLVMFuzzerInitialize(int* argc, char*** argv)
{
	(void)argc; (void)argv;
	tln_fuzz_init();
	return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	char name[64], file[80];
	TLN_Tileset tileset;
	tln_fuzz_name(name, sizeof(name));
	snprintf(file, sizeof(file), "%s.tsx", name);
	if (tln_fuzz_write(file, data, size) != 0)
		return 0;
	tileset = TLN_LoadTileset(file);
	if (tileset) {
		int n = TLN_GetTilesetNumTiles(tileset);
		(void)n;
		TLN_DeleteTileset(tileset);
	}
	tln_fuzz_remove(file);
	return 0;
}
