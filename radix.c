
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <time.h>

typedef unsigned long long u64;
typedef double f64;

#define BITS(n) *(u64 *)&n

typedef struct {
  f64 *data;
  u64 size;
} farray;

void create_farray(farray *a, u64 size) {
  a->size = size;
  a->data = (f64 *)calloc(size, sizeof(u64));

  for (u64 i = 0; i < size / 2; i++) {
    a->data[size - i - 1] = i * 2.0f * (i % 2 ? -1 : 1);
  }
  for (u64 i = size / 2; i < size; i++) {
    a->data[size - i - 1] = i * -2.0f * (i % 2 ? -1 : 1) + 17;
  }
}

farray copy_farray(farray a) {
  farray f;
  create_farray(&f, a.size);
  for (u64 i = 0; i < a.size; i++) {
    f.data[i] = a.data[i];
  }

  return f;
}

void print_farray(farray a) {
  for (u64 i = 0; i < a.size; i++) {
    printf("%f", a.data[i]);
    if (i != a.size - 1) printf(", ");
    else printf("\n");
  }
}

void copy_into(farray *dest, farray *src) {
  assert(dest->size == src->size);
  for (u64 i = 0; i < src->size; i++) {
    dest->data[i] = src->data[i];
  }
}

void destroy_farray(farray a) {
  free(a.data);
  a.data = NULL;
}

u64 f64_bit_little_endian(f64 number, u64 bit) {
  assert(bit < 64);
  u64 bit_within_byte = 8 - (bit % 8) - 1;
  u64 byte = 8 - (bit / 8) - 1;
  u64 mask = (1ull << (byte * 8 + bit_within_byte));
  return !!(BITS(number) & mask);
  // return mask;
}

bool is_negative_le(f64 n) { return (BITS(n) & (1ull << 63)) > 0; }

// buckets: negative (1, 0), positive (0, 1)
// 0, 1, 2, 3
u64 bucket_index(f64 number, u64 bit) {
  u64 bucket = f64_bit_little_endian(number, bit);
  return is_negative_le(number) ? (!bucket) & 1 : bucket + 2;
}

bool prefix_sum(u64 *numbers, u64 size) {
  bool same = true;
  for (u64 i = 1; i < size; i++) {
    if (numbers[i] != 0 && numbers[i] != size) same = false;
    numbers[i] += numbers[i-1];
  }
  return same;
}

// assume no infinities, nans or subnormals for now.
void radix_sort(farray *a) {
  const u64 num_buckets = 4;
  farray copy = copy_farray(*a);
  u64 *counts = (u64 *)malloc((num_buckets + 1) * sizeof(u64));

  for (u64 bit = sizeof(f64) * 8 - 1; bit >= 1; bit--) {
    memset(counts, 0, (num_buckets + 1) * sizeof(u64));
    for (u64 index = 0; index < a->size; index++) {
      u64 count_index = bucket_index(a->data[index], bit);
      counts[count_index + 1]++;
    }
    bool same = prefix_sum(counts, num_buckets + 1);
    if (same) continue;

    for (u64 index = 0; index < a->size; index++) {
      u64 count_index = bucket_index(a->data[index], bit);
      u64 count = counts[count_index];
      counts[count_index]++;
      copy.data[count] = a->data[index];
    }
    copy_into(a, &copy);
  }
  destroy_farray(copy);
  free(counts);
}

void is_sorted(farray *f) {
  for (u64 i = 1; i < f->size; i++) {
    assert(f->data[i] > f->data[i-1]);
  }
  printf("Sorted\n");
}

int main() {
  farray a;
  create_farray(&a, 100000);
  // print_farray(a);
  radix_sort(&a);
  // print_farray(a);
  is_sorted(&a);
  destroy_farray(a);
  return 0;
}
