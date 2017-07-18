#include "show_binary.h"

void show_binary(struct_binary* bin){
	UNUSED(bin);
	BINARY_DEBUG("binary: *** bin overview begin ***\n");
	BINARY_DEBUG("binary: - version:	\t %c%d.%d.%d\n",	bin->version_name, bin->version_major, bin->version_minor, bin->version_patch);
	BINARY_DEBUG("binary: - size:		\t %d bytes\n", 	bin->size);
	BINARY_DEBUG("binary: - crc:		\t 0x%08X\n", 		bin->crc);
	BINARY_DEBUG("binary: - timestamp:\t %u\n",				bin->timestamp);
	BINARY_DEBUG("binary: - build_id:	\t %s\n",			bin->build_id);
	BINARY_DEBUG("binary: - name:		\t %s\n",			bin->name);
	BINARY_DEBUG("binary: - valid:		\t %d\n",			bin->valid);
	BINARY_DEBUG("binary: *** bin overview end ***\n");
}
