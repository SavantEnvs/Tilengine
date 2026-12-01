/* TLN_LoadObjectList(<input>.tmx) and TLN_LoadWorld(<input>.tmx): ObjectList.c XML
 * handler, Object.c, World.c and the LoadTMX.c layer enumeration (tile, object and
 * image layers), then renders the world once. */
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
	TLN_ObjectList list;
	tln_fuzz_name(name, sizeof(name));
	snprintf(file, sizeof(file), "%s.tmx", name);
	if (tln_fuzz_write(file, data, size) != 0)
		return 0;
	list = TLN_LoadObjectList(file, NULL);
	if (list) {
		int n = TLN_GetListNumObjects(list);
		(void)n;
		TLN_DeleteObjectList(list);
	}
	if (TLN_LoadWorld(file, 0)) {
		TLN_SetWorldPosition(16, 8);
		TLN_UpdateFrame(0);
		TLN_ReleaseWorld();
	}
	tln_fuzz_remove(file);
	return 0;
}
