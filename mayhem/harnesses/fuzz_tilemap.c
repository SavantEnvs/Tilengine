/* TLN_LoadTilemap(<input>.tmx) + render: LoadTMX/LoadTilemap (CSV, base64, zlib/gzip
 * layer data), simplexml, the referenced .tsx tilesets, and Draw.c tile lookup across
 * multiple tilesets. */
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
	TLN_Tilemap tilemap;
	tln_fuzz_name(name, sizeof(name));
	snprintf(file, sizeof(file), "%s.tmx", name);
	if (tln_fuzz_write(file, data, size) != 0)
		return 0;
	tilemap = TLN_LoadTilemap(file, NULL);
	if (tilemap) {
		if (TLN_SetLayerTilemap(0, tilemap)) {
			TLN_SetLayerPosition(0, 0, 0);
			TLN_UpdateFrame(0);
			TLN_SetLayerPosition(0, 123, 45);
			TLN_UpdateFrame(1);
			TLN_DisableLayer(0);
		}
		TLN_DeleteTilemap(tilemap);
	}
	tln_fuzz_remove(file);
	return 0;
}
