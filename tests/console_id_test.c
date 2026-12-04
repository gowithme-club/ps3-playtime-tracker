/* Host test of the anonymous console identifier and the SHA-256 under it.
 *
 * The reference values were computed with `shasum -a 256`. The lengths are chosen at block
 * boundaries: 55 and 56 bytes are where the tail stops fitting in one block, 63-65 and
 * 119-120 are around whole blocks. The string the identifier is computed from
 * is 61 bytes long and goes through a two-block tail.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "console_id.h"

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    got:      %s\n    expected: %s\n", what, got, want);
	failures++;
}

static void hex_of(char *out, const uint8_t *bytes, size_t n)
{
	for(size_t i = 0; i < n; i++) sprintf(out + i * 2, "%02x", bytes[i]);
}

static void check_sha(const char *what, const char *text, size_t len, const char *want)
{
	uint8_t digest[GOWITHME_SHA256_SIZE];
	char hex[GOWITHME_SHA256_SIZE * 2 + 1];

	gowithme_sha256((const uint8_t *)text, len, digest);
	hex_of(hex, digest, sizeof(digest));
	check(what, hex, want);
}

static void check_run(size_t len, const char *want)
{
	char text[256];
	char what[32];

	memset(text, 'a', len);
	snprintf(what, sizeof(what), "%zu bytes", len);
	check_sha(what, text, len, want);
}

int main(void)
{
	printf("SHA-256:\n");

	check_sha("empty string", "", 0,
	          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	check_sha("abc", "abc", 3,
	          "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

	check_run(55,  "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318");
	check_run(56,  "b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a");
	check_run(63,  "7d3e74a05d7db15bce4ad9ec0658ea98e3f06eeecf16b4c6fff2da457ddc2f34");
	check_run(64,  "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb");
	check_run(65,  "635361c48bb9eab14198e76ea8ab7f1a41685d6ad62aa9146d301d4f17eb0ae0");
	check_run(119, "31eba51c313a5c08226adf18d4a359cfdfd8d2e816b13f4af952f7ea6584dcfb");
	check_run(120, "2f3d335432c70b580af0e8e1b3674a7c020d683aa5f73aaaedfdc55af904c21c");
	check_run(200, "c2a908d98f5df987ade41b5fce213067efbcc21ef2240212a41e54b5e7c28ae5");

	{
		static const char seed[] = GOWITHME_CONSOLE_ID_SEED "000102030405060708090a0b0c0d0e0f";

		check_sha("the whole identifier string", seed, sizeof(seed) - 1,
		          "af4d54b7f8800d998d404dd27bd1a21de5d95464e01df0b318a2b0892f14a957");
	}

	printf("console identifier:\n");

	{
		char id[GOWITHME_CONSOLE_ID_LEN];
		uint8_t psid[GOWITHME_PSID_SIZE];

		for(int i = 0; i < GOWITHME_PSID_SIZE; i++) psid[i] = (uint8_t)i;
		int ok = gowithme_console_id_text(id, psid);
		check("first 16 bytes of the hash, 32 lower-case characters", id, "af4d54b7f8800d998d404dd27bd1a21d");
		check("obtained", ok ? "yes" : "no", "yes");

		for(int i = 0; i < GOWITHME_PSID_SIZE; i++) psid[i] = (uint8_t)(0xFF - i * 0x11);
		gowithme_console_id_text(id, psid);
		check("high nibbles and letters are lower case", id, "34af78c2304d398b9820c012eb69b8a5");

		for(int i = 0; i < GOWITHME_PSID_SIZE; i++) psid[i] = 0;
		strcpy(id, "garbage");
		ok = gowithme_console_id_text(id, psid);
		check("all zeros: no identifier", id, "");
		check("and it says there is none", ok ? "yes" : "no", "no");
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
