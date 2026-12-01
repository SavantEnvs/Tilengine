/* Known-answer functional test for Tilengine (built with the project's normal flags by
 * mayhem/build.sh, run by mayhem/test.sh). Loads upstream's own sample assets through
 * the public API and prints one "<check> <value>" line per measured property; test.sh
 * diffs every line against mayhem/selftest.expected.
 * Usage: tln_selftest <samples/assets dir> */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Tilengine.h"

#define W 320
#define H 240

static uint32_t fnv(const uint8_t* p, size_t n)
{
	uint32_t h = 2166136261u;
	while (n--)
		h = (h ^ *p++) * 16777619u;
	return h;
}

static void tilemap_checks(const char* dir, const char* tmx, uint8_t* fb)
{
	char path[512];
	TLN_Tilemap tm;
	snprintf(path, sizeof(path), "%s", dir);
	TLN_SetLoadPath(path);
	tm = TLN_LoadTilemap(tmx, NULL);
	if (!tm) {
		printf("%s.load FAIL\n", tmx);
		return;
	}
	printf("%s.rows %d\n", tmx, TLN_GetTilemapRows(tm));
	printf("%s.cols %d\n", tmx, TLN_GetTilemapCols(tm));
	printf("%s.tiles %d\n", tmx, TLN_GetTilesetNumTiles(TLN_GetTilemapTileset(tm)));
	TLN_SetLayerTilemap(0, tm);
	TLN_SetLayerPosition(0, 40, 16);
	memset(fb, 0, W * H * 4);
	TLN_UpdateFrame(0);
	printf("%s.frame %08x\n", tmx, fnv(fb, W * H * 4));
	TLN_DisableLayer(0);
	TLN_DeleteTilemap(tm);
}

int main(int argc, char** argv)
{
	char dir[512];
	uint8_t* fb;
	const char* assets = argc > 1 ? argv[1] : "samples/assets";

	TLN_Init(W, H, 4, 8, 8);
	fb = calloc(W * H, 4);
	TLN_SetRenderTarget(fb, W * 4);

	snprintf(dir, sizeof(dir), "%s/sonic", assets);
	tilemap_checks(dir, "Sonic_md_fg1.tmx", fb);
	snprintf(dir, sizeof(dir), "%s/smw", assets);
	tilemap_checks(dir, "smw_foreground.tmx", fb);
	snprintf(dir, sizeof(dir), "%s/forest", assets);
	tilemap_checks(dir, "map.tmx", fb);

	/* bitmap (PNG) */
	{
		TLN_Bitmap b = TLN_LoadBitmap("tileset.png");
		if (b) {
			printf("bitmap.w %d\n", TLN_GetBitmapWidth(b));
			printf("bitmap.h %d\n", TLN_GetBitmapHeight(b));
			printf("bitmap.bpp %d\n", TLN_GetBitmapDepth(b));
			printf("bitmap.pixels %08x\n", fnv(TLN_GetBitmapPtr(b, 0, 0),
				(size_t)TLN_GetBitmapPitch(b) * TLN_GetBitmapHeight(b)));
			TLN_DeleteBitmap(b);
		} else
			printf("bitmap.load FAIL\n");
	}
	/* tileset (TSX) */
	{
		TLN_Tileset ts = TLN_LoadTileset("props.tsx");
		printf("props.tsx.tiles %d\n", ts ? TLN_GetTilesetNumTiles(ts) : -1);
	}
	/* spriteset (json atlas) */
	{
		TLN_Spriteset ss = TLN_LoadSpriteset("atlas");
		TLN_SpriteInfo si;
		if (ss && TLN_GetSpriteInfo(ss, 0, &si)) {
			printf("atlas.sprite0 %dx%d\n", si.w, si.h);
			printf("atlas.find %d\n", TLN_FindSpritesetSprite(ss, "bee/bee-2"));
		} else
			printf("atlas.load FAIL\n");
		if (ss)
			TLN_DeleteSpriteset(ss);
	}
	/* spriteset (txt atlas) */
	snprintf(dir, sizeof(dir), "%s/smw", assets);
	TLN_SetLoadPath(dir);
	{
		TLN_Spriteset ss = TLN_LoadSpriteset("smw_sprite");
		TLN_SpriteInfo si;
		if (ss && TLN_GetSpriteInfo(ss, 1, &si))
			printf("smw_sprite.sprite1 %dx%d\n", si.w, si.h);
		else
			printf("smw_sprite.load FAIL\n");
		if (ss)
			TLN_DeleteSpriteset(ss);
	}
	/* sequence pack */
	snprintf(dir, sizeof(dir), "%s/sonic", assets);
	TLN_SetLoadPath(dir);
	{
		TLN_SequencePack sp = TLN_LoadSequencePack("Sonic_md_seq.sqx");
		if (sp) {
			TLN_SequenceInfo info;
			printf("sqx.count %d\n", TLN_GetSequencePackCount(sp));
			if (TLN_GetSequenceInfo(TLN_GetSequence(sp, 0), &info))
				printf("sqx.seq0 %s %d\n", info.name, info.num_frames);
			TLN_DeleteSequencePack(sp);
		} else
			printf("sqx.load FAIL\n");
	}
	TLN_Deinit();
	free(fb);
	return 0;
}
