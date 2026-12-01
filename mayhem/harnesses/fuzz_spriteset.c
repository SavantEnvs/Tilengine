/* TLN_LoadSpriteset(<name>): sprite atlas in json (cJSON), csv or txt, over a fixed
 * valid atlas image (the forest sample atlas.png).
 * It does not attach the spriteset to a sprite: TLN_SetSpriteSet() selects picture 0
 * unconditionally, which reads past an empty (0-entry) spriteset that the csv/txt
 * loader returns for an empty atlas, so every empty input would stop there.
 * Input byte 0 selects the atlas format (0: json, 1: csv, 2: txt, mod 3); the rest is
 * the atlas file. */
#include "tln_fuzz.h"

int LLVMFuzzerInitialize(int* argc, char*** argv)
{
	(void)argc; (void)argv;
	tln_fuzz_init();
	return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	static const char* const exts[] = { "json", "csv", "txt" };
	char name[64], atlas[80], image[80], image_path[512];
	TLN_Spriteset spriteset;
	if (size < 1)
		return -1;
	tln_fuzz_name(name, sizeof(name));
	snprintf(atlas, sizeof(atlas), "%s.%s", name, exts[data[0] % 3]);
	snprintf(image, sizeof(image), "%s.png", name);
	tln_fuzz_path(image_path, sizeof(image_path), image);
	if (symlink("atlas.png", image_path) != 0)
		return 0;
	if (tln_fuzz_write(atlas, data + 1, size - 1) != 0) {
		tln_fuzz_remove(image);
		return 0;
	}
	spriteset = TLN_LoadSpriteset(name);
	if (spriteset) {
		int idx = TLN_FindSpritesetSprite(spriteset, "bee/bee-1");
		(void)idx;
		TLN_DeleteSpriteset(spriteset);
	}
	tln_fuzz_remove(atlas);
	tln_fuzz_remove(image);
	return 0;
}
