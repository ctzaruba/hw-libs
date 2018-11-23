/**
 * File name: smllib_tools.c
 *
 * @author Christian Reimann <cybernico@gmx.de>
 * @author Tobias Jeske <tobias.jeske@tu-harburg.de>
 * @remark Supported by the Institute for Security in Distributed Applications (http://www.sva.tu-harburg.de)
 * @see The GNU Public License (GPL)
 */
/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
 * for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, see <http://www.gnu.org/licenses/>.
 */

#include "smllib_types.h"
#include "smllib_tools.h"

#include <stdlib.h>

SML_Boolean bigendian_check(void) {
	int no = 1;
	char *chk = (char*)&no;
	return (chk[0] == 1 ? SML_TYPE_FALSE : SML_TYPE_TRUE);
}

void endian_swap16(uint16_t* x) {
    *x = (uint16_t)(((*x)>>8) | ((*x)<<8));
}

void endian_swap32(uint32_t* x) {
	*x = (uint32_t)(((*x)>>24) |
        (((*x)<<8) & 0x00FF0000) |
        (((*x)>>8) & 0x0000FF00) |
        ((*x)<<24));
}

void endian_swap64(uint64_t* x) {
	*x = (uint64_t)(((*x)>>56) |
        (((*x)<<40) & 0x00FF000000000000) |
        (((*x)<<24) & 0x0000FF0000000000) |
        (((*x)<<8)  & 0x000000FF00000000) |
        (((*x)>>8)  & 0x00000000FF000000) |
        (((*x)>>24) & 0x0000000000FF0000) |
        (((*x)>>40) & 0x000000000000FF00) |
        ((*x)<<56));
}

