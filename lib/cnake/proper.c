#include <math.h>

size_t uproper(u8 *dat, size_t sz) {

  int ucodes = (pow(2, 20) + pow(2, 16));

  static char *pucd_path = "/home/demo/src/lush/doc/txt/ProperUnicodeData.txt";
  printf("we do the proper thing here\n");

  int i = 0;
  for (i = 0; i < ucodes; i++) {
    printf("%X; = %d\n", i, i);
  }
  return 0;
}
