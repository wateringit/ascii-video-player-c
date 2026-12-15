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
```sh
./main path/to/video.mp4
```
### Flags
**Pixel Mode**
Description: Renders colored pixels instead of ASCII symbols
Command:
```sh
./main path/to/video.mp4 -pixel
```
> Note: `pixel` flag must come AFTER the file path


> Note: the video will resize to the size of the terminal using `ioctl`, so you can use `Ctrl + -` to get higher resolutions.

## Update Log
- 12/13/2026 Now loops infinitely for .gif files
- 12/14/2026 Now accepts pixel mode that changes ANSI esc code to background instead of foreground (i.e non-ascii symbol mode)
