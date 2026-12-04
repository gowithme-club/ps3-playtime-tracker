/* Host test of parsing TROPUSR.DAT.
 *
 * Checked on a file built right here with the same layout as a real one.
 * A real file from the console can be fed in as well:
 *
 *   make test-host
 *   /tmp/gowithme_trophy_test path/to/TROPUSR.DAT
 *
 * The reference the layout was checked against: NPWR00331_00 of the SamplePlayer profile,
 * 51 trophies in the set, 6 unlocked.
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "trophy.h"

static int failures = 0;

static void put32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
	p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
}

static void put64(uint8_t *p, uint64_t v)
{
	put32(p, (uint32_t)(v >> 32));
	put32(p + 4, (uint32_t)v);
}

/* An RTC tick: microseconds since 0001-01-01. */
#define EPOCH_SEC 62135596800ULL
static uint64_t tick_of(uint64_t unix_sec) { return (unix_sec + EPOCH_SEC) * 1000000ULL; }

/* Builds a file: 3 entries in the table, trophy blocks with the given number of unlocked. */
static size_t build_file(uint8_t *buf, size_t size, uint32_t trophies,
                         const uint32_t *unlocked_ids, uint32_t unlocked_count)
{
	memset(buf, 0, size);

	uint64_t block_off = GOWITHME_TROP_HEADER_SIZE + 3 * GOWITHME_TROP_RECORD_SIZE;

	put64(buf, 0x818F54AD00010000ULL);
	put32(buf + 8, 3);

	/* Two unrelated entries and one needed: to check the lookup. */
	uint8_t *r = buf + GOWITHME_TROP_HEADER_SIZE;
	put32(r, 1); put32(r + 4, 48); put32(r + 12, 1); put64(r + 16, 0x170);

	r += GOWITHME_TROP_RECORD_SIZE;
	put32(r, 4); put32(r + 4, 80); put32(r + 12, trophies); put64(r + 16, 0x430);

	r += GOWITHME_TROP_RECORD_SIZE;
	put32(r, GOWITHME_TROP_TIME_BLOCK_ID);
	put32(r + 4, GOWITHME_TROP_ENTRY_PAYLOAD);
	put32(r + 12, trophies);
	put64(r + 16, block_off);

	for(uint32_t i = 0; i < trophies; i++)
	{
		uint8_t *e = buf + block_off + (size_t)i * GOWITHME_TROP_ENTRY_SIZE;

		put32(e, GOWITHME_TROP_TIME_BLOCK_ID);
		put32(e + 4, GOWITHME_TROP_ENTRY_PAYLOAD);
		put32(e + 8, i);
		put32(e + 16, i);       /* trophy number */

		for(uint32_t k = 0; k < unlocked_count; k++)
			if(unlocked_ids[k] == i)
			{
				put32(e + 20, 1);                                  /* unlocked */
				put32(e + 24, 0x2000);                             /* sync state */
				put64(e + 32, tick_of(1786000000ULL + i * 60));    /* time */
			}
	}

	return (size_t)block_off + (size_t)trophies * GOWITHME_TROP_ENTRY_SIZE;
}

static void scan_real_file(const char *path)
{
	uint8_t head[GOWITHME_TROP_HEADER_SIZE + GOWITHME_TROP_MAX_RECORDS * GOWITHME_TROP_RECORD_SIZE];
	gowithme_trophy_block_t blk;

	FILE *f = fopen(path, "rb");
	if(!f) { printf("could not open: %s\n", path); return; }

	size_t got = fread(head, 1, sizeof(head), f);

	if(!gowithme_trophy_find_block(head, got, &blk))
	{
		printf("trophy block not found\n");
		fclose(f);
		return;
	}

	printf("trophy block: offset 0x%llx, entries %u\n",
	       (unsigned long long)blk.offset, blk.count);

	int unlocked = 0;
	for(uint32_t i = 0; i < blk.count; i++)
	{
		uint8_t e[GOWITHME_TROP_ENTRY_SIZE];
		uint32_t id;
		uint64_t tick;

		if(fseek(f, (long)(blk.offset + (uint64_t)i * GOWITHME_TROP_ENTRY_SIZE), SEEK_SET)) break;
		if(fread(e, 1, sizeof(e), f) != sizeof(e)) break;

		if(!gowithme_trophy_decode(e, &id, &tick)) continue;

		unlocked++;
		printf("  id=%-3u earnedAt=%llu\n", id, (unsigned long long)(tick / 1000000ULL - EPOCH_SEC));
	}

	printf("unlocked: %d of %u\n", unlocked, blk.count);
	fclose(f);
}

int main(int argc, char **argv)
{
	if(argc > 1) { scan_real_file(argv[1]); return 0; }

	static uint8_t buf[64 * 1024];
	const uint32_t unlocked_ids[] = {1, 26, 31, 34, 37, 44};
	gowithme_trophy_block_t blk;

	printf("parsing TROPUSR.DAT:\n");

	size_t len = build_file(buf, sizeof(buf), 51, unlocked_ids, 6);

	if(gowithme_trophy_find_block(buf, len, &blk) && blk.count == 51)
		printf("  ok   trophy block found, entries 51\n");
	else { printf("  FAIL block not found\n"); failures++; return 1; }

	int found = 0, mismatch = 0;
	for(uint32_t i = 0; i < blk.count; i++)
	{
		uint32_t id;
		uint64_t tick;

		if(!gowithme_trophy_decode(buf + blk.offset + (size_t)i * GOWITHME_TROP_ENTRY_SIZE, &id, &tick))
			continue;

		int expected = 0;
		for(int k = 0; k < 6; k++) if(unlocked_ids[k] == id) expected = 1;
		if(!expected) mismatch++;

		if(tick / 1000000ULL - EPOCH_SEC != 1786000000ULL + id * 60) mismatch++;
		found++;
	}

	if(found == 6 && !mismatch) printf("  ok   unlocked trophies and times match\n");
	else { printf("  FAIL found %d, mismatches %d\n", found, mismatch); failures++; }

	/* A locked trophy must not end up in the upload. */
	{
		uint32_t id; uint64_t tick;
		const uint8_t *locked = buf + blk.offset; /* id=0, not in the list */
		if(!gowithme_trophy_decode(locked, &id, &tick))
			printf("  ok   a locked trophy is skipped\n");
		else { printf("  FAIL a locked trophy was taken for unlocked\n"); failures++; }
	}

	/* Corrupt data must not be accepted. */
	{
		uint8_t junk[GOWITHME_TROP_HEADER_SIZE + 32];
		gowithme_trophy_block_t b;
		memset(junk, 0xAA, sizeof(junk));

		if(!gowithme_trophy_find_block(junk, sizeof(junk), &b) &&
		   !gowithme_trophy_find_block(buf, 8, &b))
			printf("  ok   garbage and a truncated file are rejected\n");
		else { printf("  FAIL garbage accepted\n"); failures++; }
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
