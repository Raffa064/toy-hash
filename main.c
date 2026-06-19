#include <asm-generic/errno-base.h>
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include <sys/types.h>
#include <time.h>

#define shift(argc, argv) (argc--, *argv++)
#define shiftv(argc, argv) (argc == 0? (printf("Missing argument value"), exit(1)), shift(argc, argv))

#define MAX(a, b) (a > b? a : b)

uint64_t mix(uint64_t x) {
  x += 0xe3d7fc812cdd557eULL;

  x ^= x >> 33;
  x *= 0xd5d851e3d2c7fc7eULL;

  x ^= x >> 33;
  x *= 0xff51afd7ed558ccdULL;

  return x;
}

uint64_t ldring(const uint8_t *data, uint64_t size, uint64_t index) {
  uint64_t x = 0;
  for (size_t j = 0; j < 8; j++)
    x <<= 8, x |= data[(index + j) % size] & 0xFF;

  return x;
}

void hash(uint64_t *h, const uint8_t *data, uint64_t size) {
  memset(h, 0, 4 * sizeof(uint64_t));
  
  if (size == 0) return; // empty data -> empty hash.

  for (size_t i = 0; i < MAX(4, size); i++) {
    uint64_t x = ldring(data, size, i);
    h[i & 3] ^= mix(x);
   
    h[0] ^= h[2];
    h[1] += h[3];
    h[2] ^= h[1];
    h[3] += h[0];
  }
}

size_t urand() {
  return ((size_t)rand() << 32) ^ (size_t)rand();
}

size_t avalanche(uint8_t *data, uint64_t size) {
  uint64_t a[4], b[4];
  
  uint64_t flip_idx = (urand()) % size;
  uint8_t flip_mask = 1ULL << (urand() % 8);

  hash(a, data, size);
  data[flip_idx] ^= flip_mask;

  hash(b, data, size);
  data[flip_idx] ^= flip_mask;

  size_t bits = 0;
  for (size_t i = 0; i < 4; i++) {
    uint64_t x = a[i] ^ b[i];

    while (x > 0)
      bits += x & 1, x >>= 1;
  }

  return bits;
}

int test() {
  size_t N = 10000;
  size_t score = 0;
  size_t avg = 0;

  uint8_t buf[16];
  for (size_t i = 0; i < N; i++) {
    for (size_t i = 0; i < sizeof(buf); i++) buf[i] = rand();

    size_t bits = avalanche(buf, sizeof(buf));
    score += bits;
    avg += bits;
  }

  avg /= N;

  size_t total = 256 * N;
  printf("Scored %zu/%zu bits (%zu%%), avg of %zu bits\n", score, total, score * 100 / total, avg);

  return 0;
}

void print_hash(uint64_t h[4]) {
  printf("%016" PRIx64 "%016" PRIx64 "%016" PRIx64 "%016" PRIx64 "\n", h[0], h[1], h[2], h[3]);
}

int print_hash_from_str(const char *str) {
  uint64_t h[4];
  hash(h, (void*)str, strlen(str));
  print_hash(h);
  return 0;
}

int print_hash_from_file(FILE *file) {
  if (!file)
    return fprintf(stderr, "Could not open file\n"), 0;

  char *buf = malloc(1), tmp[256];
  size_t total_read = 0;

  if (!buf) fprintf(stderr, "Cannot allocate buffer\n");

  while (1) {
    size_t bytes = fread(tmp, 1, sizeof(tmp), file);
    if (bytes == 0) break;
    
    char *new_buf = realloc(buf, total_read + bytes + 1);
    if (!new_buf) {
      fprintf(stderr, "Cannot reallocate buffer\n"); 
      return 1; 
    }
    
    buf = new_buf;
    memcpy(buf + total_read, tmp, bytes);
    total_read += bytes;
  }

  buf[total_read] = '\0';
  
  uint64_t h[4];
  hash(h, (void*)buf, total_read);
  print_hash(h);
  return 0;
}

int print_hash_rng() {
  uint64_t h[4];
  uint64_t rng = urand();
  hash(h, (void*)&rng, sizeof(rng));
  print_hash(h);
  return 0;
}

int print_usage(char *progname, FILE* out) {
  fprintf(out, 
    "%s [OPTIONS]\n"
    "OPTIONS\n"
    "  -h        Show this dialog\n"
    "  -t        Run avalanche tests\n"
    "  -i <arg>  Output hash for argument\n"
    "  -f <path> Output hash for file\n"
    "  -r <path> Output random hash\n",
    progname
  );

  return 0;
}

int main(int argc, char **argv) {
  srand(time(NULL));
  char *progname = shift(argc, argv);

  while (argc) {
    char *opt = shift(argc, argv);

    if (strcmp(opt, "-h") == 0) return print_usage(progname, stdout);
    if (strcmp(opt, "-t") == 0) return test();
    if (strcmp(opt, "-i") == 0) return print_hash_from_str(shift(argc, argv));
    if (strcmp(opt, "-f") == 0) return print_hash_from_file(fopen(shift(argc, argv), "r"));
    if (strcmp(opt, "-r") == 0) return print_hash_rng();

    print_usage(progname, stderr);
    fprintf(stderr, "Invalid option: '%s'\n", opt);
    return 1;
  }

  return print_hash_from_file(stdin);
}