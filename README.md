# ASCII video player in C
A terminal video player that renders video as colored ASCII art. FFmpeg decodes each video and scales its frames to your terminal size, then the C code reads the raw RGB pixels from a pipe and maps each one to a character and a truecolor escape code.
This project also supports video audio via ffplay.
## Dependencies
This project requires ffmpeg.
### Installation
Arch:
```sh
sudo pacman -S ffmpeg
```
Ubuntu/Debian:
```sh
sudo apt install ffmpeg
```
## Usage
Compile the program using `./build.sh` (uses gcc) or any compiler of your choice.
This program requires command line arguments:
```
./main path/to/video.mp4
```

> Note: the video will resize to the size of the terminal using `ioctl`, so you can use `Ctrl + -` to get higher resolutions.

## Update Log
- 12/13/2026 Now loops infinitely for .gif files
