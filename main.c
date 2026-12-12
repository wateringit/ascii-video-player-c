#include <stdio.h>
#include <string.h>
#define WIDTH 40
#define HEIGHT 40


int main(void) {
  unsigned char img[WIDTH * HEIGHT];
  const char *ramp = " .:-=+*#%@";
  for (int y = 0; y < HEIGHT; ++y) {
    for (int x = 0; x < WIDTH; ++x) {
      unsigned char v = img[y * WIDTH + x];
      // 255 is max possible bit value
      putchar(ramp[v * (strlen(ramp) - 1) / 255]);
    }
    putchar('\n');
  }
}
