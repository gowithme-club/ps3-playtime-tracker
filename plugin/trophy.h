/* Parsing TROPUSR.DAT: earned trophies and the time they were earned.
 *
 * The file is at /dev_hdd0/home/<profile>/trophy/<NPWR...>/TROPUSR.DAT
 * and is not encrypted. The structures match the description from apollo-ps3 (GPLv3),
 * verified on real files from a console.
 *
 * Layout:
 *   0x00  magic (8) + record count (4) + padding (36)  = 48 bytes
 *   0x30  table of 32-byte records: id, size, ?, block count, offset
 *   ...   blocks; the one we need has id = 6, one per trophy
 *
 * Trophy block (tropTimeInfo_t, 112 bytes):
 *   +0   type (6) | size (96) | number | ?
 *   +16  trophy number | earned flag | sync state | ?
 *   +32  time earned: RTC tick, microseconds since 0001-01-01
 *
 * Note: the size in the block header does not include the 16 header bytes themselves,
 * so the step between blocks is size + 16.
 *
 * TROPCONF.SFM does not need parsing: names, grades and icons are
 * enriched by the server itself through PSN by setId.
 */

#ifndef GOWITHME_TROPHY_H
#define GOWITHME_TROPHY_H

#include <stdint.h>
#include <stddef.h>

#include "isotime.h"

#define GOWITHME_TROP_HEADER_SIZE   48
#define GOWITHME_TROP_RECORD_SIZE   32
#define GOWITHME_TROP_TIME_BLOCK_ID 6
#define GOWITHME_TROP_ENTRY_PAYLOAD 96
#define GOWITHME_TROP_ENTRY_SIZE    (GOWITHME_TROP_ENTRY_PAYLOAD + 16)

/* Upper bound on the number of records in the table: protection against a broken file. */
#define GOWITHME_TROP_MAX_RECORDS 64

typedef struct
{
	uint64_t offset; /* where the trophy blocks start */
	uint32_t count;  /* how many of them */
} gowithme_trophy_block_t;

static uint32_t gowithme_be32(const uint8_t *p)
{
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
	       ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static uint64_t gowithme_be64(const uint8_t *p)
{
	return ((uint64_t)gowithme_be32(p) << 32) | (uint64_t)gowithme_be32(p + 4);
}

/* Looks for the record with trophy blocks in the table.
 * buf is the start of the file, len is how much was read (the header with the table).
 * Returns 1 if the record was found. */
static int gowithme_trophy_find_block(const uint8_t *buf, size_t len,
                                 gowithme_trophy_block_t *out)
{
	if(len < GOWITHME_TROP_HEADER_SIZE) return 0;

	uint32_t records = gowithme_be32(buf + 8);
	if(!records || records > GOWITHME_TROP_MAX_RECORDS) return 0;

	for(uint32_t i = 0; i < records; i++)
	{
		size_t off = GOWITHME_TROP_HEADER_SIZE + (size_t)i * GOWITHME_TROP_RECORD_SIZE;
		if(off + GOWITHME_TROP_RECORD_SIZE > len) return 0;

		uint32_t id    = gowithme_be32(buf + off);
		uint32_t size  = gowithme_be32(buf + off + 4);
		uint32_t used  = gowithme_be32(buf + off + 12);
		uint64_t start = gowithme_be64(buf + off + 16);

		if(id != GOWITHME_TROP_TIME_BLOCK_ID) continue;
		if(size != GOWITHME_TROP_ENTRY_PAYLOAD || !used) return 0;

		out->offset = start;
		out->count = used;
		return 1;
	}

	return 0;
}

/* Parses one trophy block. Returns 1 if the trophy is earned,
 * and then fills id and the time-earned tick. */
static int gowithme_trophy_decode(const uint8_t *e, uint32_t *id, uint64_t *tick)
{
	if(gowithme_be32(e) != GOWITHME_TROP_TIME_BLOCK_ID) return 0;
	if(gowithme_be32(e + 4) != GOWITHME_TROP_ENTRY_PAYLOAD) return 0;

	uint32_t unlocked = gowithme_be32(e + 20);
	uint64_t when = gowithme_be64(e + 32);

	if(!unlocked || !when) return 0;

	*id = gowithme_be32(e + 16);
	*tick = when;
	return 1;
}

#endif /* GOWITHME_TROPHY_H */
