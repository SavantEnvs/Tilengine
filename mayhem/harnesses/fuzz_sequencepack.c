/* TLN_LoadSequencePack(<input>.sqx): LoadSequencePack.c XML handler (sequence, cycle
 * and strip parsing, hex colours), Sequence.c, SequencePack.c. */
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
	TLN_SequencePack sp;
	tln_fuzz_name(name, sizeof(name));
	snprintf(file, sizeof(file), "%s.sqx", name);
	if (tln_fuzz_write(file, data, size) != 0)
		return 0;
	sp = TLN_LoadSequencePack(file);
	if (sp) {
		int n = TLN_GetSequencePackCount(sp);
		for (int i = 0; i < n && i < 64; i++) {
			TLN_Sequence seq = TLN_GetSequence(sp, i);
			TLN_SequenceInfo info;
			if (seq)
				TLN_GetSequenceInfo(seq, &info);
		}
		TLN_DeleteSequencePack(sp);
	}
	tln_fuzz_remove(file);
	return 0;
}
