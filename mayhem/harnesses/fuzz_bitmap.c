/* TLN_LoadBitmap(<input>): PNG (libpng glue) else BMP (own DIB parser), 24/32-bit to
 * indexed conversion. */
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
	TLN_Bitmap bitmap;
	tln_fuzz_name(name, sizeof(name));
	snprintf(file, sizeof(file), "%s.png", name);
	if (tln_fuzz_write(file, data, size) != 0)
		return 0;
	bitmap = TLN_LoadBitmap(file);
	if (bitmap) {
		int w = TLN_GetBitmapWidth(bitmap), h = TLN_GetBitmapHeight(bitmap);
		if (w > 0 && h > 0) {
			volatile uint8_t* p = TLN_GetBitmapPtr(bitmap, w - 1, h - 1);
			(void)p;
		}
		TLN_DeleteBitmap(bitmap);
	}
	tln_fuzz_remove(file);
	return 0;
}
