/* TLN_LoadPalette(<input>.act): LoadPalette.c, the ACT (768 bytes + entries/transparent
 * trailer) or raw RGB-triplet palette reader, and Palette.c. */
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
	TLN_Palette palette;
	tln_fuzz_name(name, sizeof(name));
	snprintf(file, sizeof(file), "%s.act", name);
	if (tln_fuzz_write(file, data, size) != 0)
		return 0;
	palette = TLN_LoadPalette(file);
	if (palette) {
		volatile uint8_t* p = TLN_GetPaletteData(palette, 1);
		(void)p;
		TLN_DeletePalette(palette);
	}
	tln_fuzz_remove(file);
	return 0;
}
