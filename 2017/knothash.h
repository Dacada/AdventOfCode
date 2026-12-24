#include <stddef.h>
#include <stdint.h>

struct knothash_state {
  uint8_t bytes[256];
  uint8_t position;
  uint8_t skip_size;

  size_t nlengths;
  uint8_t *lengths;
};

// initialize the hash state with a given lengths array, uses the given lengths array directly
void knothash_init(struct knothash_state *hash, uint8_t *lengths, int nlengths);

// initialize the hash state with character input, allocates space for the lengths array
void knothash_prepare(struct knothash_state *hash, const char *input);

// run a single iteration of the hash
void knothash_run_once(struct knothash_state *hash);

// run all the iterations of the hash
void knothash_run(struct knothash_state *hash);

// digest of the hash as bytes
void knothash_finalize(const struct knothash_state *hash, uint8_t output[16]);

// utility to get the digest of the hash represented as hex
void knothash_digest_to_hexstring(const uint8_t digest[16], char output[32]);

// free the lengths array (only use of prepare was used, not if init was used)
void knothash_free(struct knothash_state *hash);
