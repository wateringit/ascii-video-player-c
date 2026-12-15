#include <stdio.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/wait.h>

// Prototypes
int is_gif(const char* filename);
void handle_sigint(int sig);

// Global Variables
pid_t pid = 0;
int is_pixel = 0;

int main(int argc, char** argv) {
  struct winsize ws;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1 || ws.ws_col == 0) {
     ws.ws_col = 80; ws.ws_row = 24;
  }
  int WIDTH = ws.ws_col;
  int HEIGHT = WIDTH * 9 / 16 / 2;
  if (HEIGHT >= ws.ws_row) {
    HEIGHT = ws.ws_row - 1;
    WIDTH = HEIGHT * 2 * 16 / 9;
  }

  if (argc < 2 || argc > 3) {
    fprintf(stderr,"usage: %s video.mp4\n", argv[0]);
    return 1;
  }

  if (argc == 3) {
    if (!strcmp(argv[2], "-pixel")) {
      is_pixel = 1;
    } else {
      fprintf(stderr, "Unknown flag: %s\nTry using -pixel (its the only flag lol)\n", argv[2]);
      return 1;
    }
  }

  const char* filename = argv[1];
  const char* loop_flag = is_gif(filename) ? "-stream_loop -1" : "";
  char cmd[512];
  snprintf(cmd, sizeof(cmd),
        "ffmpeg -loglevel quiet %s -i \"%s\" -vf scale=%d:%d -f rawvideo -pix_fmt rgb24 -", loop_flag, argv[1], WIDTH, HEIGHT);
  char getframerate[512];
  snprintf(getframerate, sizeof(getframerate), "ffprobe -v error -select_streams v:0 -show_entries stream=r_frame_rate -of csv=p=0 \"%s\"", argv[1]);
  int num = 30, den = 1;
  FILE *fps_pipe = popen(getframerate, "r");
  if (fps_pipe) {
    char line[64] = {0};
    if (fgets(line, sizeof line, fps_pipe)) {
      int n2, d2;                             
      if (sscanf(line, "%d/%d", &n2, &d2) == 2 && d2 != 0 && n2 > 0) {
        num = n2;
        den = d2;
      }
    }
    pclose(fps_pipe);
  }
  long long microseconds_per_frame = 1000000LL * den / num;
  FILE *pipe = popen(cmd, "r");
  if (!pipe) {
    perror("popen failed");
    return 1;
  }
  size_t frame_size = (size_t) WIDTH * HEIGHT * 3;
  unsigned char *img = malloc(frame_size);
  if (!img) {
    perror("malloc failed");
    return 1;
  }
  // Worst case cap
  // ANSI 24-bit color code takes 19 bytes + 1 byte per char, so 20
  // reserve 8 bytes at the end of the row for nls
  // +32 for other esc codes like cursor homing /x1b[H or smth
  size_t out_cap = (size_t)WIDTH * HEIGHT * 20 + HEIGHT * 8 + 32;
  char *out = malloc(out_cap);
  if (!out) {
    perror("malloc failed");
    return 1;
  }
  const char *ramp = " .:-=+*#%@";
  size_t n = strlen(ramp);
  // Hides cursor and handles early cursor reappearance when Ctrl+C Happens
  signal(SIGINT, handle_sigint);
  printf("\x1b[?25l\x1b[2J");
  fflush(stdout);

  // audio rendering
  // Check if filename is not gif to remove unnecessary child processes
  if (!is_gif(filename)) { 
    pid = fork();
    if (pid < 0) {
      perror("fork");
    } else if (pid == 0) {
       close(fileno(pipe));
       int devnull = open("/dev/null", O_RDONLY);
      if (devnull != -1) {
        dup2(devnull, STDIN_FILENO);
        close(devnull);
      }
      execlp("ffplay", "ffplay", "-nodisp", "-autoexit",
           "-loglevel", "quiet", argv[1], (char *)NULL);
      _exit(1);
    }
  }

  // Audio Sync
  struct timespec start;
  clock_gettime(CLOCK_MONOTONIC, &start);
  long long frame_ns = microseconds_per_frame * 1000;
  long long i = 0;
  while (fread(img, 1, frame_size, pipe) == frame_size) {
    size_t pos = 0;
    pos += sprintf(out + pos, "\x1b[?25l\x1b[H");

    int prev_r = -1, prev_g = -1, prev_b = -1;

    for (int y = 0; y < HEIGHT; ++y) {
      for (int x = 0; x < WIDTH; ++x) {
        // 255 is max possible bit value
        int idx = (y * WIDTH + x) * 3;
        unsigned char r, g, b;
        r = img[idx];
        g = img[idx + 1];
        b = img[idx + 2];
        char sym = ' ';
        if (!is_pixel) {
          // ITU-R BT601 Luminance weights
          size_t brightness = (299 * r + 587 * g + 114 * b) / 1000;
          sym = ramp[(brightness * (n - 2)) / 255];
        }
        if (r != prev_r || g != prev_g || b != prev_b) {
          pos += is_pixel ? 
            sprintf(out + pos, "\x1b[48;2;%d;%d;%dm",r ,g ,b)
            : sprintf(out + pos, "\x1b[38;2;%d;%d;%dm",r ,g, b);
          prev_r = r;
          prev_g = g;
          prev_b = b;
        }
        out[pos++] = sym;
      }
      pos += sprintf(out + pos, "\x1b[0m\n");
      prev_r = -1;
    }
    fwrite(out, 1, pos, stdout);
    fflush(stdout);
    long long total = start.tv_nsec + (i + 1) * frame_ns;   // all in ns
    struct timespec target;
    target.tv_sec  = start.tv_sec + total / 1000000000LL;
    target.tv_nsec = total % 1000000000LL;
    clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &target, NULL);
    ++i;
  }
  
  printf("\x1b[?25h\x1b[0m");
  fflush(stdout);
  free(img);
  free(out);
  if (pid > 0) {
    kill(pid, SIGTERM);
    waitpid(pid, NULL, 0);
  }
  pclose(pipe);
  return 0;
}

// Checks if file is gif
int is_gif(const char* filename) {
  const char* ext = strrchr(filename, '.');
  if (ext == NULL) {
    return 0;
  }
  return strcasecmp(ext, ".gif") == 0;
}

void handle_sigint(int sig) {
  (void)sig;
  if (pid > 0) kill(pid, SIGTERM);
  ssize_t res =  write(STDOUT_FILENO, "\x1b[?25h\x1b[0m\n", 11);
  (void)res;
  _exit(0);
}
