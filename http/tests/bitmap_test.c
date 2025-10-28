#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "../hddcache/bitmap.h"

#define SIZE 256

int main(int argc, char **argv) {
  int bm[(SIZE / 8) / sizeof(int)] = {0};
  int len = (SIZE / 8) / sizeof(int);
//  printf("Initial: \n");
//  bitmap_print(bm, SIZE);
  for (int i = 0; i < len; i++) {
    assert(0x0 == bm[i]);
  }

//  printf("\nSetting bit 2: \n");
  bitmap_put(bm, 2, 1);
//  bitmap_print(bm, SIZE);
  assert(4 == bm[0]);

//  printf("\nSetting bit 65: \n");
  bitmap_put(bm, 65, 1);
//  bitmap_print(bm, SIZE);
  assert(2 == bm[2]);

//  printf("\nSetting bit 0: \n");
  bitmap_put(bm, 0, 1);
//  bitmap_print(bm, SIZE);
  assert(5 == bm[0]);

//  printf("\nSetting bit 255: \n");
  bitmap_put(bm, 255, 1);
//  bitmap_print(bm, SIZE);
  assert(0x80000000 == bm[7]);

  printf("bitmap_test\t\t\t\t[PASS]\n");
  return 0;
}
