#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>

int main(int argc, char** argv) {
  struct winsize ws;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) {
     ws.ws_col = 80; ws.ws_row = 24;
  }
  int WIDTH = ws.ws_col;
  int HEIGHT = WIDTH * 9 / 16 / 2;
  if (argc < 2) {
    fprintf(stderr,"usage: %s video.mp4", argv[0]);
    return 1;
  }
  char cmd[512];
  snprintf(cmd, sizeof(cmd),
        "ffmpeg -loglevel quiet -i \"%s\" -vf scale=%d:%d -f rawvideo -pix_fmt rgb24 -", argv[1], WIDTH, HEIGHT);
  FILE* pipe = popen(cmd, "r");
  if (!pipe) {
    perror("popen");
    return 1;
  }
  unsigned char img[WIDTH * HEIGHT * 3];
  const char *ramp = " .`-_':;,^\\\"~|<>(){}[]1!il?+*xjrvctzunowmYXJLCOQ0Z@#&%$";
  size_t n = strlen(ramp);
  // Clear screen
  printf("\x1b[J");
  while (fread(img, 1, sizeof(img), pipe) == sizeof(img)) {
    printf("\x1b[H");
    for (int y = 0; y < HEIGHT; ++y) {
      for (int x = 0; x < WIDTH; ++x) {
        // 255 is max possible bit value
        int idx = (y * WIDTH + x) * 3;
        unsigned char r, g, b;
        r = img[idx];
        g = img[idx + 1];
        b = img[idx + 2];
        // ITU-R BT601 Luminance weights
        size_t brightness = (299 * r + 587 * g + 114 * b) / 1000;
        unsigned char sym = ramp[(brightness * (n - 2)) / 255];
        printf("\x1b[38;2;%d;%d;%dm%c",r ,g, b, sym);
      }
      putchar('\n');
    }
    printf("\x1b[0m");
    usleep(16667);
  }

  pclose(pipe);
  return 0;
}
