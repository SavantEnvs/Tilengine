/* TLN_OpenResourcePack(<input>, NULL) and loads from it: ResourcePacker.c (header,
 * entry table, find_entry, load_asset + crc32, ResPack_OpenAsset temp files in the
 * scratch dir, removed on close), LoadFile.c's pack path, then the bitmap, spriteset and sequence-pack loaders
 * on the packed assets "./pack.png", "./pack.json" and "./pack.sqx".
 * (No .tmx/.tsx from the pack: those loaders cache by file name, and a fixed name
 * would serve one input's tilemap to the next.) */
#include "tln_fuzz.h"

int LLVMFuzzerInitialize(int* argc, char*** argv)
{
	(void)argc; (void)argv;
	tln_fuzz_init();
	return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
	char name[64], file[80], path[512];
	tln_fuzz_name(name, sizeof(name));
	snprintf(file, sizeof(file), "%s.pak", name);
	if (tln_fuzz_write(file, data, size) != 0)
		return 0;
	tln_fuzz_path(path, sizeof(path), file);
	/* ResPack_OpenAsset writes "_tmp<id>" to the cwd, which need not be writable:
	 * run the pack calls from the scratch dir and return to the original cwd. */
	int cwd = open(".", O_RDONLY | O_DIRECTORY);
	if (cwd < 0 || chdir(tln_fuzz_dir) != 0) {
		if (cwd >= 0)
			close(cwd);
		tln_fuzz_remove(file);
		return 0;
	}
	if (TLN_OpenResourcePack(path, NULL)) {
		/* packed assets are looked up by "<load path>/<name>": use the fixed "." prefix */
		TLN_SetLoadPath(".");
		TLN_Bitmap bitmap = TLN_LoadBitmap("pack.png");
		TLN_Spriteset spriteset = TLN_LoadSpriteset("pack");
		TLN_SequencePack sp = TLN_LoadSequencePack("pack.sqx");
		if (bitmap)
			TLN_DeleteBitmap(bitmap);
		if (spriteset)
			TLN_DeleteSpriteset(spriteset);
		if (sp)
			TLN_DeleteSequencePack(sp);
		TLN_CloseResourcePack();
		TLN_SetLoadPath(tln_fuzz_dir);
	}
	if (fchdir(cwd) != 0)
		abort();
	close(cwd);
	tln_fuzz_remove(file);
	return 0;
}
